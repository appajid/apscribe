#!/usr/bin/env python3
"""Verify inline EPUB images in real linked stories without modifying anchors.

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
styles = {"Inline heading": 1}
publication = ("urn:apscribe:inline-image-test", "Inline Image Proof", "en")
output = Path(os.environ["SCRIBUS_TEST_OUTPUT_DIR"])
output.mkdir(parents=True, exist_ok=True)
jpeg = Path(__file__).resolve().parents[3] / "resources/templates/textbased/an_image.jpg"
assert jpeg.is_file()


def u16(text):
    return len(text.encode("utf-16-le")) // 2


def png_bytes():
    def chunk(kind, data):
        return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data) & 0xffffffff)
    pixels = b"".join(b"\0" + b"".join(bytes((x * 40, y * 40, 10)) for x in range(4)) for y in range(4))
    return (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", 4, 4, 8, 2, 0, 0, 0))
            + chunk(b"IDAT", zlib.compress(pixels)) + chunk(b"IEND", b""))


def insert_at_word(image, frame, word):
    text = scribus.getAllText(frame)
    return scribus.insertAnchoredObject(image, frame, u16(text[:text.index(word)]))


def export_and_check(destination):
    before = scribus.getAllText(story)
    options = scribus.getAnchoredObjectOptions(picture)
    report = scribus.epubMixedReadingOrderPreflight(styles)
    assert report["status"] == "ready", report
    assert report["blockKinds"] == ["heading", "paragraph", "paragraph", "image", "paragraph"], report
    assert report["imageMediaTypes"] == ["image/png", "image/png", "image/jpeg", "image/png", "image/png"], report
    warnings = [issue for issue in report["issues"] if issue["code"] == "inline-image-fidelity"]
    assert len(warnings) == 4 and all(issue["severity"] == "warning" for issue in warnings), report
    result = scribus.exportEpubTextAndImages(str(destination), *publication, styles)
    assert result["status"] == "exported", result
    with zipfile.ZipFile(destination) as archive:
        raw = archive.read("OEBPS/chapter.xhtml")
        assert b"\x19" not in raw and "\ufffc" not in raw.decode("utf-8")
        chapter = ET.fromstring(raw)
        main = chapter.find(".//" + X + "main")
        assert [element.tag for element in main] == [X + "h1", X + "p", X + "p", X + "figure", X + "p"]
        paragraph = main[1]
        assert paragraph.text == "Before 😀 తెలుగు ", ET.tostring(paragraph)
        assert [element.tag for element in paragraph] == [X + "img"] * 3
        assert [element.tail for element in paragraph] == ["between ", "", "after"] or \
               [element.tail for element in paragraph] == ["between ", None, "after"], ET.tostring(paragraph)
        assert [element.get("alt") for element in paragraph] == ["Crop & తెలుగు", "Crop & తెలుగు", ""]
        assert paragraph[0].get("style") == "width: 25%;"
        assert paragraph[2].get("role") == "presentation"
        images = main.findall(".//" + X + "img")
        assert len(images) == 5
        resources = [archive.read("OEBPS/" + item.get("src")) for item in images]
        assert resources[0] == resources[1] and struct.unpack_from(">II", resources[0], 16) == (2, 2)
        assert resources[2] == jpeg.read_bytes()
        assert resources[3] == resources[4] == png.read_bytes()
        assert images[-1].tail == "End" and images[-1].get("alt") == "Second story"
        assert "Title" in archive.read("OEBPS/nav.xhtml").decode("utf-8")
    assert scribus.getAllText(story) == before
    assert scribus.getAnchoredObjectOptions(picture) == options
    previous = destination.read_bytes()
    assert scribus.exportEpubTextAndImages(str(destination), *publication, styles)["status"] == "output-exists"
    assert destination.read_bytes() == previous
    return report


def rejected(name, fragment):
    report = scribus.epubMixedReadingOrderPreflight(styles)
    assert report["status"] == "unsupported-content", (name, report)
    assert any(fragment in issue["detail"] for issue in report["issues"] if issue["severity"] == "error"), (name, report)
    target = directory / (name + ".epub")
    assert scribus.exportEpubTextAndImages(str(target), *publication, styles)["status"] != "exported"
    assert not target.exists()


def export_captions(destination):
    assert scribus.epubMixedReadingOrderPreflight(styles)["status"] == "ready"
    result = scribus.exportEpubTextAndImages(str(destination), *publication, styles)
    assert result["status"] == "exported", result
    with zipfile.ZipFile(destination) as archive:
        root = ET.fromstring(archive.read("OEBPS/chapter.xhtml"))
        groups = root.findall(".//" + X + "span[@role='figure']")
        assert len(groups) == 2
        ids = []
        for group in groups:
            assert group.get("style") == "width: 25%;"
            image, caption = list(group)
            assert image.tag == X + "img" and image.get("alt") == "Crop & తెలుగు"
            assert image.get("style") == "width: 100%;"
            assert caption.text == "Do not lose this caption"
            assert caption.get("class") == "scribus-inline-caption scribus-align-center"
            assert caption.get("style") == "font-size: 125%;"
            assert group.get("aria-labelledby") == caption.get("id")
            ids.append(caption.get("id"))
        assert len(set(ids)) == 2
        paragraph = root.find(".//" + X + "main")[1]
        assert paragraph.text == "Before 😀 తెలుగు "
        assert groups[0].tail == "between " and paragraph[-1].tail == "after"
        assert paragraph.find(X + "figure") is None


with tempfile.TemporaryDirectory(prefix="epub-inline-", dir=output) as generated:
    directory = Path(generated)
    png = directory / "source.png"
    png.write_bytes(png_bytes())
    assert scribus.newDocument((595, 842), (20, 20, 20, 20), scribus.PORTRAIT,
                               1, scribus.UNIT_POINTS, scribus.PAGE_1, 0, 1)
    scribus.createParagraphStyle("Inline heading")
    story = scribus.createText(40, 40, 220, 50, "Inline story")
    follower = scribus.createText(40, 200, 220, 250, "Continuation")
    scribus.setText("Title\nBefore 😀 తెలుగు between after\nLast", story)
    scribus.selectText(0, 5, story)
    scribus.setParagraphStyle("Inline heading", story)
    scribus.selectText(0, 0, story)
    scribus.linkTextFrames(story, follower)
    picture = scribus.createImage(300, 40, 2, 2, "Inline crop")
    scribus.loadImage(str(png), picture)
    scribus.setImageScale(4 / 3, 4 / 3, picture)
    scribus.setImageOffset(-1, -1, picture)
    scribus.setEpubImageAltText(picture, "Crop & తెలుగు")
    scribus.setEpubImageWidthPercent(picture, 25)
    scribus.setEpubUseImageFrameCrop(picture, True)
    insert_at_word(picture, story, "between")
    insert_at_word(picture, story, "after")
    decoration = scribus.createImage(300, 80, 10, 10, "Inline decoration")
    scribus.loadImage(str(jpeg), decoration)
    scribus.setEpubImageDecorative(decoration, True)
    insert_at_word(decoration, story, "after")
    standalone = scribus.createImage(300, 120, 10, 10, "Independent image")
    scribus.loadImage(str(png), standalone)
    scribus.setEpubImageAltText(standalone, "Between stories")
    second = scribus.createText(40, 500, 220, 100, "Second story")
    scribus.setText("Start End", second)
    other = scribus.createImage(300, 160, 10, 10, "Other inline")
    scribus.loadImage(str(png), other)
    scribus.setEpubImageAltText(other, "Second story")
    insert_at_word(other, second, "End")
    for frame, rank in ((story, 1), (second, 3)):
        scribus.setObjectAttributes([{"Name": "scribus:epub-reading-order", "Type": "Integer",
                                     "Value": str(rank), "Parameter": "", "Relationship": "",
                                     "RelationshipTo": "", "AutoAddTo": ""}], frame)
    scribus.setEpubImageReadingOrder(standalone, 2)
    export_and_check(directory / "first.epub")
    source = directory / "roundtrip.sla"
    scribus.saveDocAs(str(source))
    scribus.closeDoc()
    assert scribus.openDoc(str(source))
    export_and_check(directory / "roundtrip.epub")
    proof = os.environ.get("APSCRIBE_EPUB_INLINE_PROOF")
    if proof:
        proof = Path(proof)
        assert proof.is_absolute() and not proof.exists()
        proof.write_bytes((directory / "roundtrip.epub").read_bytes())
    assert scribus.epubReadingOrderPreflight(styles)["status"] == "unsupported-content"
    text_only = directory / "text-only.epub"
    assert scribus.exportEpubTextOnly(str(text_only), *publication, styles)["status"] != "exported"
    assert not text_only.exists()
    scribus.setEpubImageAltText(picture, "")
    fallback = scribus.epubMixedReadingOrderPreflight(styles)
    assert fallback["status"] == "ready", fallback
    assert any(issue["code"] == "image-description-fallback" and issue["severity"] == "warning"
               for issue in fallback["issues"]), fallback
    fallback_path = directory / "filename-fallback.epub"
    assert scribus.exportEpubTextAndImages(str(fallback_path), *publication, styles)["status"] == "exported"
    with zipfile.ZipFile(fallback_path) as archive:
        root = ET.fromstring(archive.read("OEBPS/chapter.xhtml"))
        image = root.find(".//" + X + "img")
        assert image.get("alt") == png.name
        assert image.get("role") != "presentation"
    # The generic getObjectAttributes API only resolves page items, not anchors.
    # Metadata non-mutation is checked by the native image-review test instead.
    scribus.setEpubImageAltText(picture, "Crop & తెలుగు")
    scribus.setEpubImageCaption(picture, "Do not lose this caption")
    scribus.setEpubImageCaptionAlignment(picture, "center")
    scribus.setEpubImageCaptionSizePercent(picture, 125)
    export_captions(directory / "inline-captions.epub")
    captions_sla = directory / "captions.sla"
    scribus.saveDocAs(str(captions_sla))
    scribus.closeDoc()
    assert scribus.openDoc(str(captions_sla))
    export_captions(directory / "inline-captions-reopened.epub")
    proof = os.environ.get("APSCRIBE_EPUB_CAPTION_PROOF")
    if proof:
        proof = Path(proof)
        assert proof.is_absolute() and not proof.exists()
        proof.write_bytes((directory / "inline-captions-reopened.epub").read_bytes())
    scribus.setEpubImageCaption(picture, "")
    scribus.setAnchoredObjectOptions(picture, {"mode": 1})
    report = scribus.epubMixedReadingOrderPreflight(styles)
    assert report['status'] == 'ready', report
    assert any(i['code'] == 'anchored-block-reflow' for i in report['issues']), report
    mixed = directory / 'above-line-mixed.epub'
    assert scribus.exportEpubTextAndImages(str(mixed), *publication, styles)['status'] == 'exported'
    with zipfile.ZipFile(mixed) as archive:
        root = ET.fromstring(archive.read('OEBPS/chapter.xhtml'))
        assert len(root.findall('.//' + X + 'img')) == 5
        assert root.find('.//' + X + 'figure/' + X + "img[@alt='Crop & తెలుగు']") is not None
        assert 'Before 😀 తెలుగు ' in ''.join(root.itertext()) and 'between ' in ''.join(root.itertext())
    scribus.setAnchoredObjectOptions(picture, {"mode": 2, "xOffset": 36, "yOffset": 12,
                                            "wrapMode": 1, "wrapLeft": 4, "wrapRight": 6})
    floating = export_and_check(directory / "floating.epub")
    warnings = [issue for issue in floating["issues"] if issue["code"] == "floating-anchor-reflow"]
    assert len(warnings) == 2 and all(issue["severity"] == "warning" for issue in warnings), floating
    floating_sla = directory / "floating.sla"
    scribus.saveDocAs(str(floating_sla))
    scribus.closeDoc()
    assert scribus.openDoc(str(floating_sla))
    assert scribus.getAnchoredObjectOptions(picture)["mode"] == 2
    reopened_options = scribus.getAnchoredObjectOptions(picture)
    for key, expected in {"xOffset": 36, "yOffset": 12, "wrapMode": 1, "wrapLeft": 4, "wrapRight": 6}.items():
        assert reopened_options[key] == expected, (key, reopened_options)
    export_and_check(directory / "floating-reopened.epub")
    proof = os.environ.get("APSCRIBE_EPUB_FLOATING_IMAGE_PROOF")
    if proof:
        proof = Path(proof)
        assert proof.is_absolute() and not proof.exists()
        proof.write_bytes((directory / "floating-reopened.epub").read_bytes())
    scribus.setAnchoredObjectOptions(picture, {"mode": 0})
    png.rename(directory / "missing.png")
    rejected("missing-link", "cannot be read")
    (directory / "missing.png").rename(png)
    table = scribus.createTable(300, 200, 40, 40, 2, 2, "Inline table")
    insert_at_word(table, second, "End")
    report = scribus.epubMixedReadingOrderPreflight(styles)
    assert report['status'] == 'ready', report
    target = directory / 'mixed-table.epub'
    assert scribus.exportEpubTextAndImages(str(target), *publication, styles)['status'] == 'exported'
    with zipfile.ZipFile(target) as archive:
        root = ET.fromstring(archive.read('OEBPS/chapter.xhtml'))
        assert root.find('.//' + X + 'table') is not None and 'End' in ''.join(root.itertext())
    scribus.closeDoc()

    # Isolated above-line figures retain their existing caption/width behavior.
    assert scribus.newDocument((595, 842), (20, 20, 20, 20), scribus.PORTRAIT,
                               1, scribus.UNIT_POINTS, scribus.PAGE_1, 0, 1)
    story = scribus.createText(40, 40, 350, 500, "Above-line story")
    scribus.setText("Before\n\nAfter", story)
    figure = scribus.createImage(400, 40, 20, 20, "Above-line figure")
    scribus.loadImage(str(png), figure)
    scribus.setEpubImageAltText(figure, "Standalone anchored image")
    scribus.setEpubImageCaption(figure, "Above-line & తెలుగు")
    scribus.setEpubImageCaptionAlignment(figure, "right")
    scribus.setEpubImageCaptionSizePercent(figure, 150)
    scribus.setEpubImageWidthPercent(figure, 60)
    scribus.insertAnchoredObject(figure, story, 7)
    scribus.setAnchoredObjectOptions(figure, {"mode": 1})
    following = scribus.createImage(400, 100, 20, 20, "Following inline image")
    scribus.loadImage(str(png), following)
    scribus.setEpubImageAltText(following, "Later image")
    scribus.insertAnchoredObject(following, story, u16(scribus.getAllText(story)))

    def export_above_line(destination):
        before = scribus.getAllText(story)
        anchor = scribus.getAnchoredObjectOptions(figure)
        result = scribus.epubMixedReadingOrderPreflight()
        assert result["status"] == "ready", result
        assert result["blockKinds"] == ["paragraph", "image", "paragraph"], result
        assert result["imageIndices"] == [-1, 0, -1], result
        assert scribus.exportEpubTextAndImages(str(destination), *publication)["status"] == "exported"
        with zipfile.ZipFile(destination) as archive:
            main = ET.fromstring(archive.read("OEBPS/chapter.xhtml")).find(".//" + X + "main")
            # Auto book-title h1 precedes the three source content blocks.
            assert [element.tag for element in main] == [X + "h1", X + "p", X + "figure", X + "p"]
            assert main[1].text == "Before" and main[3].text == "After"
            assert main[3].find(X + "img").get("alt") == "Later image"
            assert main[2].get("style") == "width: 60%; max-width: 100%;"
            caption = main[2].find(X + "figcaption")
            assert caption.text == "Above-line & తెలుగు"
            assert caption.get("class") == "scribus-align-right"
            assert caption.get("style") == "font-size: 150%;"
            assert archive.read("OEBPS/images/image-1.png") == png.read_bytes()
            assert archive.read("OEBPS/images/image-2.png") == png.read_bytes()
        assert scribus.getAllText(story) == before
        assert scribus.getAnchoredObjectOptions(figure) == anchor

    export_above_line(directory / "above-line.epub")
    source = directory / "above-line.sla"
    scribus.saveDocAs(str(source))
    scribus.closeDoc()
    assert scribus.openDoc(str(source))
    export_above_line(directory / "above-line-reopened.epub")
    proof = os.environ.get("APSCRIBE_EPUB_ABOVE_LINE_PROOF")
    if proof:
        proof = Path(proof)
        assert proof.is_absolute() and not proof.exists()
        proof.write_bytes((directory / "above-line-reopened.epub").read_bytes())
    scribus.closeDoc()

print("EPUB_INLINE_IMAGES_PASSED", flush=True)
