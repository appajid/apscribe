#!/usr/bin/env python3
"""Read-only EPUB variable snapshots across native stories, notes and tables.

For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program.
"""
import os
from pathlib import Path
import tempfile
import xml.etree.ElementTree as ET
import zipfile

import scribus

X = "{http://www.w3.org/1999/xhtml}"
publication = ("urn:apscribe:epub-variables-20261028", "Variable Text Proof", "en")
output = Path(os.environ["SCRIBUS_TEST_OUTPUT_DIR"])
assert scribus.openDoc(os.environ["APSCRIBE_EPUB_VARIABLE_SOURCE"])
story = "Variable story"
table = "Variable table"
value = "Current & తెలుగు 😀\u2028continued"
native_details = {"publisher": "Source & తెలుగు Press", "description": "Source <description> 😀\nSecond line",
                  "rights": "Source rights — descriptive, not a verified license", "subject": "Source subject: typography, نشر"}


def exported_text(node):
    text = node.text or ""
    for child in node:
        text += "\u2028" if child.tag == X + "br" else exported_text(child)
        text += child.tail or ""
    return text


def snapshot():
    frames = [(item[0], scribus.getAllText(item[0])) for item in scribus.getPageItems() if item[1] in (4, 17)]
    marks = [(name, pos, scribus.getMark(pos, name)) for name, text in frames
             for pos in range(len(text.encode("utf-16-le")) // 2) if scribus.getMark(pos, name) is not None]
    return frames, marks, scribus.getCellText(0, 0, table), scribus.getVariable("EPUB edition"), scribus.getInfo()


def inspect(path, expected, appearance=False, details=None):
    with zipfile.ZipFile(path) as archive:
        raw = archive.read("OEBPS/chapter.xhtml")
        assert b"STALE" not in raw and b"\xef\xbf\xbc" not in raw
        root = ET.fromstring(raw)
        main = root.find(".//" + X + "main")
        paragraph = main.find(X + "p")
        assert exported_text(paragraph) == "Story: " + expected + " / Source title & తెలుగు / Source author 😀 / Legacy <text>"
        supers = paragraph.findall(".//" + X + "sup")
        assert any(expected in exported_text(node) for node in supers)
        cell = main.find(".//" + X + "td/" + X + "p")
        assert exported_text(cell) == "Cell: " + expected
        assert any(expected in exported_text(node) for node in cell.iter(X + "sub"))
        note = next((p for p in root.findall(".//" + X + "aside[@role='doc-footnote']/" + X + "p")
                     if p.find(X + "a[@role='doc-backlink']") is None), None)
        assert note is not None and exported_text(note) == "Note: " + expected
        assert any(expected in exported_text(node) for node in note.iter(X + "sub"))
        if appearance:
            assert any("font-family:" in node.get("style", "") for node in root.iter(X + "span"))
        assert root.find(".//" + X + "a[@role='doc-noteref']") is not None
        metadata = ET.fromstring(archive.read("OEBPS/content.opf")).find("{http://www.idpf.org/2007/opf}metadata")
        for name, text in (native_details if details is None else details).items():
            elements = metadata.findall("{http://purl.org/dc/elements/1.1/}" + name)
            assert len(elements) == (1 if text else 0), (name, elements)
            if text:
                assert elements[0].text == text


def check(path, expected, appearance=False):
    before = snapshot()
    report = scribus.epubMixedReadingOrderPreflight({}, {}, appearance)
    assert report["status"] == "ready", report
    assert any(issue["code"] == "variable-text-snapshot" and "will not update" in issue["detail"]
               for issue in report["issues"]), report
    assert any(issue["code"] == "publication-metadata" for issue in report["issues"]), report
    result = scribus.exportEpubTextAndImages(str(path), *publication, {}, {}, "", appearance)
    assert result["status"] == "exported", result
    inspect(path, expected, appearance)
    assert snapshot() == before, "EPUB export changed native text, marks or variable values"
    saved = path.read_bytes()
    assert scribus.exportEpubTextAndImages(str(path), *publication)["status"] == "output-exists"
    assert path.read_bytes() == saved


with tempfile.TemporaryDirectory(prefix="epub-variables-", dir=output) as generated:
    directory = Path(generated)
    check(directory / "variables.epub", value)
    check(directory / "appearance.epub", value, True)
    before = snapshot()
    for name, overrides in (("partial", {"publisher": "Export-only <Press> & 😀", "rights": ""}),
                            ("cleared", dict.fromkeys(native_details, ""))):
        report = scribus.epubMixedReadingOrderPreflight({}, {}, False, overrides)
        assert report["status"] == "ready", report
        assert any(issue["code"] == "publication-metadata" for issue in report["issues"]) == (name == "partial")
        path = directory / (name + ".epub")
        assert scribus.exportEpubTextAndImages(str(path), *publication, {}, {}, "", False, overrides)["status"] == "exported"
        inspect(path, value, details=native_details | overrides)
        assert snapshot() == before
    for index, (invalid, error) in enumerate((("metadata", TypeError), ({1: "value"}, TypeError),
                                             ({"publisher": 1}, TypeError), ({"typo": "value"}, ValueError),
                                             ({"subject": "\0"}, ValueError), ({"description": "x" * 16385}, ValueError))):
        path = directory / ("bad-details-" + str(index) + ".epub")
        for mode in (scribus.exportEpubTextOnly, scribus.exportEpubTextAndImages):
            try:
                mode(str(path), *publication, {}, {}, "", False, invalid)
            except error:
                pass
            else:
                raise AssertionError("Expected " + error.__name__)
            assert not path.exists()
    # The same source marks resolve current values on every export, not a cached
    # label from insertion or the first archive. No values are evaluated as code.
    updated = "Updated <edition> & مرحبا\u2028second line"
    scribus.setVariable("EPUB edition", updated)
    check(directory / "updated.epub", updated)
    for index, invalid in enumerate(("new\nparagraph", "tab\tvalue", "\ufffc", "x" * 4097)):
        scribus.setVariable("EPUB edition", invalid)
        before = snapshot()
        assert scribus.epubMixedReadingOrderPreflight()["status"] == "unsupported-content"
        rejected = directory / ("invalid-" + str(index) + ".epub")
        assert scribus.exportEpubTextAndImages(str(rejected), *publication)["status"] == "unsupported-content"
        assert not rejected.exists()
        assert snapshot() == before
    scribus.setVariable("EPUB edition", value)
    saved = directory / "roundtrip.sla"
    scribus.saveDocAs(str(saved))
    scribus.closeDoc()
    assert scribus.openDoc(str(saved))
    check(directory / "reopened.epub", value)
    proof = output / ("variables-" + directory.name + ".epub")
    check(proof, value, True)
scribus.closeDoc()

# The text-only API uses the same resolution policy, including empty values,
# semantic character mapping, direct script position and frame-wide URI links.
assert scribus.newDocument((595, 842), (20, 20, 20, 20), scribus.PORTRAIT,
                           1, scribus.UNIT_POINTS, scribus.PAGE_1, 0, 1)
plain = scribus.createText(40, 40, 350, 200, "Plain variable story")
scribus.setInfo("Plain author", "Plain title", "Plain description")
scribus.setText("Before  after", plain)
plain_value = "Edition <two> & తెలుగు\u2028next"
plain_id = scribus.createVariable("API edition", plain_value)
scribus.insertVariable(plain_id, plain, 7)
empty_id = scribus.createVariable("Empty edition", "")
scribus.insertVariable(empty_id, plain, -1)
scribus.createCharStyle("Variable Strong", features="superscript")
scribus.selectText(7, 1, plain)
scribus.setCharacterStyle("Variable Strong", plain)
scribus.selectText(0, 0, plain)
scribus.setURIAnnotation("https://example.com/edition", plain)
plain_before = scribus.getAllText(plain), scribus.getMark(7, plain)
# A repeated test run should not overwrite an earlier proof.
with tempfile.TemporaryDirectory(prefix="epub-plain-variables-", dir=output) as generated:
    # getInfo() reports an empty value for unnamed documents; give this
    # synthetic source a filename before asserting native metadata preservation.
    scribus.saveDocAs(str(Path(generated) / "plain.sla"))
    path = output / ("plain-" + Path(generated).name + ".epub")
    result = scribus.exportEpubTextOnly(str(path), *publication, {}, {"Variable Strong": "strong"})
    assert result["status"] == "exported", result
    with zipfile.ZipFile(path) as archive:
        root = ET.fromstring(archive.read("OEBPS/chapter.xhtml"))
        body = root.find(".//" + X + "main/" + X + "p")
        assert exported_text(body) == "Before " + plain_value + " after"
        link = body.find(X + "a")
        assert link is not None and link.get("href") == "https://example.com/edition"
        assert exported_text(link.find(X + "strong/" + X + "sup")) == plain_value
        assert ET.fromstring(archive.read("OEBPS/content.opf")).find(".//{http://purl.org/dc/elements/1.1/}description").text == "Plain description"
    assert (scribus.getAllText(plain), scribus.getMark(7, plain)) == plain_before
    overrides = {"publisher": "Text-only Press", "description": "Override <description>", "rights": "", "subject": "Test subject"}
    path = Path(generated) / "metadata.epub"
    assert scribus.exportEpubTextOnly(str(path), *publication, {}, {"Variable Strong": "strong"}, "", False, overrides)["status"] == "exported"
    with zipfile.ZipFile(path) as archive:
        opf = ET.fromstring(archive.read("OEBPS/content.opf"))
        assert opf.find(".//{http://purl.org/dc/elements/1.1/}publisher").text == "Text-only Press"
        assert opf.find(".//{http://purl.org/dc/elements/1.1/}description").text == "Override <description>"
        assert opf.find(".//{http://purl.org/dc/elements/1.1/}rights") is None
    assert scribus.getInfo() == ("Plain author", "Plain title", "Plain description")
    scribus.setInfo("Plain author", "Plain title", "invalid\x01description")
    report = scribus.epubMixedReadingOrderPreflight({}, {"Variable Strong": "strong"})
    assert report["status"] == "invalid-input", report
    assert any(issue["code"] == "publication-details" and issue["severity"] == "error" for issue in report["issues"])
    rejected = Path(generated) / "invalid-native-details.epub"
    assert scribus.exportEpubTextOnly(str(rejected), *publication, {}, {"Variable Strong": "strong"})["status"] == "invalid-input"
    assert not rejected.exists()
    scribus.setInfo("Plain author", "Plain title", "Plain description")
    scribus.insertVariable("page-count", plain, -1)
    rejected = Path(generated) / "print-page-variable.epub"
    assert scribus.exportEpubTextOnly(str(rejected), *publication, {}, {"Variable Strong": "strong"})["status"] == "unsupported-content"
    assert not rejected.exists()
scribus.closeDoc()
print("EPUB_VARIABLES_PASSED", flush=True)
