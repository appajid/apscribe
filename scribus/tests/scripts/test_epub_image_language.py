#!/usr/bin/env python3
"""Image-local alt language in an English EPUB through the real Scripter API.

For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program.
"""
import json
import os
from pathlib import Path
import tempfile
import uuid
import xml.etree.ElementTree as ET
import zipfile

import scribus

X = "{http://www.w3.org/1999/xhtml}"
LANG = "{http://www.w3.org/XML/1998/namespace}lang"
output = Path(os.environ["SCRIBUS_TEST_OUTPUT_DIR"])
output.mkdir(parents=True, exist_ok=True)
source_image = Path(__file__).resolve().parents[3] / "resources/templates/textbased/an_image.jpg"
assert source_image.is_file()
run = str(uuid.uuid4())
publication = ("urn:uuid:" + run, "Apscribe Alt Language QA " + run[:8], "en")


def u16(text):
    return len(text.encode("utf-16-le")) // 2


def check(path, explicit):
    text = scribus.getAllText(story)
    anchors = [scribus.getAnchoredObjectOptions(n) for n in (inline, above, decoration)]
    report = scribus.epubMixedReadingOrderPreflight()
    assert report["status"] == "ready", report
    result = scribus.exportEpubTextAndImages(str(path), *publication)
    assert result["status"] == "exported", result
    with zipfile.ZipFile(path) as archive:
        root = ET.fromstring(archive.read("OEBPS/chapter.xhtml"))
        assert root.get("lang") == root.get(LANG) == "en"
        images = root.findall(".//" + X + "img")
        assert len(images) == 4
        for image in images:
            if image.get("role") == "presentation":
                assert image.get("alt") == ""
                assert image.get("lang") is None and image.get(LANG) is None
            else:
                assert image.get("alt") == "తెలుగు చిత్రం"
                assert image.get("lang") == ("te" if explicit else None)
                assert image.get(LANG) == ("te" if explicit else None)
        for node in root.iter():
            if node is not root and node.tag != X + "img":
                assert node.get("lang") is None and node.get(LANG) is None
        assert "English before" in "".join(root.itertext())
        assert "English caption" in "".join(root.itertext())
    assert scribus.getAllText(story) == text
    assert [scribus.getAnchoredObjectOptions(n) for n in (inline, above, decoration)] == anchors


with tempfile.TemporaryDirectory(prefix="epub-alt-language-", dir=output) as folder:
    directory = Path(folder)
    assert scribus.newDocument(scribus.PAPER_A4, (30, 30, 30, 30), scribus.PORTRAIT,
                               1, scribus.UNIT_POINTS, scribus.PAGE_1, 0, 1)
    story = scribus.createText(40, 40, 320, 650, "English story")
    scribus.setText("English before  English after\n\nEnglish tail", story)
    frames = []
    for index, name in enumerate(("Inline Telugu image", "Above-line Telugu image", "Ordinary Telugu image", "Decorative image")):
        frame = scribus.createImage(400, 40 + index * 80, 80, 60, name)
        scribus.loadImage(str(source_image), frame)
        scribus.setScaleImageToFrame(True, True, frame)
        frames.append(frame)
    inline, above, ordinary, decoration = frames
    for frame in (inline, above, ordinary):
        scribus.setEpubImageAltText(frame, "తెలుగు చిత్రం")
        scribus.setEpubImageCaption(frame, "English caption")
        scribus.setEpubImageWidthPercent(frame, 30)
    scribus.insertAnchoredObject(inline, story, u16("English before "))
    text = scribus.getAllText(story)
    scribus.insertAnchoredObject(above, story, u16(text[:text.index("\r") + 1]))
    scribus.setAnchoredObjectOptions(above, {"mode": 1})
    scribus.setEpubImageDecorative(decoration, True)
    scribus.insertAnchoredObject(decoration, story, u16(scribus.getAllText(story)))
    check(directory / "inherit.epub", False)
    for frame in (inline, above, ordinary):
        scribus.setEpubImageAltLanguage(frame, "te")
        for invalid in ("te_IN", " te", "te\n", "te-", "en-a", "te<script>"):
            try:
                scribus.setEpubImageAltLanguage(frame, invalid)
            except ValueError:
                pass
            else:
                raise AssertionError("Invalid language accepted: " + invalid)
    try:
        scribus.setEpubImageAltLanguage(ordinary, 42)
    except TypeError:
        pass
    else:
        raise AssertionError("Non-string language accepted")
    check(directory / "explicit.epub", True)
    source = directory / "source.sla"
    scribus.saveDocAs(str(source))
    scribus.closeDoc()
    assert scribus.openDoc(str(source))
    check(directory / "reopened.epub", True)
    proof = os.environ.get("APSCRIBE_EPUB_ALT_LANGUAGE_PROOF")
    if proof:
        proof = Path(proof)
        assert proof.is_absolute() and not proof.exists()
        proof.write_bytes((directory / "reopened.epub").read_bytes())
        proof.with_suffix(".json").write_text(json.dumps({"title": publication[1], "identifier": publication[0],
            "language": "en", "imageDescriptionLanguage": "te", "description": "తెలుగు చిత్రం"}, ensure_ascii=False), encoding="utf-8")
    for frame in (inline, above, ordinary):
        scribus.setEpubImageAltLanguage(frame, "")
    check(directory / "cleared.epub", False)
    scribus.setObjectAttributes([{"Name":"scribus:epub-image-alt-language", "Type":"String", "Value":"te_IN",
        "Parameter":"", "Relationship":"", "RelationshipTo":"", "AutoAddTo":""}], ordinary)
    invalid = directory / "invalid.epub"
    assert scribus.exportEpubTextAndImages(str(invalid), *publication)["status"] != "exported"
    assert not invalid.exists()
    scribus.closeDoc()

print("EPUB_IMAGE_LANGUAGE_PASSED", flush=True)
