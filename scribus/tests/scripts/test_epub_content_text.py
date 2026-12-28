#!/usr/bin/env python3
"""Native reflowable line-break and superscript/subscript regression fixture.

For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program.
"""
import os
from pathlib import Path
import struct
import tempfile
import xml.etree.ElementTree as ET
import zipfile

import scribus

X = "{http://www.w3.org/1999/xhtml}"
publication = ("urn:apscribe:epub-content-text", "Reflowable Text Content", "en")
paragraphs = {"Content Heading": 1, "Content Bullet": 0}
characters = {"Content Super": "strong", "Content Sub": "emphasis"}


def u16(text):
    return len(text.encode("utf-16-le")) // 2


def apply_word(word, style):
    scribus.selectText(0, 0, story)
    text = scribus.getAllText(story)
    start = text.index(word)
    scribus.selectText(u16(text[:start]), u16(word), story)
    scribus.setCharacterStyle(style, story)
    scribus.selectText(0, 0, story)


def exported_text(element):
    text = element.text or ""
    for child in element:
        text += "\u2028" if child.tag == X + "br" else exported_text(child)
        text += child.tail or ""
    return text


def snapshot():
    return (scribus.getAllText(story), scribus.getAnchoredObjectOptions(table),
            scribus.getCellText(0, 0, table), scribus.getCellText(0, 1, table))


def export_check(path, preserve=False):
    before = snapshot()
    export_publication = ((publication[0] + ":appearance", "Reflowable Text Appearance", publication[2])
                          if preserve else publication)
    report = scribus.epubMixedReadingOrderPreflight(paragraphs, characters, preserve)
    assert report["status"] == "ready", report
    assert report["blockKinds"] == ["heading", "paragraph", "bullet-item", "table", "paragraph"], report
    assert any(issue["code"] == "text-appearance" for issue in report["issues"]) == preserve
    result = scribus.exportEpubTextAndImages(str(path), *export_publication, paragraphs, characters, "", preserve)
    assert result["status"] == "exported", result
    with zipfile.ZipFile(path) as archive:
        raw = archive.read("OEBPS/chapter.xhtml")
        assert "\u2028" not in raw.decode("utf-8")
        main = ET.fromstring(raw).find(".//" + X + "main")
        assert exported_text(main.find(X + "h1")) == "Title\u2028Two"
        formula = main.find(X + "p")
        assert exported_text(formula) == "H2O x2 😀 తెలుగు\u2028Second\u2028"
        assert exported_text(formula.find(".//" + X + "em//" + X + "sub")) == "2"
        assert exported_text(formula.find(".//" + X + "strong//" + X + "sup")) == "x2"
        assert exported_text(main.find(X + "ul/" + X + "li")) == "Bullet\u2028continued"
        cell_nodes = main.findall(".//" + X + "td")
        assert len(cell_nodes) == 2
        assert exported_text(cell_nodes[0].find(X + "p")) == "Cell\u2028Break"
        assert cell_nodes[0].find(".//" + X + "strong//" + X + "sup") is not None
        assert exported_text(cell_nodes[1].find(".//" + X + "em//" + X + "sub")) == "2"
        styles = [node.get("style", "") for node in main.iter(X + "span")]
        if preserve:
            assert any("font-family:" in style and "font-size: 18pt;" in style and
                       "letter-spacing: 0.03em;" in style and "color: #123456;" in style and
                       "text-decoration: underline;" in style for style in styles), styles
            assert "fonts are not embedded" in result["detail"], result
        else:
            assert not any("font-family:" in style for style in styles), styles
        nav = ET.fromstring(archive.read("OEBPS/nav.xhtml"))
        assert "Title Two" in ["".join(a.itertext()) for a in nav.iter(X + "a")]
    assert snapshot() == before, "Export changed native text or anchors"
    saved = path.read_bytes()
    assert scribus.exportEpubTextAndImages(str(path), *export_publication, paragraphs, characters, "", preserve)["status"] == "output-exists"
    assert path.read_bytes() == saved


output = Path(os.environ["SCRIBUS_TEST_OUTPUT_DIR"])
output.mkdir(parents=True, exist_ok=True)
with tempfile.TemporaryDirectory(prefix="epub-content-", dir=output) as generated:
    directory = Path(generated)
    assert scribus.newDocument((595, 842), (20, 20, 20, 20), scribus.PORTRAIT,
                               1, scribus.UNIT_POINTS, scribus.PAGE_1, 0, 1)
    story = scribus.createText(40, 40, 350, 700, "Content story")
    text = "Title\u2028Two\nH2O x2 😀 తెలుగు\u2028Second\u2028\nBullet\u2028continued\n\nAfter"
    scribus.setText(text, story)
    scribus.defineColorRGB("Content Ink", 18, 52, 86)
    scribus.createCharStyle("Content Super", features="superscript,underline", fontsize=18, tracking=30, fillcolor="Content Ink")
    scribus.createCharStyle("Content Sub", features="subscript")
    scribus.createParagraphStyle("Content Heading")
    scribus.createParagraphStyle("Content Bullet", bullet="•")
    scribus.selectText(0, u16("Title\u2028Two"), story)
    scribus.setParagraphStyle("Content Heading", story)
    apply_word("2", "Content Sub")
    apply_word("x2", "Content Super")
    text = scribus.getAllText(story)
    start = text.index("Bullet")
    scribus.selectText(u16(text[:start]), u16("Bullet\u2028continued"), story)
    scribus.setParagraphStyle("Content Bullet", story)
    scribus.selectText(0, 0, story)
    table = scribus.createTable(420, 40, 120, 60, 1, 2, "Content table")
    scribus.setCellText(0, 0, "Cell\u2028Break", table)
    scribus.setCellText(0, 1, "2", table)
    # Resolve the empty paragraph from the current text, including generated marks.
    text = scribus.getAllText(story)
    insertion = text.rfind("\r\r") + 1
    assert insertion > 0
    scribus.insertAnchoredObject(table, story, u16(text[:insertion]))
    scribus.setAnchoredObjectOptions(table, {"mode": 1})
    source = directory / "source.sla"
    scribus.saveDocAs(str(source))
    scribus.closeDoc()
    tree = ET.parse(source)
    node = next(node for node in tree.iter() if node.get("AutoName") == table)
    for cell, style in zip(node.findall("TableData/Cell"), ("Content Super", "Content Sub")):
        for part in cell.findall("StoryText/Content"):
            part.set("CParent", style)
    styled = directory / "styled.sla"
    tree.write(styled, encoding="UTF-8", xml_declaration=True)
    assert scribus.openDoc(str(styled))
    export_check(directory / "content.epub")
    saved = directory / "roundtrip.sla"
    scribus.saveDocAs(str(saved))
    scribus.closeDoc()
    assert scribus.openDoc(str(saved))
    export_check(directory / "reopened.epub")
    export_check(directory / "appearance.epub", True)
    proof = os.environ.get("APSCRIBE_EPUB_CONTENT_TEXT_PROOF")
    if proof:
        proof = Path(proof)
        assert proof.is_absolute() and proof.parent.is_dir() and not proof.exists()
        proof.write_bytes((directory / "reopened.epub").read_bytes())
        appearance_proof = proof.with_name("appearance.epub")
        assert not appearance_proof.exists()
        appearance_proof.write_bytes((directory / "appearance.epub").read_bytes())
    try:
        scribus.exportEpubTextAndImages(str(directory / "invalid-option.epub"), *publication, paragraphs, characters, "", "yes")
        raise AssertionError("Appearance option accepted a non-boolean value")
    except TypeError:
        assert not (directory / "invalid-option.epub").exists()
    scribus.createCharStyle("Content Conflict", features="superscript,subscript")
    apply_word("x2", "Content Conflict")
    conflict_map = dict(characters, **{"Content Conflict": "strong"})
    report = scribus.epubMixedReadingOrderPreflight(paragraphs, conflict_map)
    assert report["status"] == "unsupported-content", report
    assert any("conflicting superscript/subscript" in issue["detail"] for issue in report["issues"]), report
    rejected = directory / "conflicting.epub"
    assert scribus.exportEpubTextAndImages(str(rejected), *publication, paragraphs, conflict_map)["status"] != "exported"
    assert not rejected.exists()
    scribus.closeDoc()
    # Pixel-aligned JPEG crops are explicit decoded-pixel PNG assets, not
    # recompressed JPEGs or unchanged full-image bytes disguised as crops.
    jpeg = Path(__file__).resolve().parents[3] / "resources/templates/textbased/an_image.jpg"
    source_bytes = jpeg.read_bytes()
    assert scribus.newDocument((595, 842), (20, 20, 20, 20), scribus.PORTRAIT,
                               1, scribus.UNIT_POINTS, scribus.PAGE_1, 0, 1)
    picture = scribus.createImage(40, 40, 80, 60, "JPEG crop content")
    scribus.loadImage(str(jpeg), picture)
    scribus.scaleImage(1, 1, picture)  # Points per source pixel, independent of JPEG DPI.
    scribus.setImageOffset(-2, -1, picture)
    scribus.setEpubImageAltText(picture, "Cropped photograph")
    scribus.setEpubUseImageFrameCrop(picture, True)
    crop_sla = directory / "jpeg-crop.sla"
    scribus.saveDocAs(str(crop_sla))
    scribus.closeDoc()
    assert scribus.openDoc(str(crop_sla))
    preflight = scribus.epubImageFramePreflight(picture)
    assert preflight["status"] == "ready" and preflight["frameCropApplied"], preflight
    assert preflight["mediaType"] == "image/png", preflight
    crop_epub = directory / "jpeg-crop.epub"
    result = scribus.exportEpubTextAndImages(str(crop_epub), "urn:apscribe:jpeg-crop-content", "JPEG Crop Content", "en")
    assert result["status"] == "exported", result
    with zipfile.ZipFile(crop_epub) as archive:
        png = archive.read("OEBPS/images/image-1.png")
        assert png.startswith(b"\x89PNG\r\n\x1a\n")
        assert struct.unpack(">II", png[16:24]) == (80, 60)
        assert "image-1.png" in archive.read("OEBPS/chapter.xhtml").decode("utf-8")
    assert jpeg.read_bytes() == source_bytes
    proof = os.environ.get("APSCRIBE_EPUB_CONTENT_TEXT_PROOF")
    if proof:
        destination = Path(proof).with_name("jpeg-crop.epub")
        assert not destination.exists()
        destination.write_bytes(crop_epub.read_bytes())
    scribus.closeDoc()
    assert scribus.newDocument((595, 842), (20, 20, 20, 20), scribus.PORTRAIT,
                               1, scribus.UNIT_POINTS, scribus.PAGE_1, 0, 1)
    plain = scribus.createText(40, 40, 200, 100, "Appearance text-only")
    scribus.setText("Local font CSS", plain)
    target = directory / "text-only-appearance.epub"
    result = scribus.exportEpubTextOnly(str(target), "urn:apscribe:appearance-text", "Appearance Text", "en", {}, {}, "", True)
    assert result["status"] == "exported" and "fonts are not embedded" in result["detail"], result
    with zipfile.ZipFile(target) as archive:
        assert b"font-family:" in archive.read("OEBPS/chapter.xhtml")
    scribus.closeDoc()
    # IDML prose frequently contains literal U+0009 tabs. Keep the text and
    # character offsets intact, without promising print tab-stop positioning.
    assert scribus.newDocument((595, 842), (20, 20, 20, 20), scribus.PORTRAIT,
                               1, scribus.UNIT_POINTS, scribus.PAGE_1, 0, 1)
    story = scribus.createText(40, 40, 350, 700, "Tabbed imported prose")
    tab_text = "Heading\tతెలుగు\n\tA\t\tB 😀\t\u2028After\tline\t"
    scribus.setText(tab_text, story)
    scribus.createParagraphStyle("Tab Heading")
    scribus.selectText(0, u16("Heading\tతెలుగు"), story)
    scribus.setParagraphStyle("Tab Heading", story)
    scribus.selectText(0, 0, story)
    scribus.createCharStyle("Tab Strong", features="superscript")
    apply_word("B 😀\t", "Tab Strong")
    tab_paragraphs = {"Tab Heading": 1}
    tab_characters = {"Tab Strong": "strong"}
    before = scribus.getAllText(story)
    saved_tabs = directory / "tabs.sla"
    scribus.saveDocAs(str(saved_tabs))
    saved_bytes = saved_tabs.read_bytes()
    for preserve in (False, True):
        for mixed in (False, True):
            report_api = (scribus.epubMixedReadingOrderPreflight if mixed
                          else scribus.epubReadingOrderPreflight)
            report = (report_api(tab_paragraphs, tab_characters, preserve) if mixed
                      else report_api(tab_paragraphs, tab_characters))
            assert report["status"] == "ready", report
            if mixed:
                warnings = [issue for issue in report["issues"] if issue["code"] == "tab-spacing"]
                assert len(warnings) == 1 and "7 tab characters" in warnings[0]["detail"], report
                assert "Print tab stops" in warnings[0]["detail"]
            path = directory / ("tabs-%s-%s.epub" % (mixed, preserve))
            exporter = scribus.exportEpubTextAndImages if mixed else scribus.exportEpubTextOnly
            result = exporter(str(path), "urn:apscribe:tabs:%s:%s" % (mixed, preserve),
                              "Tabbed prose", "te", tab_paragraphs, tab_characters, "", preserve)
            assert result["status"] == "exported", result
            assert "print tab stops" in result["detail"], result
            with zipfile.ZipFile(path) as archive:
                main = ET.fromstring(archive.read("OEBPS/chapter.xhtml")).find(".//" + X + "main")
                assert exported_text(main.find(X + "h1")) == "Heading\tతెలుగు"
                assert exported_text(main.find(X + "p")) == "\tA\t\tB 😀\t\u2028After\tline\t"
                spans = main.findall(".//" + X + "span[@class='scribus-tab']")
                assert len(spans) == 7 and all(node.text == "\t" for node in spans)
                assert main.find(".//" + X + "strong//" + X + "sup/" + X + "span[@class='scribus-tab']") is not None
                assert b".scribus-tab { white-space: pre-wrap; }" in archive.read("OEBPS/styles.css")
            original = path.read_bytes()
            assert exporter(str(path), "urn:apscribe:tabs", "Tabs", "te", tab_paragraphs,
                            tab_characters, "", preserve)["status"] == "output-exists"
            assert path.read_bytes() == original
            assert scribus.getAllText(story) == before and saved_tabs.read_bytes() == saved_bytes
    scribus.closeDoc()
    assert scribus.openDoc(str(saved_tabs))
    assert scribus.getAllText(story) == before
    assert scribus.epubMixedReadingOrderPreflight(tab_paragraphs, tab_characters)["status"] == "ready"
    # Do not accidentally allow other native controls along with tab.
    scribus.setText("One\u2029Two", story)
    report = scribus.epubMixedReadingOrderPreflight(tab_paragraphs, tab_characters)
    assert report["status"] == "unsupported-content", report
    assert any("U+2029" in issue["detail"] and "Character 4" in issue["detail"]
               for issue in report["issues"] if issue["code"] == "story-unsupported"), report
    scribus.closeDoc()
print("EPUB_CONTENT_TEXT_PASSED", flush=True)
