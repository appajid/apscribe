#!/usr/bin/env python3
"""Export real, persisted custom story bullets through both public EPUB APIs.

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
assert scribus.openDoc(os.environ["APSCRIBE_EPUB_BULLET_SOURCE"])
frame = "Unicode bullet story"
lines = ["Square parent", "Diamond child తెలుగు", "Standard sibling", "RTL star مرحبا", "After bullets"]
symbols = ["▪", "🔹", "", "*", ""]


def snapshot():
    text = scribus.getAllText(frame)
    marks = [(position, scribus.getMark(position, frame))
             for position in range(len(text.encode("utf-16-le")) // 2)
             if scribus.getMark(position, frame) is not None]
    return text, marks


def verify(path, mode, appearance=False):
    before = snapshot()
    report = scribus.epubReadingOrderPreflight()
    assert report["status"] == "ready", report
    assert report["paragraphs"] == lines, report
    assert report["bulletSymbols"] == symbols, report
    assert report["listLevels"] == [0, 1, 0, 0, 0], report
    mixed = scribus.epubMixedReadingOrderPreflight({}, {}, appearance)
    assert mixed["status"] == "ready", mixed
    assert sum(issue["code"] == "bullet-symbol" for issue in mixed["issues"]) == 3, mixed
    # Every retained proof gets a distinct identity/title, avoiding reader cache
    # ambiguity between the two APIs and repeated integration runs.
    publication = ("urn:apscribe:story-bullets:" + path.stem, "Story Bullets — " + path.stem, "en")
    result = mode(str(path), *publication, {}, {}, "", appearance)
    assert result["status"] == "exported", result
    with zipfile.ZipFile(path) as archive:
        chapter = ET.fromstring(archive.read("OEBPS/chapter.xhtml"))
        main = chapter.find(X + "body/" + X + "main")
        outer = main.find(X + "ul")
        assert outer is not None and outer.get("role") == "list"
        parent, standard, star = outer.findall(X + "li")
        nested = parent.find(X + "ul")
        assert nested is not None and nested.get("role") == "list"
        child = nested.find(X + "li")
        for item, symbol in ((parent, "▪"), (child, "🔹"), (star, "*")):
            marker = item.find(X + "bdi")
            assert marker is not None and marker.text == symbol and marker.get("dir") == "ltr"
            assert "scribus-custom-bullet" in item.get("class", "").split()
            assert item.find(X + "a/" + X + "bdi") is None
        assert parent.find(X + "span") is not None  # Named anchor preceding the native bullet survived.
        assert standard.find(X + "bdi") is None and "scribus-custom-bullet" not in standard.get("class", "")
        assert star.get("dir") == "rtl" and "scribus-align-left" in star.get("class", "")
        assert "".join(main.findall(X + "p")[-1].itertext()) == "After bullets"
        content = "".join(chapter.itertext())
        assert all(line in content for line in lines)
        assert "\x19" not in content and "\ufffc" not in content
        assert "li.scribus-custom-bullet { list-style-type: none; }" in archive.read("OEBPS/styles.css").decode()
    assert snapshot() == before, "EPUB export altered native text/markers"
    saved = path.read_bytes()
    assert mode(str(path), *publication)["status"] == "output-exists"
    assert path.read_bytes() == saved


with tempfile.TemporaryDirectory(prefix="epub-story-bullets-", dir=output) as generated:
    directory = Path(generated)
    for name, mode in (("text", scribus.exportEpubTextOnly), ("mixed", scribus.exportEpubTextAndImages)):
        verify(output / (name + "-" + directory.name + ".epub"), mode)
    verify(directory / "appearance.epub", scribus.exportEpubTextAndImages, True)
    path = directory / "roundtrip.sla"
    scribus.saveDocAs(str(path))
    scribus.closeDoc()
    assert scribus.openDoc(str(path))
    verify(directory / "reopened.epub", scribus.exportEpubTextOnly)
scribus.closeDoc()
print("EPUB_BULLETS_PASSED", flush=True)
