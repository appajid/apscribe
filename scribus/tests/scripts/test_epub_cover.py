#!/usr/bin/env python3
"""Explicit, read-only cover snapshots through both EPUB export entry points.

For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program.
"""
import os
from pathlib import Path
import struct
import tempfile
import xml.etree.ElementTree as ET
import zipfile
import zlib

import scribus

X = "{http://www.w3.org/1999/xhtml}"
O = "{http://www.idpf.org/2007/opf}"
E = "{http://www.idpf.org/2007/ops}"
output = Path(os.environ["SCRIBUS_TEST_OUTPUT_DIR"])
jpeg = Path(__file__).resolve().parents[3] / "resources/templates/textbased/an_image.jpg"
assert jpeg.is_file()


def chunk(kind, data):
    return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data) & 0xFFFFFFFF)


def png():
    width, height = 600, 900
    pixels = b"".join(b"\0" + (b"\xe9\xc4\x6a" if 150 <= row < 225 or 675 <= row < 750 else b"\x26\x46\x73") * width
                      for row in range(height))
    return (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 2, 0, 0, 0))
            + chunk(b"tEXt", b"Fixture\0Synthetic metadata is retained")
            + chunk(b"IDAT", zlib.compress(pixels)) + chunk(b"IEND", b""))


def inspect(path, image_bytes, media, description, body_image=False):
    with zipfile.ZipFile(path) as archive:
        opf = ET.fromstring(archive.read("OEBPS/content.opf"))
        manifest = {node.get("id"): node for node in opf.findall(O + "manifest/" + O + "item")}
        covers = [node for node in manifest.values() if "cover-image" in node.get("properties", "").split()]
        assert len(covers) == 1
        image = covers[0]
        assert image.get("media-type") == media
        assert archive.read("OEBPS/" + image.get("href")) == image_bytes
        spine = [manifest[node.get("idref")].get("href") for node in opf.findall(O + "spine/" + O + "itemref")]
        assert spine == ["cover.xhtml", "chapter.xhtml"], spine
        root = ET.fromstring(archive.read("OEBPS/cover.xhtml"))
        cover = root.find(X + "body/" + X + "main")
        assert cover.get(E + "type") == "cover"
        picture = cover.find(X + "img")
        assert picture.get("role") == "doc-cover" and picture.get("alt") == description
        assert picture.get("src") == image.get("href")
        assert len(root.findall(".//" + X + "img")) == 1
        body = ET.fromstring(archive.read("OEBPS/chapter.xhtml"))
        assert "Native body తెలుగు remains editable" in "".join(body.itertext())
        if body_image:
            pictures = body.findall(".//" + X + "img")
            assert len(pictures) == 1
            assert archive.read("OEBPS/" + pictures[0].get("src")) == image_bytes
        nav = ET.fromstring(archive.read("OEBPS/nav.xhtml"))
        landmarks = [node for node in nav.iter(X + "nav") if node.get(E + "type") == "landmarks"]
        assert len(landmarks) == 1
        links = landmarks[0].findall(".//" + X + "a")
        assert len(links) == 1 and links[0].get(E + "type") == "cover" and links[0].get("href") == "cover.xhtml"
        assert "max-height: 100vh" in archive.read("OEBPS/styles.css").decode()


assert scribus.newDocument(scribus.PAPER_A4, (36, 36, 36, 36), scribus.PORTRAIT,
                          1, scribus.UNIT_POINTS, scribus.PAGE_1, 0, 1)
frame = scribus.createText(40, 40, 350, 120, "Cover source text")
scribus.setText("Native body తెలుగు remains editable", frame)
scribus.createParagraphStyle("Cover Body")
scribus.setParagraphStyle("Cover Body", frame)
scribus.setEpubStyleMappings({"Cover Body": 0}, {})
text = scribus.getAllText(frame)
maps = scribus.getEpubStyleMappings()
attrs = scribus.getObjectAttributes(frame)
assert scribus.epubMixedReadingOrderPreflight()["cover"] is None
with tempfile.TemporaryDirectory(prefix="epub-cover-", dir=output) as generated:
    directory = Path(generated)
    cover_png = directory / "chosen-cover.dat"  # Content detection, not extension guessing.
    png_bytes = png()
    cover_png.write_bytes(png_bytes)
    alt = "Synthetic blue cover with two gold bands — Title తెలుగు & <artwork> 😀"
    for label, source, media, description in (("png", cover_png, "image/png", alt),
                                               ("jpeg", jpeg, "image/jpeg", "Repository photograph used as a cover fixture")):
        image_bytes = source.read_bytes()
        cover = {"path": str(source), "altText": description}
        text_report = scribus.epubReadingOrderPreflight({}, {}, 1, cover)
        mixed = scribus.epubMixedReadingOrderPreflight({}, {}, False, {}, 1, cover)
        expected = {"fileName": "cover.xhtml", "mediaType": media, "byteSize": len(image_bytes), "altText": description}
        assert text_report["status"] == mixed["status"] == "ready", (text_report, mixed)
        assert text_report["cover"] == mixed["cover"] == expected
        assert len(mixed["chapters"]) == 1 and mixed["chapters"][0]["fileName"] == "chapter.xhtml"
        assert any(issue["code"] == "cover-fidelity" for issue in mixed["issues"])
        for mode, exporter in (("text", scribus.exportEpubTextOnly), ("mixed", scribus.exportEpubTextAndImages)):
            path = output / (mode + "-" + label + "-" + directory.name + ".epub")
            arguments = (str(path), "urn:apscribe:" + path.stem, "Cover proof " + path.stem, "te", {}, {}, "", False, {}, 1, cover)
            result = exporter(*arguments)
            assert result["status"] == "exported", result
            assert "embedded metadata" in result["detail"]
            inspect(path, image_bytes, media, description)
            saved = path.read_bytes()
            assert exporter(*arguments)["status"] == "output-exists"
            assert path.read_bytes() == saved
            assert scribus.getAllText(frame) == text and scribus.getEpubStyleMappings() == maps
            assert scribus.getObjectAttributes(frame) == attrs
            assert source.read_bytes() == image_bytes
    # Empty descriptions use the linked basename without changing the document.
    fallback_cover = {"path": str(cover_png), "altText": ""}
    fallback_report = scribus.epubMixedReadingOrderPreflight({}, {}, False, {}, 1, fallback_cover)
    assert fallback_report["status"] == "ready", fallback_report
    assert fallback_report["cover"]["altText"] == cover_png.name
    fallback_path = output / ("filename-cover-" + directory.name + ".epub")
    assert scribus.exportEpubTextAndImages(str(fallback_path), "urn:apscribe:filename-cover",
        "Filename cover", "en", {}, {}, "", False, {}, 1, fallback_cover)["status"] == "exported"
    inspect(fallback_path, png_bytes, "image/png", cover_png.name)
    # Invalid source/options must raise, never silently create a no-cover book.
    corrupt = directory / "corrupt.png"
    corrupt.write_bytes(b"not a PNG")
    large = directory / "large.png"
    with large.open("wb") as stream:
        stream.truncate(32 * 1024 * 1024 + 1)
    bad_options = [True, [], "cover.png", {}, {"path": str(cover_png)},
                   {"path": str(cover_png), "altText": alt, "decorative": True},
                   {"path": b"bytes", "altText": alt}, {"path": str(cover_png), "altText": False},
                   {"path": "relative.png", "altText": alt}, {"path": str(directory), "altText": alt},
                   {"path": str(directory / "missing.png"), "altText": alt},
                   {"path": str(corrupt), "altText": alt}, {"path": str(large), "altText": alt},
                   {"path": str(cover_png) + "\0", "altText": alt}]
    bad_options += [{"path": str(cover_png), "altText": bad} for bad in ("a" * 4097, "\x01", "\ufffc", "\ud800")]
    for index, cover in enumerate(bad_options):
        for probe in (lambda: scribus.epubReadingOrderPreflight({}, {}, 1, cover),
                      lambda: scribus.epubMixedReadingOrderPreflight({}, {}, False, {}, 1, cover)):
            try:
                probe()
            except (TypeError, ValueError, UnicodeError):
                pass
            else:
                raise AssertionError((index, "bad cover accepted by preflight"))
        for exporter in (scribus.exportEpubTextOnly, scribus.exportEpubTextAndImages):
            path = directory / ("invalid-" + str(index) + ".epub")
            try:
                exporter(str(path), "urn:apscribe:bad-cover", "Bad cover", "en", {}, {}, "", False, {}, 1, cover)
            except (TypeError, ValueError, UnicodeError):
                pass
            else:
                raise AssertionError((index, "bad cover accepted by export"))
            assert not path.exists()
    cover = {"path": str(cover_png), "altText": alt}
    scribus.createParagraphStyle("Unmapped Cover Body")
    scribus.setParagraphStyle("Unmapped Cover Body", frame)
    blocked = directory / "blocked-body.epub"
    assert scribus.exportEpubTextAndImages(str(blocked), "urn:apscribe:blocked-cover", "Blocked", "en", {}, {}, "", False, {}, 1, cover)["status"] == "unsupported-content"
    assert not blocked.exists()
    scribus.setParagraphStyle("Cover Body", frame)
    sla = directory / "roundtrip.sla"
    assert scribus.saveDocAs(str(sla))
    saved_xml = sla.read_text(encoding="utf-8")
    assert str(cover_png) not in saved_xml and alt not in saved_xml
    scribus.closeDoc()
    assert scribus.openDoc(str(sla))
    assert scribus.epubReadingOrderPreflight()["cover"] is None
    assert scribus.getAllText(frame) == text and scribus.getEpubStyleMappings() == maps
    no_cover = directory / "no-cover.epub"
    assert scribus.exportEpubTextOnly(str(no_cover), "urn:apscribe:no-cover", "No cover", "te", {}, {}, "", False, {}, 1, None)["status"] == "exported"
    with zipfile.ZipFile(no_cover) as archive:
        assert "OEBPS/cover.xhtml" not in archive.namelist()
        assert b"cover-image" not in archive.read("OEBPS/content.opf")
    # Reusing the cover file as an independent body image must not exclude it.
    picture = scribus.createImage(40, 200, 120, 180, "Independent cover artwork")
    scribus.loadImage(str(cover_png), picture)
    scribus.setEpubImageAltText(picture, "Independent body artwork")
    scribus.setEpubImageReadingOrder(picture, 2)
    scribus.setObjectAttributes([{"Name": "scribus:epub-reading-order", "Type": "Integer", "Value": "1",
        "Parameter": "", "Relationship": "", "RelationshipTo": "", "AutoAddTo": ""}], frame)
    body_output = directory / "independent-artwork.epub"
    result = scribus.exportEpubTextAndImages(str(body_output), "urn:apscribe:independent-cover-artwork", "Independent artwork", "te", {}, {}, "", False, {}, 1, cover)
    assert result["status"] == "exported", result
    inspect(body_output, png_bytes, "image/png", alt, True)
scribus.closeDoc()
print("EPUB_COVER_PASSED", flush=True)
