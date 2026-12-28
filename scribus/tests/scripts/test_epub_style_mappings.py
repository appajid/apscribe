#!/usr/bin/env python3
"""Persist style semantics and export through both public EPUB entry points.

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
output = Path(os.environ["SCRIBUS_TEST_OUTPUT_DIR"])
assert scribus.openDoc(os.environ["APSCRIBE_EPUB_STYLE_SOURCE"])
paragraph = "EPUB Inherited Chapter"
character = "EPUB Inherited Strong"
frame = "Mapped story"
original_text = scribus.getAllText(frame)
original = scribus.getEpubStyleMappings()
assert original["paragraphStyles"][paragraph] == 1, original
assert original["characterStyles"][character] == "strong", original
assert "EPUB Base Chapter" not in original["paragraphStyles"], original
assert original["paragraphStyles"]["EPUB Renamed Chapter"] == 1, original
assert "EPUB Base Strong" not in original["characterStyles"], original
assert original["characterStyles"]["EPUB Renamed Strong"] == "strong", original


def ready():
    report = scribus.epubReadingOrderPreflight()
    assert report["status"] == "ready", report
    assert report["headingLevels"] == [1, 0], report
    assert report["inlineRuns"][0][0] == ("strong", "Chapter"), report
    mixed = scribus.epubMixedReadingOrderPreflight()
    assert mixed["status"] == "ready", mixed
    assert mixed["texts"] == ["Chapter తెలుగు", "Body sample"], mixed


ready()
# Explicit per-call values override saved defaults without altering them.
report = scribus.epubReadingOrderPreflight({paragraph: 3}, {character: "emphasis"})
assert report["status"] == "ready" and report["headingLevels"] == [3, 0], report
assert report["inlineRuns"][0][0] == ("emphasis", "Chapter"), report
assert scribus.getEpubStyleMappings() == original
assert scribus.epubReadingOrderPreflight({}, {})["headingLevels"] == [1, 0]
neutral = scribus.epubReadingOrderPreflight({}, {character: "plain"})
assert neutral["status"] == "ready" and neutral["headingLevels"] == [1, 0], neutral
assert all(kind == "plain" for kind, text in neutral["inlineRuns"][0]), neutral
assert scribus.getEpubStyleMappings() == original

# Every invalid request is atomic across the paragraph and character maps.
for paragraphs, characters, error in (
    ({paragraph: 4}, {"missing": "strong"}, ValueError),
    ({"missing": 1}, {character: "emphasis"}, ValueError),
    ({paragraph: 7}, {}, ValueError),
    ({paragraph: -1}, {}, ValueError),
    ({paragraph: True}, {}, TypeError),
    ({paragraph: "1"}, {}, TypeError),
    ({paragraph: 1}, {character: "unknown"}, ValueError),
    ({paragraph: 1}, {character: 0}, TypeError),
    ({paragraph: 1}, {character: False}, TypeError),
    ({"": 1}, {}, ValueError),
    ({"bad\0name": 1}, {}, ValueError),
    (None, {}, TypeError),
    ({}, [], TypeError),
):
    try:
        scribus.setEpubStyleMappings(paragraphs, characters)
    except error:
        pass
    else:
        raise AssertionError((paragraphs, characters, "was accepted"))
    assert scribus.getEpubStyleMappings() == original

scribus.setEpubStyleMappings({}, {})  # No-op, not clear-all.
assert scribus.getEpubStyleMappings() == original

with tempfile.TemporaryDirectory(prefix="epub-style-mappings-", dir=output) as generated:
    directory = Path(generated)
    for name, exporter in (("text", scribus.exportEpubTextOnly), ("mixed", scribus.exportEpubTextAndImages)):
        path = output / (name + "-" + directory.name + ".epub")
        result = exporter(str(path), "urn:apscribe:" + path.stem, path.stem, "te")
        assert result["status"] == "exported", result
        with zipfile.ZipFile(path) as archive:
            chapter = ET.fromstring(archive.read("OEBPS/chapter.xhtml"))
            main = chapter.find(X + "body/" + X + "main")
            heading = main.find(X + "h1")
            assert heading is not None and "".join(heading.itertext()) == "Chapter తెలుగు"
            assert heading.find(X + "strong").text == "Chapter"
            assert main.find(X + "p").text == "Body sample"
        assert scribus.getEpubStyleMappings() == original
        assert scribus.getAllText(frame) == original_text
        saved = path.read_bytes()
        assert exporter(str(path), "urn:apscribe:" + path.stem, path.stem, "te")["status"] == "output-exists"
        assert path.read_bytes() == saved

    # Neutral is a saved semantic value, not None/unmapped. It may retain CSS
    # without inventing emphasis; both public writers must make that distinction.
    scribus.setEpubStyleMappings({}, {character: "plain"})
    plain_saved = scribus.getEpubStyleMappings()
    assert plain_saved["characterStyles"][character] == "plain", plain_saved
    assert plain_saved["characterStyles"]["EPUB Renamed Strong"] == "strong", plain_saved
    neutral_sla = directory / "neutral.sla"
    assert scribus.saveDocAs(str(neutral_sla))
    assert any(node.get("Name") == character and node.get("EpubSemantic") == "0"
               for node in ET.parse(neutral_sla).iter("CharacterStyle"))
    scribus.closeDoc()
    assert scribus.openDoc(str(neutral_sla))
    assert scribus.getEpubStyleMappings() == plain_saved
    for css in (False, True):
        for name, exporter in (("text", scribus.exportEpubTextOnly), ("mixed", scribus.exportEpubTextAndImages)):
            path = output / ("neutral-" + name + "-" + str(css) + "-" + directory.name + ".epub")
            result = exporter(str(path), "urn:apscribe:" + path.stem, path.stem, "te", {}, {}, "", css)
            assert result["status"] == "exported", result
            with zipfile.ZipFile(path) as archive:
                chapter = ET.fromstring(archive.read("OEBPS/chapter.xhtml"))
                heading = chapter.find(X + "body/" + X + "main/" + X + "h1")
                assert heading is not None and "".join(heading.itertext()) == "Chapter తెలుగు"
                assert not heading.findall(".//" + X + "em")
                assert not heading.findall(".//" + X + "strong")
                spans = heading.findall(".//" + X + "span")
                assert bool(spans) == css, ET.tostring(heading)
                if css:
                    assert any("font-family:" in span.get("style", "") for span in spans)
                assert not any(name.lower().endswith((".otf", ".ttf", ".woff", ".woff2")) for name in archive.namelist())
            assert scribus.getEpubStyleMappings() == plain_saved
            assert scribus.getAllText(frame) == original_text
            saved = path.read_bytes()
            assert exporter(str(path), "urn:apscribe:" + path.stem, path.stem, "te", {}, {}, "", css)["status"] == "output-exists"
            assert path.read_bytes() == saved
    scribus.setEpubStyleMappings({}, {character: "strong"})
    assert scribus.getEpubStyleMappings() == original
    ready()

    # None explicitly masks inherited metadata; clearing one namespace cannot
    # modify the other. Save/reopen must preserve that explicit mask.
    scribus.setEpubStyleMappings({paragraph: None}, {})
    cleared = scribus.getEpubStyleMappings()
    assert paragraph not in cleared["paragraphStyles"]
    assert cleared["paragraphStyles"]["EPUB Renamed Chapter"] == 1
    assert cleared["characterStyles"] == original["characterStyles"]
    assert scribus.epubReadingOrderPreflight()["status"] == "unsupported-content"
    sla = directory / "cleared.sla"
    assert scribus.saveDocAs(str(sla))
    assert any(node.get("Name") == paragraph and node.get("EpubHeadingLevel") == "-1"
               for node in ET.parse(sla).iter("ParagraphStyle"))
    scribus.closeDoc()
    assert scribus.openDoc(str(sla))
    assert scribus.getEpubStyleMappings() == cleared
    assert scribus.epubMixedReadingOrderPreflight()["status"] == "unsupported-content"
    scribus.setEpubStyleMappings({paragraph: 1}, {character: None})
    assert character not in scribus.getEpubStyleMappings()["characterStyles"]
    assert scribus.epubReadingOrderPreflight()["status"] == "unsupported-content"
    scribus.setEpubStyleMappings({}, {character: "strong"})
    ready()
    assert scribus.saveDocAs(str(directory / "restored.sla"))
    scribus.closeDoc()
    assert scribus.openDoc(str(directory / "restored.sla"))
    ready()
    assert scribus.getAllText(frame) == original_text
scribus.closeDoc()
try:
    scribus.getEpubStyleMappings()
except scribus.NoDocOpenError:
    pass
else:
    raise AssertionError("getEpubStyleMappings accepted no document")
print("EPUB_STYLE_MAPPINGS_PASSED", flush=True)
