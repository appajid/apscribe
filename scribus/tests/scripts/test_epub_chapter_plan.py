#!/usr/bin/env python3
"""Compare configured EPUB section plans with actual packages and navigation.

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
O = "{http://www.idpf.org/2007/opf}"
output = Path(os.environ["SCRIBUS_TEST_OUTPUT_DIR"])
assert scribus.newDocument(scribus.PAPER_A4, (36, 36, 36, 36), scribus.PORTRAIT,
                          1, scribus.UNIT_POINTS, scribus.PAGE_1, 0, 1)
lines = ["Intro", "Part One తెలుగు & <>", "Chapter One", "Section A", "Chapter Two", "Part Two"]
levels = [0, 1, 2, 3, 2, 1]
frame = scribus.createText(40, 40, 350, 600, "Chapter planning story")
scribus.setText("\n".join(lines), frame)
offsets = []
offset = 0
for text in lines:
    offsets.append(offset)
    offset += len(text.encode("utf-16-le")) // 2 + 1
for level in (1, 2, 3):
    scribus.createParagraphStyle("Chapter Plan " + str(level))
for index, level in enumerate(levels):
    if level:
        scribus.selectText(offsets[index], 1, frame)
        scribus.setParagraphStyle("Chapter Plan " + str(level), frame)
scribus.selectText(0, 0, frame)
scribus.setEpubStyleMappings({"Chapter Plan " + str(level): level for level in (1, 2, 3)}, {})
original_text = scribus.getAllText(frame)
original_maps = scribus.getEpubStyleMappings()


def plans(depth):
    text = scribus.epubReadingOrderPreflight({}, {}, depth)
    mixed = scribus.epubMixedReadingOrderPreflight({}, {}, False, {}, depth)
    assert text["status"] == mixed["status"] == "ready", (text, mixed)
    assert text["chapterSplitLevel"] == mixed["chapterSplitLevel"] == depth
    assert text["chapters"] == mixed["chapters"], (text, mixed)
    starts = [0]
    seen = False
    for index, level in enumerate(levels):
        if depth and 0 < level <= depth:
            if seen:
                starts.append(index)
            seen = True
    expected = []
    for index, start in enumerate(starts):
        end = starts[index + 1] if index + 1 < len(starts) else len(lines)
        title = next(lines[pos] for pos in range(start, end) if levels[pos])
        expected.append({"fileName": "chapter.xhtml" if index == 0 else "chapter-" + str(index + 1) + ".xhtml",
                         "title": title, "firstBlock": start, "blockCount": end - start})
    assert mixed["chapters"] == expected, mixed
    assert scribus.getAllText(frame) == original_text
    assert scribus.getEpubStyleMappings() == original_maps
    return expected


def inspect(path, plan):
    with zipfile.ZipFile(path) as archive:
        opf = ET.fromstring(archive.read("OEBPS/content.opf"))
        manifest = {node.get("id"): node.get("href") for node in opf.findall(O + "manifest/" + O + "item")}
        spine = [manifest[node.get("idref")] for node in opf.findall(O + "spine/" + O + "itemref")]
        assert spine == [part["fileName"] for part in plan], spine
        files = {part["fileName"]: ET.fromstring(archive.read("OEBPS/" + part["fileName"])) for part in plan}
        assert set(files) == {name[6:] for name in archive.namelist()
                              if name.startswith("OEBPS/chapter") and name.endswith(".xhtml")}
        for part in plan:
            root = files[part["fileName"]]
            assert root.find(X + "head/" + X + "title").text == part["title"]
            ids = {node.get("id") for node in root.iter() if node.get("id")}
            for index, level in enumerate(levels):
                if level:
                    assert ("h" + str(index + 1) in ids) == (part["firstBlock"] <= index < part["firstBlock"] + part["blockCount"])
        text = "".join("".join(root.find(X + "body/" + X + "main").itertext()) for root in files.values())
        assert all(text.count(line) == 1 for line in lines), text
        nav = ET.fromstring(archive.read("OEBPS/nav.xhtml"))
        for link in nav.iter(X + "a"):
            filename, fragment = link.get("href").split("#")
            assert filename in files
            assert any(node.get("id") == fragment for node in files[filename].iter())


with tempfile.TemporaryDirectory(prefix="epub-chapter-plan-", dir=output) as generated:
    directory = Path(generated)
    for depth in range(7):
        plan = plans(depth)
        for label, exporter in (("text", scribus.exportEpubTextOnly), ("mixed", scribus.exportEpubTextAndImages)):
            filename = label + "-depth-" + str(depth) + "-" + directory.name + ".epub"
            path = (output if depth in (0, 3) else directory) / filename
            publication = ("urn:apscribe:" + path.stem, "Chapter Plan " + path.stem, "te")
            args = (str(path), *publication, {}, {}, "", False, {}, depth)
            result = exporter(*args)
            assert result["status"] == "exported", result
            inspect(path, plan)
            saved = path.read_bytes()
            assert exporter(*args)["status"] == "output-exists"
            assert path.read_bytes() == saved
            assert scribus.getAllText(frame) == original_text
            assert scribus.getEpubStyleMappings() == original_maps
    for index, value in enumerate((-1, 7, True, False, 1.0, "2", None, 10 ** 100)):
        for probe in (lambda: scribus.epubReadingOrderPreflight({}, {}, value),
                      lambda: scribus.epubMixedReadingOrderPreflight({}, {}, False, {}, value)):
            try:
                probe()
            except (ValueError, TypeError, OverflowError):
                pass
            else:
                raise AssertionError((value, "invalid split accepted by preflight"))
        for label, exporter in (("text", scribus.exportEpubTextOnly), ("mixed", scribus.exportEpubTextAndImages)):
            path = directory / ("bad-" + str(index) + label + ".epub")
            try:
                exporter(str(path), "urn:apscribe:bad-split", "Bad", "en", {}, {}, "", False, {}, value)
            except (ValueError, TypeError, OverflowError):
                pass
            else:
                raise AssertionError((value, "invalid split accepted by export"))
            assert not path.exists()
    # A successful split plan must never mask unsupported/unmapped content.
    scribus.createParagraphStyle("Unmapped Chapter Plan")
    scribus.selectText(offsets[3], 1, frame)
    scribus.setParagraphStyle("Unmapped Chapter Plan", frame)
    report = scribus.epubMixedReadingOrderPreflight({}, {}, False, {}, 3)
    assert report["status"] == "unsupported-content" and report["chapters"] == [], report
    scribus.setParagraphStyle("Chapter Plan 3", frame)
    scribus.selectText(0, 0, frame)
    sla = directory / "chapter-plan.sla"
    assert scribus.saveDocAs(str(sla))
    scribus.closeDoc()
    assert scribus.openDoc(str(sla))
    assert scribus.epubReadingOrderPreflight()["chapterSplitLevel"] == 1
    assert len(scribus.epubReadingOrderPreflight()["chapters"]) == 2
    assert scribus.getAllText(frame) == original_text
    assert scribus.getEpubStyleMappings() == original_maps
scribus.closeDoc()
print("EPUB_CHAPTER_PLAN_PASSED", flush=True)
