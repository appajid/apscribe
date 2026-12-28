#!/usr/bin/env python3
"""Per-call EPUB font options through the real Python Scripter plugin.

For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program.

Authored structural SFNT fixtures with one empty .notdef, not redistributed
third-party fonts, glyph-coverage proofs or readable embedded-font books.
"""
import os
from pathlib import Path
import struct
import sys
import tempfile
import xml.etree.ElementTree as ET
import zipfile

import scribus


def font_bytes(family, bold=False, italic=False, flags=0, alias=None):
    def put16(data, at, value):
        struct.pack_into(">H", data, at, value & 0xFFFF)

    def put32(data, at, value):
        struct.pack_into(">I", data, at, value)

    tables = {"OS/2": bytearray(96), "head": bytearray(54), "hhea": bytearray(36),
              "hmtx": bytearray(4), "maxp": bytearray(32), "loca": bytearray(4),
              "glyf": bytearray(), "cmap": bytearray(36), "post": bytearray(32)}
    os2 = tables["OS/2"]
    for at, value in ((0, 4), (4, 700 if bold else 400), (6, 5), (8, flags),
                      (62, (32 if bold else 0) | (1 if italic else 0) | (64 if not bold and not italic else 0)),
                      (68, 800), (70, -200), (74, 800), (76, 200)):
        put16(os2, at, value)
    head = tables["head"]
    for at, value in ((0, 0x10000), (4, 0x10000), (12, 0x5F0F3CF5)):
        put32(head, at, value)
    put16(head, 18, 1024)
    put16(head, 44, (1 if bold else 0) | (2 if italic else 0))
    hhea = tables["hhea"]
    put32(hhea, 0, 0x10000)
    for at, value in ((4, 800), (6, -200), (10, 1024), (34, 1)):
        put16(hhea, at, value)
    put16(tables["hmtx"], 0, 1024)
    put32(tables["maxp"], 0, 0x10000)
    put16(tables["maxp"], 4, 1)
    put16(tables["maxp"], 14, 2)
    cmap = tables["cmap"]
    for at, value in ((2, 1), (4, 3), (6, 1), (12, 4), (14, 24), (18, 2),
                      (20, 2), (26, 0xFFFF), (30, 0xFFFF), (32, 1)):
        put16(cmap, at, value)
    put32(cmap, 8, 12)
    put32(tables["post"], 0, 0x30000)
    encoded = family.encode("utf-16-be")
    second = encoded if alias is None else alias.encode("utf-16-be")
    name = bytearray(30) + encoded + second
    put16(name, 2, 2)
    put16(name, 4, 30)
    for index in range(2):
        record = 6 + 12 * index
        for at, value in ((0, 3), (2, 1), (4, 0x409), (6, 16 if index else 1),
                          (8, len(second) if index else len(encoded)), (10, len(encoded) if index else 0)):
            put16(name, record + at, value)
    tables["name"] = name
    data = bytearray(12 + 16 * len(tables))
    put32(data, 0, 0x10000)
    power = 1 << (len(tables).bit_length() - 1)
    for at, value in ((4, len(tables)), (6, power * 16), (8, power.bit_length() - 1), (10, len(tables) * 16 - power * 16)):
        put16(data, at, value)
    for index, (tag, value) in enumerate(sorted(tables.items())):
        data += bytes((-len(data)) % 4)
        record = 12 + index * 16
        data[record:record + 4] = tag.encode("ascii")
        put32(data, record + 8, len(data))
        put32(data, record + 12, len(value))
        data += value
    return bytes(data)


def expect_error(call, kinds=(TypeError, ValueError, UnicodeError), fragment=None):
    try:
        call()
    except kinds as error:
        if fragment is not None:
            assert fragment in str(error), (fragment, str(error))
    else:
        raise AssertionError("Invalid font arguments unexpectedly succeeded")


output = Path(os.environ["SCRIBUS_TEST_OUTPUT_DIR"])
assert scribus.newDocument(scribus.PAPER_A4, (36, 36, 36, 36), scribus.PORTRAIT,
                          1, scribus.UNIT_POINTS, scribus.PAGE_1, 0, 1)
frame = scribus.createText(40, 40, 350, 160, "Font API source")
scribus.setText("Font API proof — source text stays editable", frame)
text = scribus.getAllText(frame)
attributes = scribus.getObjectAttributes(frame)
styles = scribus.getEpubStyleMappings()
original_font = scribus.getFont(frame)
probe = scribus.epubMixedReadingOrderPreflight(preserveTextAppearance=True)
assert probe["status"] == "ready", probe
assert probe["fontAssets"] == []
assert len(probe["fontFaces"]) == 1, probe
face = probe["fontFaces"][0]
assert set(face) == {"family", "bold", "italic", "embedded"} and face["embedded"] is False
assert type(face["bold"]) is bool and type(face["italic"]) is bool
assert scribus.epubMixedReadingOrderPreflight()["fontFaces"] == []

with tempfile.TemporaryDirectory(prefix="epub-font-api-", dir=output) as generated:
    directory = Path(generated)
    source = directory / "private-font-source-తెలుగు.dat"  # Content, not extension, detection.
    data = font_bytes(face["family"], face["bold"], face["italic"], flags=0x100)
    source.write_bytes(data)
    option = {"path": str(source), "family": face["family"], "bold": face["bold"],
              "italic": face["italic"], "licenceConfirmed": True}
    expected_asset = {"family": face["family"], "bold": face["bold"], "italic": face["italic"],
                      "fileName": "fonts/font-1.ttf", "mediaType": "font/ttf", "byteSize": len(data)}
    report = scribus.epubMixedReadingOrderPreflight(preserveTextAppearance=True, fonts=[option])
    assert report["status"] == "ready", report
    assert report["fontAssets"] == [expected_asset], report
    assert report["fontFaces"] == [dict(face, embedded=True)], report
    assert not any("fonts are not embedded" in item["detail"].lower() for item in report["issues"]), report["issues"]
    assert any("glyph coverage" in item["detail"].lower() for item in report["issues"]), report["issues"]
    missing_glyphs = [item for item in report["issues"] if item["code"] == "font-missing-glyphs"]
    assert len(missing_glyphs) == 1 and missing_glyphs[0]["severity"] == "warning", report["issues"]
    assert "U+0046" in missing_glyphs[0]["detail"] and "distinct inspected characters" in missing_glyphs[0]["detail"]
    assert str(source) not in repr(report) and source.name not in repr(report)
    references = sys.getrefcount(option)
    for _ in range(20):
        assert scribus.epubMixedReadingOrderPreflight(preserveTextAppearance=True, fonts=[option])["status"] == "ready"
    assert sys.getrefcount(option) == references
    # Existing optional positional ordering plus the new final font argument.
    positional = scribus.epubMixedReadingOrderPreflight({}, {}, True, {}, 1, None, (option,))
    assert positional["fontAssets"] == report["fontAssets"]

    for mode, exporter in (("text", scribus.exportEpubTextOnly), ("mixed", scribus.exportEpubTextAndImages)):
        destination = directory / (mode + ".epub")
        metadata = (str(destination), "urn:test:font-api:" + mode, "Structural font API test", "en")
        result = exporter(*metadata, preserveTextAppearance=True, fonts=[option])
        assert result["status"] == "exported", result
        assert result["fontAssets"] == [expected_asset] and result["fontFaces"] == [dict(face, embedded=True)]
        assert "fonts are not embedded" not in result["detail"]
        assert "Glyph coverage" in result["detail"]
        assert "U+0046" in result["detail"] and "Export is allowed" in result["detail"]
        with zipfile.ZipFile(destination) as archive:
            assert archive.read("OEBPS/fonts/font-1.ttf") == data
            css = archive.read("OEBPS/styles.css").decode()
            assert "@font-face" in css and "fonts/font-1.ttf" in css
            package = ET.fromstring(archive.read("OEBPS/content.opf"))
            ns = "{http://www.idpf.org/2007/opf}"
            fonts = [item for item in package.findall(ns + "manifest/" + ns + "item") if item.get("media-type", "").startswith("font/")]
            assert len(fonts) == 1 and fonts[0].get("href") == "fonts/font-1.ttf" and fonts[0].get("media-type") == "font/ttf"
            assert "META-INF/encryption.xml" not in archive.namelist()
            assert str(source).encode() not in archive.read("OEBPS/content.opf")
        saved = destination.read_bytes()
        assert exporter(*metadata, preserveTextAppearance=True, fonts=[option])["status"] == "output-exists"
        assert destination.read_bytes() == saved and source.read_bytes() == data
        # No argument supplied / None / empty collection must never remember a font.
        for index, no_fonts in enumerate((None, [], ())):
            plain = directory / (mode + "-no-fonts-" + str(index) + ".epub")
            no_font_result = exporter(str(plain), *metadata[1:], preserveTextAppearance=True, fonts=no_fonts)
            assert no_font_result["status"] == "exported" and set(no_font_result) == {"status", "detail"}
            assert "fonts are not embedded" in no_font_result["detail"]
            with zipfile.ZipFile(plain) as archive:
                assert not any(name.startswith("OEBPS/fonts/") for name in archive.namelist())
        old = directory / (mode + "-old-signature.epub")
        assert exporter(str(old), *metadata[1:])["status"] == "exported"
        full = directory / (mode + "-positional.epub")
        assert exporter(str(full), *metadata[1:], {}, {}, "", True, {}, 1, None, [option])["status"] == "exported"
        named = directory / (mode + "-all-keywords.epub")
        assert exporter(outputPath=str(named), identifier=metadata[1], title=metadata[2], language="en",
                        preserveTextAppearance=True, fonts=[option])["status"] == "exported"

    # Exercise the mixed export's image/fidelity result branch with fonts too.
    photograph = Path(__file__).resolve().parents[3] / "resources/templates/textbased/an_image.jpg"
    assert photograph.is_file()
    image = scribus.createImage(40, 250, 100, 100, "Font API image fixture")
    try:
        scribus.loadImage(str(photograph), image)
        scribus.setEpubImageAltText(image, "Repository photograph used as an image fixture")
        mixed_path = directory / "fonts-and-image.epub"
        mixed_result = scribus.exportEpubTextAndImages(str(mixed_path), "urn:test:fonts-image", "Fonts and image", "en",
                                                      preserveTextAppearance=True, fonts=[option])
        assert mixed_result["status"] == "exported" and mixed_result["fontAssets"] == [expected_asset], mixed_result
        assert "Glyph coverage" in mixed_result["detail"] and "Linked images" in mixed_result["detail"]
        with zipfile.ZipFile(mixed_path) as archive:
            assert archive.read("OEBPS/fonts/font-1.ttf") == data
            pictures = [name for name in archive.namelist() if name.startswith("OEBPS/images/") and name.endswith(".jpg")]
            assert len(pictures) == 1 and archive.read(pictures[0]) == photograph.read_bytes()
    finally:
        scribus.deleteObject(image)

    # Invisible shaping/variation controls are preserved, not false missing
    # independent glyphs. Both successful exporters and native preflight warn.
    sequence_text = "A\u034f\u180b\u200c\ufe0f\U000e0100"
    try:
        scribus.setText(sequence_text, frame)
        sequences = scribus.epubMixedReadingOrderPreflight(preserveTextAppearance=True, fonts=[option])
        assert sequences["status"] == "ready" and sequence_text in sequences["texts"], sequences
        review = [issue for issue in sequences["issues"] if issue["code"] == "font-sequence-review"]
        missing = [issue for issue in sequences["issues"] if issue["code"] == "font-missing-glyphs"]
        assert len(review) == 1 and review[0]["severity"] == "warning", sequences["issues"]
        context = [issue for issue in sequences["issues"] if issue["code"] == "font-variation-context"]
        assert len(context) == 1 and context[0]["severity"] == "warning", sequences["issues"]
        assert not any(issue["code"] == "font-variation-mapping" for issue in sequences["issues"])
        assert len(missing) == 1 and "1 distinct" in missing[0]["detail"] and "U+0041" in missing[0]["detail"]
        assert all(code not in missing[0]["detail"] for code in ("U+034F", "U+180B", "U+200C", "U+FE0F", "U+E0100"))
        for mode, exporter in (("text", scribus.exportEpubTextOnly), ("mixed", scribus.exportEpubTextAndImages)):
            target = directory / (mode + "-unicode-controls.epub")
            exported = exporter(str(target), "urn:test:controls:" + mode, "Unicode control preservation", "en",
                                preserveTextAppearance=True, fonts=[option])
            assert exported["status"] == "exported" and "default-ignorable" in exported["detail"], exported
            with zipfile.ZipFile(target) as archive:
                chapter = ET.fromstring(archive.read("OEBPS/chapter.xhtml"))
                assert sequence_text in "".join(chapter.itertext())
                assert archive.read("OEBPS/fonts/font-1.ttf") == data
            assert scribus.getAllText(frame) == sequence_text
        scribus.setText("A\ufe00", frame)
        variation_report = scribus.epubMixedReadingOrderPreflight(preserveTextAppearance=True, fonts=[option])
        assert variation_report["status"] == "ready", variation_report
        variations = [issue for issue in variation_report["issues"] if issue["code"] == "font-variation-mapping"]
        assert len(variations) == 1 and variations[0]["severity"] == "warning"
        assert "U+0041, U+FE00" in variations[0]["detail"] and "not proof" in variations[0]["detail"]
        for mode, exporter in (("text", scribus.exportEpubTextOnly), ("mixed", scribus.exportEpubTextAndImages)):
            target = directory / (mode + "-variation-mapping.epub")
            exported = exporter(str(target), "urn:test:variation:" + mode, "Variation mapping review", "en",
                                preserveTextAppearance=True, fonts=[option])
            assert exported["status"] == "exported" and "Unicode variation mapping" in exported["detail"], exported
            with zipfile.ZipFile(target) as archive:
                assert "A\ufe00" in "".join(ET.fromstring(archive.read("OEBPS/chapter.xhtml")).itertext())
            assert scribus.getAllText(frame) == "A\ufe00"
    finally:
        scribus.setText(text, frame)

    # Parsing is strict and atomic: no general iterators or user __bool__ calls.
    class NotBoolean:
        def __bool__(self):
            raise AssertionError("Custom truth conversion must not run")

    class NotASequence:
        def __iter__(self):
            raise AssertionError("Arbitrary iterators must not run")

    class NotAKey:
        def __hash__(self):
            return hash("path")

        def __eq__(self, other):
            raise AssertionError("Option parsing must not invoke key equality callbacks")

    custom_key = {NotAKey(): str(source), **{key: value for key, value in option.items() if key != "path"}}

    bad_options = [False, {}, "font.ttf", NotASequence(), [None], [option] * 33, [custom_key],
                   [{}], [dict(option, unknown="no")], [dict(option, path=b"bytes")],
                   [dict(option, path="relative.ttf")], [dict(option, path="")],
                   [dict(option, path=str(source) + "\0")], [dict(option, family="")],
                   [dict(option, family="bad\0family")], [dict(option, family="bad\ud800")],
                   [dict(option, path="/bad\ud800")], [dict(option, family="W" * 257)],
                   [dict(option, licenceConfirmed=False)], [dict(option, licenceConfirmed=1)],
                   [dict(option, licenceConfirmed=NotBoolean())], [dict(option, bold=1)],
                   [dict(option, italic="yes")], [dict(option, bold=NotBoolean())],
                   [option, dict(option)]]
    for key in option:
        missing = dict(option)
        del missing[key]
        bad_options.append([missing])
    for index, bad in enumerate(bad_options):
        expect_error(lambda: scribus.epubMixedReadingOrderPreflight(preserveTextAppearance=True, fonts=bad))
        for exporter in (scribus.exportEpubTextOnly, scribus.exportEpubTextAndImages):
            destination = directory / ("bad-" + str(index) + ".epub")
            expect_error(lambda: exporter(str(destination), "urn:test:bad", "Bad font", "en",
                                          preserveTextAppearance=True, fonts=bad))
            assert not destination.exists()
    # All consent/shape validation precedes any read, even with a missing first file.
    missing = dict(option, path=str(directory / "missing-first.ttf"))
    later = dict(option, family="Other face", licenceConfirmed=False)
    expect_error(lambda: scribus.epubMixedReadingOrderPreflight(preserveTextAppearance=True, fonts=[missing, later]),
                 fragment="licenceConfirmed=True")
    expect_error(lambda: scribus.epubMixedReadingOrderPreflight(fonts=[option]), fragment="preserveTextAppearance=True")
    expect_error(lambda: scribus.epubMixedReadingOrderPreflight(unknownOption=True), kinds=(TypeError,))
    expect_error(lambda: scribus.epubMixedReadingOrderPreflight({}, paragraphStyles={}), kinds=(TypeError,))
    expect_error(lambda: scribus.exportEpubTextOnly("/unused", "id", "title", "en", unexpected=True), kinds=(TypeError,))
    expect_error(lambda: scribus.exportEpubTextOnly("/unused", "id", "title", "en", outputPath="/duplicate"), kinds=(TypeError,))

    # Use real filesystem failures and bounded/malformed/restricted candidates.
    corrupt = directory / "corrupt.ttf"
    corrupt.write_bytes(b"not a font")
    large = directory / "too-large.ttf"
    with large.open("wb") as stream:
        stream.truncate(32 * 1024 * 1024 + 1)
    restricted = directory / "restricted.ttf"
    restricted.write_bytes(font_bytes(face["family"], face["bold"], face["italic"], flags=2))
    for path in (directory, directory / "missing.ttf", corrupt, large, restricted):
        candidate = [dict(option, path=str(path))]
        expect_error(lambda: scribus.epubMixedReadingOrderPreflight(preserveTextAppearance=True, fonts=candidate))
        for exporter in (scribus.exportEpubTextOnly, scribus.exportEpubTextAndImages):
            destination = directory / "file-error.epub"
            expect_error(lambda: exporter(str(destination), "urn:test:bad-file", "Bad font", "en",
                                          preserveTextAppearance=True, fonts=candidate))
            assert not destination.exists()
    for candidate in ([dict(option, family="Wrong family")], [dict(option, bold=not face["bold"])],
                      [dict(option, italic=not face["italic"])]):
        expect_error(lambda: scribus.epubMixedReadingOrderPreflight(preserveTextAppearance=True, fonts=candidate))

    # A valid but unrelated file is a publication binding error, not a reason
    # to ship a private font. Both writer entry points must reject before writing.
    unrelated = directory / "unrelated.ttf"
    unrelated.write_bytes(font_bytes("Unrelated Family"))
    unused = [dict(option, path=str(unrelated), family="Unrelated Family", bold=False, italic=False)]
    unused_report = scribus.epubMixedReadingOrderPreflight(preserveTextAppearance=True, fonts=unused)
    assert unused_report["status"] == "invalid-input", unused_report
    assert any(issue["code"] == "font-assets" and issue["severity"] == "error" for issue in unused_report["issues"])
    for exporter in (scribus.exportEpubTextOnly, scribus.exportEpubTextAndImages):
        destination = directory / "unused-font.epub"
        rejected = exporter(str(destination), "urn:test:unused", "Unused font", "en", preserveTextAppearance=True, fonts=unused)
        assert rejected["status"] == "invalid-input" and "no longer used" in rejected["detail"], rejected
        assert not destination.exists()

    # Distinct valid name aliases still cannot ship the same bytes twice.
    aliases = directory / "aliases.ttf"
    aliases.write_bytes(font_bytes(face["family"], face["bold"], face["italic"], alias="Other valid alias"))
    duplicate_payload = [dict(option, path=str(aliases)), dict(option, path=str(aliases), family="Other valid alias")]
    duplicate_report = scribus.epubMixedReadingOrderPreflight(preserveTextAppearance=True, fonts=duplicate_payload)
    assert duplicate_report["status"] == "invalid-input", duplicate_report
    assert any(issue["code"] == "font-assets" and "Duplicate" in issue["detail"] for issue in duplicate_report["issues"])
    for exporter in (scribus.exportEpubTextOnly, scribus.exportEpubTextAndImages):
        destination = directory / "duplicate-payload.epub"
        result = exporter(str(destination), "urn:test:duplicate", "Duplicate fonts", "en",
                          preserveTextAppearance=True, fonts=duplicate_payload)
        assert result["status"] == "invalid-input" and "Duplicate" in result["detail"], result
        assert not destination.exists()

    # Preflight is not permission/byte caching for a later call.
    assert scribus.epubMixedReadingOrderPreflight(preserveTextAppearance=True, fonts=[option])["status"] == "ready"
    source.write_bytes(b"replaced after preflight")
    for exporter in (scribus.exportEpubTextOnly, scribus.exportEpubTextAndImages):
        destination = directory / "changed-source.epub"
        expect_error(lambda: exporter(str(destination), "urn:test:changed", "Changed font", "en",
                                      preserveTextAppearance=True, fonts=[option]))
        assert not destination.exists()
    source.write_bytes(data)
    assert scribus.getAllText(frame) == text
    assert scribus.getObjectAttributes(frame) == attributes and scribus.getEpubStyleMappings() == styles
    assert scribus.getFont(frame) == original_font
    saved = directory / "font-api-source.sla"
    scribus.saveDocAs(str(saved))
    xml = saved.read_text(encoding="utf-8")
    assert source.name not in xml and str(source) not in xml and "licenceConfirmed" not in xml
    scribus.closeDoc()
    assert scribus.openDoc(str(saved))
    assert scribus.getAllText(frame) == text and scribus.getFont(frame) == original_font
    assert scribus.epubMixedReadingOrderPreflight(preserveTextAppearance=True)["fontAssets"] == []
    scribus.closeDoc()
    assert not any(item.is_dir() and "epub" in item.name for item in directory.iterdir())

# No-document errors remain normal Scripter exceptions, not a crash or a font read.
expect_error(lambda: scribus.epubMixedReadingOrderPreflight(fonts=[option]), kinds=(scribus.NoDocOpenError,))
for exporter in (scribus.exportEpubTextOnly, scribus.exportEpubTextAndImages):
    expect_error(lambda: exporter("/unused", "id", "title", "en", fonts=[option]), kinds=(scribus.NoDocOpenError,))
print("PASS: EPUB font API permission, schema/keyword compatibility, exact package bytes, re-read and source persistence guards")
