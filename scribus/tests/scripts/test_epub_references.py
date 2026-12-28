#!/usr/bin/env python3
"""Native paragraph references, chapter targets and read-only EPUB extraction.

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
publication = ("urn:apscribe:epub-internal-20261027", "Internal Paragraph References", "en")
styles = {"Reference Chapter": 1}
characters = {"Reference Strong": "strong"}
target_name = "తెలుగు / target <&> #1"
alias_name = "Second alias"
output = Path(os.environ["SCRIBUS_TEST_OUTPUT_DIR"])
output.mkdir(parents=True, exist_ok=True)


def rank(name, value):
    scribus.setObjectAttributes([{"Name": "scribus:epub-reading-order", "Type": "Integer",
        "Value": str(value), "Parameter": "", "Relationship": "", "RelationshipTo": "", "AutoAddTo": ""}], name)


def snapshot():
    return (scribus.getAllText(source), scribus.getAllText(target),
            scribus.getMark(0, source), scribus.getMark(0, target),
            scribus.listCrossReferenceTargets())


def inspect(path):
    with zipfile.ZipFile(path) as archive:
        chapters = {name.removeprefix("OEBPS/"): ET.fromstring(archive.read(name))
                    for name in archive.namelist() if name.startswith("OEBPS/chapter") and name.endswith(".xhtml")}
        assert len(chapters) == 2, chapters
        opf = ET.fromstring(archive.read("OEBPS/content.opf"))
        ns = "{http://www.idpf.org/2007/opf}"
        manifest = {item.get("id"): item.get("href") for item in opf.findall(ns + "manifest/" + ns + "item")}
        spine = [manifest[item.get("idref")] for item in opf.findall(ns + "spine/" + ns + "itemref")]
        assert spine == ["chapter.xhtml", "chapter-2.xhtml"], spine
        links = [(name, a) for name in spine for a in chapters[name].findall(".//" + X + "main//" + X + "a")]
        assert len(links) == 3, [(name, ET.tostring(a)) for name, a in links]
        assert ["".join(a.itertext()) for _, a in links] == [
            "<see & Chapter Two తెలుగు>", "Alias: Chapter Two తెలుగు", "Chapter One"], links
        for source_name, link in links:
            destination, anchor_id = link.get("href").split("#")
            assert destination in chapters
            assert source_name != destination, "Expected forward and backward chapter links"
            matches = [node for node in chapters[destination].iter() if node.get("id") == anchor_id]
            assert len(matches) == 1, "Link destination is missing or duplicated"
        first = chapters["chapter.xhtml"]
        assert first.find(".//" + X + "a/" + X + "strong") is not None, "Reference character semantics disappeared"
        for chapter in chapters.values():
            ids = [node.get("id") for node in chapter.iter() if node.get("id")]
            assert len(ids) == len(set(ids))
            assert "\ufffc" not in "".join(chapter.itertext())
        nav = ET.fromstring(archive.read("OEBPS/nav.xhtml"))
        assert ["".join(a.itertext()) for a in nav.iter(X + "a")] == ["Chapter One", "Chapter Two తెలుగు"]


def export_check(directory, label):
    before = snapshot()
    report = scribus.epubMixedReadingOrderPreflight(styles, characters)
    assert report["status"] == "ready", report
    assert any(issue["code"] == "internal-reference" for issue in report["issues"]), report
    for index, mode in enumerate((scribus.exportEpubTextOnly, scribus.exportEpubTextAndImages)):
        path = directory / (label + str(index) + ".epub")
        result = mode(str(path), *publication, styles, characters, "", index == 1)
        assert result["status"] == "exported", result
        inspect(path)
        saved = path.read_bytes()
        assert mode(str(path), *publication, styles, characters)["status"] == "output-exists"
        assert saved == path.read_bytes()
    assert before == snapshot(), "Export changed native text, marks or target data"


def blocked(directory, name, fragment):
    before = snapshot()
    report = scribus.epubMixedReadingOrderPreflight(styles, characters)
    assert report["status"] == "unsupported-content", report
    assert any(fragment in issue["detail"] for issue in report["issues"] if issue["severity"] == "error"), report
    path = directory / (name + ".epub")
    assert scribus.exportEpubTextAndImages(str(path), *publication, styles, characters)["status"] == "unsupported-content"
    assert not path.exists()
    assert before == snapshot()


with tempfile.TemporaryDirectory(prefix="epub-references-", dir=output) as generated:
    directory = Path(generated)
    assert scribus.newDocument((595, 842), (20, 20, 20, 20), scribus.PORTRAIT,
                               1, scribus.UNIT_POINTS, scribus.PAGE_1, 0, 1)
    source = scribus.createText(40, 40, 350, 300, "Reference source")
    target = scribus.createText(40, 400, 350, 300, "Reference target")
    scribus.setText("Chapter One\nSee 😀 ", source)
    scribus.setText("Chapter Two తెలుగు\nBack ", target)
    scribus.createParagraphStyle("Reference Chapter")
    scribus.createCharStyle("Reference Strong")
    for name in (source, target):
        scribus.selectText(0, 1, name)
        scribus.setParagraphStyle("Reference Chapter", name)
        scribus.selectText(0, 0, name)
    rank(source, 1)
    rank(target, 2)
    scribus.createCrossReferenceTarget("start", source, 0)
    scribus.createCrossReferenceTarget(target_name, target, 0)
    scribus.createCrossReferenceTarget(alias_name, target, 1)
    position = len(scribus.getAllText(source).encode("utf-16-le")) // 2
    scribus.insertCrossReference(target_name, source, -1, "Forward", "paragraph", "<see & ", ">")
    scribus.selectText(position, 1, source)
    scribus.setCharacterStyle("Reference Strong", source)
    scribus.selectText(0, 0, source)
    scribus.insertText(" and ", -1, source)
    scribus.insertCrossReference(alias_name, source, -1, "Alias reference", "paragraph", "Alias: ", "")
    scribus.insertCrossReference("start", target, -1, "Back", "paragraph")
    scribus.createCrossReferenceTarget("unused end", source, -1)
    export_check(directory, "original")
    continuation = scribus.createText(410, 40, 120, 200, "Reference continuation")
    scribus.linkTextFrames(source, continuation)
    export_check(directory, "chained")
    source_path = directory / "references.sla"
    scribus.saveDocAs(str(source_path))
    scribus.closeDoc()
    assert scribus.openDoc(str(source_path))
    export_check(directory, "reopened")
    proof = output / ("internal-references-" + directory.name + ".epub")
    assert scribus.exportEpubTextAndImages(str(proof), *publication, styles, characters)["status"] == "exported"
    inspect(proof)
    # Changing the target paragraph must not reuse the mark's cached display text.
    scribus.insertText("Revised ", 2, target)  # After both invisible target marks.
    revised = directory / "revised.epub"
    before = snapshot()
    assert scribus.exportEpubTextAndImages(str(revised), *publication, styles, characters)["status"] == "exported"
    with zipfile.ZipFile(revised) as archive:
        main = ET.fromstring(archive.read("OEBPS/chapter.xhtml"))
        assert "<see & Revised Chapter Two తెలుగు>" in ["".join(a.itertext()) for a in main.iter(X + "a")]
    assert before == snapshot()
    scribus.closeDoc()
    assert scribus.openDoc(str(source_path))
    scribus.insertCrossReference(target_name, source, -1, "Print page", "page")
    blocked(directory, "page", "Print-page-number")
    scribus.closeDoc()
    assert scribus.openDoc(str(source_path))
    scribus.deleteCrossReferenceTarget(target_name)
    blocked(directory, "missing", "exactly one named anchor")
    scribus.closeDoc()
    assert scribus.openDoc(str(source_path))
    # Self-recursive display dependencies are blocked instead of trusting cached text.
    scribus.insertCrossReference(target_name, target, 2, "Recursive", "paragraph")
    blocked(directory, "recursive", "other references")
    scribus.closeDoc()
    # A target at a list item's start must not hide its generated marker, and
    # a same-chapter reference must resolve too (not only cross-chapter links).
    assert scribus.newDocument((595, 842), (20, 20, 20, 20), scribus.PORTRAIT,
                               1, scribus.UNIT_POINTS, scribus.PAGE_1, 0, 1)
    bullet = scribus.createText(40, 40, 350, 500, "Bullet target")
    scribus.setText("First bullet\nSee ", bullet)
    scribus.createParagraphStyle("Reference Bullet", bullet="•")
    scribus.selectText(0, 1, bullet)
    scribus.setParagraphStyle("Reference Bullet", bullet)
    scribus.selectText(0, 0, bullet)
    scribus.createCrossReferenceTarget("bullet", bullet, 0)
    scribus.insertCrossReference("bullet", bullet, -1, "Local bullet", "paragraph")
    mapped = {"Reference Bullet": 0}
    report = scribus.epubMixedReadingOrderPreflight(mapped)
    assert report["status"] == "ready", report
    path = directory / "list-target.epub"
    assert scribus.exportEpubTextOnly(str(path), *publication, mapped)["status"] == "exported"
    with zipfile.ZipFile(path) as archive:
        main = ET.fromstring(archive.read("OEBPS/chapter.xhtml")).find(".//" + X + "main")
        assert main.find(X + "ul/" + X + "li/" + X + "span") is not None
        links = list(main.iter(X + "a"))
        assert len(links) == 1 and links[0].get("href").startswith("chapter.xhtml#")
        assert "".join(links[0].itertext()) == scribus.getCrossReferenceText("bullet")
    scribus.closeDoc()
print("EPUB_REFERENCES_PASSED", flush=True)
