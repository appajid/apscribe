#!/usr/bin/env python3
"""Verify compound EPUB numbering against native list marks and SLA round trips.

For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program.
"""
import os
from pathlib import Path
import tempfile
import xml.etree.ElementTree as ET
import zipfile

import scribus

namespace = "{http://www.w3.org/1999/xhtml}"
styles = {"Number parent": 0, "Number child": 0, "Number alternate": 0, "After numbering": 0}
lines = ["Parent", "Child one", "Child two", "Next parent", "Child three", "After list"]
expected_markers = ["3.", "3.2.", "3.3.", "4.", "4.2."]
output = Path(os.environ["SCRIBUS_TEST_OUTPUT_DIR"])
output.mkdir(parents=True, exist_ok=True)


def native_markers(frame):
    scribus.selectText(0, 0, frame)
    return [scribus.getMark(index, frame)["Text"]
            for index, char in enumerate(scribus.getAllText(frame)) if char == "\x19"]


def ordinal(value, kind):
    if kind == "1":
        return str(value)
    if kind in ("a", "A"):
        return chr(ord(kind) + value - 1)
    result = ""
    for number, symbol in ((1000, "M"), (900, "CM"), (500, "D"), (400, "CD"),
                           (100, "C"), (90, "XC"), (50, "L"), (40, "XL"),
                           (10, "X"), (9, "IX"), (5, "V"), (4, "IV"), (1, "I")):
        while value >= number:
            result += symbol
            value -= number
    return result.lower() if kind == "i" else result


def validate_export(path, expected=expected_markers):
    result = scribus.exportEpubTextOnly(str(path), "urn:apscribe:nested-decimal-test",
                                       "Nested Decimal Numbering", "en", styles)
    assert result["status"] == "exported", result
    with zipfile.ZipFile(path) as archive:
        chapter = ET.fromstring(archive.read("OEBPS/chapter.xhtml"))
        labels = []

        def visit_list(node, prefix=""):
            start = int(node.get("start", "1"))
            for value, item in enumerate(node, start):
                assert item.tag == namespace + "li"
                label = prefix + ordinal(value, node.get("type", "1")) + "."
                labels.append(label)
                if prefix:
                    assert node.get("role") == "list"
                    assert item.get("style") == "list-style-type: none;"
                    marker = item.find(namespace + "span")
                    assert marker is not None and marker.text == label, (marker, label)
                    assert marker.get("aria-hidden") == "true" and marker.get("dir") == "ltr"
                for child in item.findall(namespace + "ol"):
                    assert not prefix, "Exporter admitted unsupported deeper numbering"
                    visit_list(child, label)

        for outer in chapter.find(".//" + namespace + "main").findall(namespace + "ol"):
            visit_list(outer)
        assert labels == expected, (labels, expected)
        content = "".join(chapter.itertext())
        assert all(line in content for line in lines), content
        assert "\x19" not in content
    assert native_markers(frame) == expected, "Export changed native numbering"
    # Existing output must still be preserved on a second export request.
    before = path.read_bytes()
    repeated = scribus.exportEpubTextOnly(str(path), "urn:apscribe:nested-decimal-test",
                                         "Nested Decimal Numbering", "en", styles)
    assert repeated["status"] != "exported" and path.read_bytes() == before


assert scribus.newDocument((595, 842), (20, 20, 20, 20), scribus.PORTRAIT,
                           1, scribus.UNIT_POINTS, scribus.PAGE_1, 0, 1)
for name in styles:
    scribus.createParagraphStyle(name)
frame = scribus.createText(40, 40, 400, 650, "Compound numbering")
scribus.setText("\n".join(lines), frame)
scribus.setParagraphStyle("Number parent", frame)
offset = 0
for index, line in enumerate(lines):
    if index in (1, 2, 4, 5):
        scribus.selectText(offset, len(line), frame)
        scribus.setParagraphStyle("After numbering" if index == 5 else
                                 "Number alternate" if index == 2 else "Number child", frame)
    offset += len(line) + 1
scribus.selectText(0, 0, frame)

with tempfile.TemporaryDirectory(prefix="epub-nested-decimal-", dir=output) as directory:
    directory = Path(directory)
    source = directory / "nested.sla"
    scribus.saveDocAs(str(source))
    scribus.closeDoc()
    tree = ET.parse(source)
    definitions = {node.get("Name"): node for node in tree.iter("ParagraphStyle")}
    for name, level, start in (("Number parent", "0", "3"), ("Number child", "1", "2"),
                               ("Number alternate", "1", "2")):
        for key, value in {"Numeration": "1", "NumerationName": "<local block>",
                           "NumerationFormat": "0", "NumerationLevel": level,
                           "NumerationStart": start, "NumerationPrefix": "",
                           "NumerationSuffix": ".", "NumerationRestart": "0"}.items():
            definitions[name].set(key, value)
    tree.write(source, encoding="UTF-8", xml_declaration=True)
    assert scribus.openDoc(str(source))
    scribus.updateDocument()
    assert native_markers(frame) == expected_markers, native_markers(frame)
    preflight = scribus.epubReadingOrderPreflight(styles)
    assert preflight["status"] == "ready", preflight
    assert preflight["paragraphs"] == lines
    assert preflight["listLevels"] == [0, 1, 1, 0, 1, 0]
    assert preflight["listStarts"] == [True, True, False, False, True, False]
    validate_export(directory / "first.epub")
    roundtrip = directory / "roundtrip.sla"
    scribus.saveDocAs(str(roundtrip))
    scribus.closeDoc()
    assert scribus.openDoc(str(roundtrip))
    scribus.updateDocument()
    assert native_markers(frame) == expected_markers
    validate_export(directory / "roundtrip.epub")
    proof = os.environ.get("APSCRIBE_EPUB_NESTED_PROOF")
    if proof:
        proof = Path(proof)
        assert proof.is_absolute() and not proof.exists()
        proof.write_bytes((directory / "roundtrip.epub").read_bytes())
    scribus.closeDoc()

    # All 25 supported parent/child combinations, plus a child-format change
    # inside the same parent. Compare every XHTML label to real native marks.
    formats = ((0, "1"), (2, "i"), (3, "I"), (4, "a"), (5, "A"))
    profiles = [(parent, child, child) for parent in formats for child in formats]
    profiles += [(parent, child, alternate) for parent, child, alternate in (
        (formats[0], formats[3], formats[0]),
        (formats[2], formats[3], formats[0]),
        (formats[3], formats[1], formats[4]),
    )]
    for case, (parent, child, alternate) in enumerate(profiles):
        altered = ET.parse(source)
        for node in altered.iter("ParagraphStyle"):
            fmt = {"Number parent": parent, "Number child": child,
                   "Number alternate": alternate}.get(node.get("Name"))
            if fmt:
                node.set("NumerationFormat", str(fmt[0]))
        path = directory / ("mixed-%d.sla" % case)
        altered.write(path, encoding="UTF-8", xml_declaration=True)
        assert scribus.openDoc(str(path))
        scribus.updateDocument()
        first = ordinal(3, parent[1]) + "."
        following = ordinal(4 if parent == alternate else 3, parent[1]) + "."
        expected = [first, first + ordinal(2, child[1]) + ".",
                    first + ordinal(3 if child == alternate else 2, alternate[1]) + ".",
                    following, following + ordinal(2, child[1]) + "."]
        assert native_markers(frame) == expected, (case, native_markers(frame), expected)
        preflight = scribus.epubReadingOrderPreflight(styles)
        assert preflight["status"] == "ready", (case, preflight)
        assert preflight["listStarts"] == [True, True, child != alternate,
                                             parent != alternate, True, False], (case, preflight)
        validate_export(directory / ("mixed-%d.epub" % case), expected)
        reopened = directory / ("mixed-%d-reopened.sla" % case)
        scribus.saveDocAs(str(reopened))
        scribus.closeDoc()
        assert scribus.openDoc(str(reopened))
        scribus.updateDocument()
        validate_export(directory / ("mixed-%d-reopened.epub" % case), expected)
        proof = os.environ.get("APSCRIBE_EPUB_MIXED_PROOF")
        if proof and case == 27:
            proof = Path(proof)
            assert proof.is_absolute() and not proof.exists()
            proof.write_bytes((directory / ("mixed-%d-reopened.epub" % case)).read_bytes())
        scribus.closeDoc()

    # Unsupported structures remain fail-closed and must create no archive.
    for name, edits in (
        ("orphan", {"Number parent": {"NumerationLevel": "1"}}),
        ("deep", {"Number child": {"NumerationLevel": "2"}}),
        ("unsupported-child", {"Number child": {"NumerationFormat": "1"}}),
        ("custom-prefix", {"Number parent": {"NumerationPrefix": "Chapter "}}),
        ("unsupported-restart", {"Number child": {"NumerationRestart": "2"}}),
        ("custom-suffix", {"Number child": {"NumerationSuffix": ")"}}),
    ):
        altered = ET.parse(source)
        for node in altered.iter("ParagraphStyle"):
            for key, value in edits.get(node.get("Name"), {}).items():
                node.set(key, value)
        path = directory / (name + ".sla")
        altered.write(path, encoding="UTF-8", xml_declaration=True)
        assert scribus.openDoc(str(path))
        result = scribus.epubReadingOrderPreflight(styles)
        if name in ("custom-prefix", "custom-suffix"):
            assert result["status"] == "ready", (name, result)
            destination = directory / (name + ".epub")
            result = scribus.exportEpubTextOnly(str(destination), "urn:apscribe:authored-labels:" + name,
                                               "Authored numbering", "en", styles)
            assert result["status"] == "exported", (name, result)
            with zipfile.ZipFile(destination) as package:
                tree = ET.fromstring(package.read("OEBPS/chapter.xhtml"))
            labels = [node.text or "" for node in tree.iter("{http://www.w3.org/1999/xhtml}bdi")]
            assert any(value.startswith("Chapter ") for value in labels) if name == "custom-prefix" else any(value.endswith(")") for value in labels)
            scribus.closeDoc()
            continue
        assert result["status"] == "unsupported-content", (name, result)
        destination = directory / (name + ".epub")
        result = scribus.exportEpubTextOnly(str(destination), "urn:apscribe:rejected",
                                           "Rejected numbering", "en", styles)
        assert result["status"] != "exported" and not destination.exists(), (name, result)
        scribus.closeDoc()

def deep_export(path, frame, mapped, expected_depths, expected_numbers, authored=False):
    report = (scribus.epubMixedReadingOrderPreflight(mapped, {}, True) if authored
              else scribus.epubReadingOrderPreflight(mapped))
    assert report["status"] == "ready", report
    if not authored:
        assert report["listLevels"] == expected_depths, report
    before = scribus.getAllText(frame)
    result = scribus.exportEpubTextOnly(str(path), "urn:apscribe:deep-lists:" + path.stem,
                                       "Deep and Mixed Lists — " + path.stem, "en", mapped, {}, "", authored)
    assert result["status"] == "exported", result
    with zipfile.ZipFile(path) as archive:
        main = ET.fromstring(archive.read("OEBPS/chapter.xhtml")).find(".//" + namespace + "main")
        depths, markers = [], []

        def visit(node, depth):
            assert depth < 8
            for value, item in enumerate(node, int(node.get("start", "1"))):
                assert item.tag == namespace + "li"
                depths.append(depth)
                if authored:
                    assert node.get("class") == "scribus-authored-list"
                    css = item.get("style", "")
                    distances = {key.strip(): value.strip() for key, value in
                                 (part.split(":", 1) for part in css.split(";") if part.strip())}
                    for key, expected in {"margin-left": 18, "margin-right": 0 if depth else 6,
                                          "margin-top": 3, "margin-bottom": 2}.items():
                        assert distances[key].endswith("pt"), distances
                        assert float(distances[key][:-2]) == expected, distances
                if node.tag == namespace + "ol":
                    marker = item.find(namespace + "span")
                    markers.append(marker.text if depth > 0 else ordinal(value, node.get("type", "1")) + ".")
                    if depth > 0:
                        assert marker.get("aria-hidden") == "true"
                for child in item:
                    if child.tag in (namespace + "ul", namespace + "ol"):
                        visit(child, depth + 1)

        for child in main:
            if child.tag in (namespace + "ul", namespace + "ol"):
                visit(child, 0)
        assert depths == expected_depths, (depths, expected_depths)
        assert markers == expected_numbers, (markers, expected_numbers)
        assert "\x19" not in "".join(main.itertext())
    assert scribus.getAllText(frame) == before
    saved = path.read_bytes()
    assert scribus.exportEpubTextOnly(str(path), "urn:repeat", "Repeated", "en", mapped, {}, "", authored)["status"] == "output-exists"
    assert path.read_bytes() == saved


for case, levels, kinds in (
    ("deep", [0, 1, 2, 3, 4, 5, 6, 7, 7, 4, 1, 2, 0, 1], ["number"] * 14),
    ("mixed", [0, 1, 2, 2, 1, 2, 0, 1, 2, 3, 2, 1, 0],
     ["bullet", "number", "bullet", "number", "number", "bullet", "number",
      "bullet", "number", "number", "bullet", "bullet", "number"]),
):
    with tempfile.TemporaryDirectory(prefix="epub-deep-lists-", dir=output) as generated:
        directory = Path(generated)
        assert scribus.newDocument((595, 842), (20, 20, 20, 20), scribus.PORTRAIT,
                                   1, scribus.UNIT_POINTS, scribus.PAGE_1, 0, 1)
        frame = scribus.createText(40, 40, 400, 700, "Deep mixed list")
        case_lines = ["Item " + str(index) for index in range(len(levels))]
        scribus.setText("\n".join(case_lines), frame)
        mapped = {}
        offset = 0
        names = []
        for index, (line, depth, kind) in enumerate(zip(case_lines, levels, kinds)):
            name = "List " + str(index)
            scribus.createParagraphStyle(name)
            mapped[name] = 0
            names.append(name)
            scribus.selectText(offset, len(line), frame)
            scribus.setParagraphStyle(name, frame)
            offset += len(line) + 1
        scribus.selectText(0, 0, frame)
        source = directory / "source.sla"
        scribus.saveDocAs(str(source))
        scribus.closeDoc()
        tree = ET.parse(source)
        definitions = {node.get("Name"): node for node in tree.iter("ParagraphStyle")}
        formats = [0, 2, 5, 4, 3, 0, 2, 5]  # Decimal, Roman and alphabetic native enums.
        for name, depth, kind in zip(names, levels, kinds):
            attrs = {"Bullet": "1" if kind == "bullet" else "0", "BulletStr": "•",
                     "Numeration": "1" if kind == "number" else "0", "NumerationName": "<local block>",
                     "NumerationFormat": str(formats[depth] if case == "deep" else 0),
                     "NumerationLevel": str(depth), "NumerationStart": "1",
                     "NumerationPrefix": "", "NumerationSuffix": ".", "NumerationRestart": "0"}
            for key, value in attrs.items():
                definitions[name].set(key, value)
        tree.write(source, encoding="UTF-8", xml_declaration=True)
        assert scribus.openDoc(str(source))
        scribus.updateDocument()
        def case_markers():
            scribus.selectText(0, 0, frame)
            text = scribus.getAllText(frame)
            native_paragraphs = text.split("\r")
            assert len(native_paragraphs) == len(kinds)
            offset, result = 0, []
            for paragraph, kind in zip(native_paragraphs, kinds):
                if kind == "number":
                    assert paragraph.startswith("\x19"), paragraph
                    result.append(scribus.getMark(offset, frame)["Text"])
                offset += len(paragraph) + 1  # These fixture lines contain ASCII plus marks only.
            return result

        numbers = case_markers()
        deep_export(directory / (case + ".epub"), frame, mapped, levels, numbers)
        saved = directory / "roundtrip.sla"
        scribus.saveDocAs(str(saved))
        scribus.closeDoc()
        assert scribus.openDoc(str(saved))
        scribus.updateDocument()
        assert case_markers() == numbers
        reopened = directory / (case + "-reopened.epub")
        deep_export(reopened, frame, mapped, levels, numbers)
        proof_dir = os.environ.get("APSCRIBE_EPUB_DEEP_LIST_PROOF_DIR")
        if proof_dir:
            destination = Path(proof_dir) / (case + ".epub")
            assert destination.is_absolute() and destination.parent.is_dir() and not destination.exists()
            destination.write_bytes(reopened.read_bytes())
        scribus.closeDoc()
        authored_tree = ET.parse(saved)
        for node in authored_tree.iter("ParagraphStyle"):
            if node.get("Name") in mapped:
                depth = levels[names.index(node.get("Name"))]
                for key, value in {"LeftMargin": str(18 * (depth + 1)), "RightMargin": "6",
                                   "FirstIndent": "-4", "GapBefore": "3", "GapAfter": "2"}.items():
                    node.set(key, value)
        authored_source = directory / "authored.sla"
        authored_tree.write(authored_source, encoding="UTF-8", xml_declaration=True)
        assert scribus.openDoc(str(authored_source))
        scribus.updateDocument()
        assert scribus.epubReadingOrderPreflight(mapped)["status"] == "unsupported-content"
        authored_epub = directory / (case + "-authored.epub")
        deep_export(authored_epub, frame, mapped, levels, case_markers(), True)
        if proof_dir:
            destination = Path(proof_dir) / authored_epub.name
            assert not destination.exists()
            destination.write_bytes(authored_epub.read_bytes())
        scribus.closeDoc()

print("EPUB_NESTED_NUMBERING_PASSED", flush=True)
