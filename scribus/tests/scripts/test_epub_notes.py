#!/usr/bin/env python3
"""Exercise both public EPUB export APIs on actual native footnotes/endnotes.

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
E = "{http://www.idpf.org/2007/ops}"
O = "{http://www.idpf.org/2007/opf}"
publication = ("urn:apscribe:epub-notes-20261027", "Footnotes and Endnotes", "en")
foot_uri = "https://example.com/notes?a=1&b=2#source"
end_uri = "mailto:editor@example.com"
output = Path(os.environ["SCRIBUS_TEST_OUTPUT_DIR"])
assert scribus.openDoc(os.environ["APSCRIBE_EPUB_NOTE_SOURCE"])


def snapshot():
    return [(item[0], scribus.getAllText(item[0])) for item in scribus.getPageItems() if item[1] in (4, 17)]


def inspect(path):
    with zipfile.ZipFile(path) as archive:
        pages = {name.removeprefix("OEBPS/"): ET.fromstring(archive.read(name))
                 for name in archive.namelist() if name.startswith("OEBPS/") and name.endswith(".xhtml")}
        assert "notes.xhtml" in pages
        calls = [(name, a) for name, page in pages.items() for a in page.iter(X + "a") if a.get("role") == "doc-noteref"]
        backlinks = [(name, a) for name, page in pages.items() for a in page.iter(X + "a") if a.get("role") == "doc-backlink"]
        assert len(calls) == len(backlinks) == 3, (calls, backlinks)
        assert ["".join(a.itertext()) for _, a in calls] == ["(3)", "[7]", "(4)"]
        for name, call in calls:
            assert call.get(E + "type") == "noteref"
            destination, anchor = call.get("href").split("#")
            targets = [node for node in pages[destination].iter() if node.get("id") == anchor]
            assert len(targets) == 1
            back = targets[0].find(".//" + X + "a[@role='doc-backlink']")
            assert back is not None and back.get("href") == name + "#" + call.get("id")
        foot = pages["chapter.xhtml"].find(".//" + X + "aside[@role='doc-footnote']")
        end = pages["notes.xhtml"].find(".//" + X + "section[@role='doc-endnotes']")
        assert foot is not None and end is not None
        foot_group = pages["chapter.xhtml"].find(".//" + X + "section[@" + E + "type='footnotes']")
        assert foot_group is not None and "hidden" in foot_group.find(X + "h2").attrib
        assert "Live footnote 😀" in "".join(foot.itertext())
        footnotes = pages["chapter.xhtml"].findall(".//" + X + "aside[@role='doc-footnote']")
        assert len(footnotes) == 2
        assert "Another footnote body" not in "".join(footnotes[0].itertext())
        assert "Another footnote body" in "".join(footnotes[1].itertext())
        assert "Live endnote తెలుగు" in "".join(end.itertext())
        assert end.find(X + "ol/" + X + "li") is not None

        # Frame-wide native URI annotations link body text, not labels or returns.
        for body, uri in ((footnotes[0], foot_uri), (footnotes[1], foot_uri), (end.find(X + "ol/" + X + "li"), end_uri)):
            for paragraph in body.iter(X + "p"):
                if paragraph.find(X + "a[@role='doc-backlink']") is not None:
                    continue
                links = paragraph.findall(X + "a")
                assert len(links) == 1 and links[0].get("href") == uri, ET.tostring(paragraph)
                assert links[0].find(".//" + X + "bdi") is None
                assert links[0].find(".//" + X + "a") is None

        # Lists are scoped to each note, never flattened or merged with the
        # endnotes collection's outer ol. Ordinary paragraphs close a list.
        end_body = end.find(X + "ol/" + X + "li")
        for body in (foot, end_body):
            roots = body.findall(X + "ul")
            assert len(roots) == 2, ET.tostring(body)
            assert roots[0].get("role") == "list"
            items = roots[0].findall(X + "li")
            assert len(items) == 2
            assert "".join(items[0].find(X + "p").itertext()) == "Bullet top"
            child = items[0].find(X + "ul/" + X + "li/" + X + "p")
            assert child is not None and "".join(child.find(X + "a").itertext()) == "Nested bullet"
            assert child.find(X + "bdi[@class='scribus-note-bullet-label']").text == "▪"
            assert "scribus-note-custom-bullet" in items[0].find(X + "ul/" + X + "li").get("class").split()
            assert "".join(items[1].itertext()) == "Sibling bullet"
            new_item = roots[1].find(X + "li/" + X + "p")
            assert "".join(new_item.find(X + "a").itertext()) == "New bullet list"
            assert new_item.find(X + "bdi[@class='scribus-note-bullet-label']").text == "🔹"
            assert all((label.tail or "").startswith(" ") and label.get("dir") == "ltr"
                       for label in body.findall(".//" + X + "bdi[@class='scribus-note-bullet-label']"))
            assert any("".join(p.itertext()) == "After bullets" for p in body.findall(X + "p"))
            numbered = body.findall(X + "ol")
            assert len(numbered) == 4
            labels = [span.text for span in body.findall(".//" + X + "bdi[@class='scribus-note-number-label']")]
            assert labels == ["5.", "3.", "3.2.", "3.3.", "4.", "iv.", "b.", "IV.", "B.", "5."], labels
            assert all(span.get("dir") == "ltr" for span in body.findall(".//" + X + "bdi[@class='scribus-note-number-label']"))
            assert all((span.tail or "").startswith(" ") for span in body.findall(".//" + X + "bdi[@class='scribus-note-number-label']"))
            assert numbered[0].get("role") == "list"
            assert "scribus-note-numbered" in numbered[0].get("class").split()
            assert len(numbered[0].findall(X + "li")) == 1
            assert len(numbered[1].findall(X + "li")) == 2
            child_list = numbered[1].find(X + "li/" + X + "ol")
            assert len(child_list.findall(X + "li")) == 2
            mixed = numbered[2].find(".//" + X + "ul/" + X + "li/" + X + "p")
            assert mixed is not None and "".join(mixed.itertext()) == "Mixed bullet child"
            assert any("".join(p.itertext()) == "After numbers" for p in body.findall(X + "p"))
        assert end_body.find(X + "ul/" + X + "li/" + X + "ul").get("dir") == "rtl"
        assert footnotes[1].find(X + "ul") is None
        assert [label.text for label in footnotes[1].findall(".//" + X + "bdi[@class='scribus-note-number-label']")] == ["5.", "5.2.", "6."]
        assert not end.findall(".//*[@role='doc-footnote']")
        assert all(node.get(E + "type") != "endnote" for node in end.iter())
        for page in (pages["chapter.xhtml"], pages["notes.xhtml"]):
            assert "Second paragraph" in "".join(page.itertext())
            assert page.find(".//" + X + "br") is not None
            assert "Cached body" not in "".join(page.itertext())
        opf = ET.fromstring(archive.read("OEBPS/content.opf"))
        assert opf.findall(O + "spine/" + O + "itemref")[-1].get("idref") == "endnotes"
        assert pages["nav.xhtml"].find(".//" + X + "a[@href='notes.xhtml#endnotes']") is not None
        assert b"li.scribus-note-custom-bullet { list-style-type: none; }" in archive.read("OEBPS/styles.css")


before = snapshot()
note_names = {kind: name for name, text in before for kind, words in (("foot", "Live footnote 😀"), ("end", "Live endnote తెలుగు")) if words in text}
assert set(note_names) == {"foot", "end"}, note_names
report = scribus.epubMixedReadingOrderPreflight()
assert report["status"] == "ready", report
assert sum(issue["code"] == "note-placement" for issue in report["issues"]) == 3
assert sum(issue["code"] == "note-numbering" for issue in report["issues"]) == 3
assert sum(issue["code"] == "note-external-link" for issue in report["issues"]) == 3
assert sum(issue["code"] == "note-bullet-symbol" for issue in report["issues"]) == 2
with tempfile.TemporaryDirectory(prefix="epub-notes-", dir=output) as generated:
    directory = Path(generated)
    for index, mode in enumerate((scribus.exportEpubTextOnly, scribus.exportEpubTextAndImages)):
        path = directory / (str(index) + ".epub")
        result = mode(str(path), *publication, {}, {}, "", index == 1)
        assert result["status"] == "exported", result
        inspect(path)
        saved = path.read_bytes()
        assert mode(str(path), *publication)["status"] == "output-exists"
        assert path.read_bytes() == saved
        assert snapshot() == before
    # Exercise existing native Scripter authoring on the actual note frame.
    scribus.setURIAnnotation("javascript:alert(1)", note_names["foot"])
    assert scribus.epubMixedReadingOrderPreflight()["status"] == "unsupported-content"
    rejected = directory / "unsafe-note-link.epub"
    assert scribus.exportEpubTextAndImages(str(rejected), *publication)["status"] == "unsupported-content"
    assert not rejected.exists()
    scribus.setURIAnnotation(foot_uri, note_names["foot"])
    assert scribus.epubMixedReadingOrderPreflight()["status"] == "ready"
    assert snapshot() == before
    proof = output / ("notes-" + directory.name + ".epub")
    assert scribus.exportEpubTextAndImages(str(proof), *publication)["status"] == "exported"
    inspect(proof)
scribus.closeDoc()
print("EPUB_NOTES_PASSED", flush=True)
