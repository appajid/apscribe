#!/usr/bin/env python3
"""Native URI annotation preservation and rejection, without opening targets.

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
publication = ("urn:apscribe:epub-links-20261027", "Authored External Links", "en")
output = Path(os.environ["SCRIBUS_TEST_OUTPUT_DIR"])
output.mkdir(parents=True, exist_ok=True)


def snapshot():
    return (scribus.getAllText(story), scribus.isAnnotated(story))


def export_check(path):
    before = snapshot()
    report = scribus.epubMixedReadingOrderPreflight()
    assert report["status"] == "ready", report
    assert any(issue["code"] == "external-link" for issue in report["issues"]), report
    for mode in (scribus.exportEpubTextOnly, scribus.exportEpubTextAndImages):
        target = path.with_name(path.stem + mode.__name__ + ".epub")
        result = mode(str(target), *publication)
        assert result["status"] == "exported", result
        with zipfile.ZipFile(target) as archive:
            main = ET.fromstring(archive.read("OEBPS/chapter.xhtml")).find(".//" + X + "main")
            links = main.findall(".//" + X + "a")
            assert ["".join(link.itertext()) for link in links] == ["Read the guide", "Contact us"], links
            assert all(link.get("href") == "https://example.com/guide?a=1&b=2#intro" for link in links)
            assert main.findall(X + "p")[1].find(X + "a") is None, "Empty paragraph became an empty link"
        saved = target.read_bytes()
        assert mode(str(target), *publication)["status"] == "output-exists"
        assert target.read_bytes() == saved
    assert snapshot() == before, "EPUB export changed the native annotation or text"


with tempfile.TemporaryDirectory(prefix="epub-links-", dir=output) as generated:
    directory = Path(generated)
    assert scribus.newDocument((595, 842), (20, 20, 20, 20), scribus.PORTRAIT,
                               1, scribus.UNIT_POINTS, scribus.PAGE_1, 0, 1)
    story = scribus.createText(40, 40, 350, 600, "Authored link")
    scribus.setText("Read the guide\n\nContact us", story)
    scribus.setURIAnnotation("https://example.com/guide?a=1&b=2#intro", story)
    export_check(directory / "original.epub")
    source = directory / "links.sla"
    scribus.saveDocAs(str(source))
    scribus.closeDoc()
    assert scribus.openDoc(str(source))
    export_check(directory / "reopened.epub")
    # Keep a synthetic validator proof outside the temporary fixture, without overwriting.
    proof = output / "external-links.epub"
    if proof.exists():
        proof = output / ("external-links-" + directory.name + ".epub")
    assert scribus.exportEpubTextAndImages(str(proof), *publication)["status"] == "exported"
    for index, uri in enumerate(("javascript:alert(1)", "file:///tmp/private", "https://example.com/%0aX",
                                 "mailto:editor@example.com?subject=Header", "")):
        scribus.setURIAnnotation(uri, story)
        before = snapshot()
        report = scribus.epubMixedReadingOrderPreflight()
        assert report["status"] == "unsupported-content", report
        assert any(issue["severity"] == "error" for issue in report["issues"]), report
        target = directory / ("unsafe-" + str(index) + ".epub")
        assert scribus.exportEpubTextAndImages(str(target), *publication)["status"] == "unsupported-content"
        assert not target.exists()
        assert snapshot() == before
    scribus.setURIAnnotation("mailto:editor@example.com", story)
    assert scribus.epubMixedReadingOrderPreflight()["status"] == "ready"
    mail = directory / "mail.epub"
    assert scribus.exportEpubTextOnly(str(mail), *publication)["status"] == "exported"
    with zipfile.ZipFile(mail) as archive:
        main = ET.fromstring(archive.read("OEBPS/chapter.xhtml")).find(".//" + X + "main")
        mail_links = list(main.iter(X + "a"))
        assert len(mail_links) == 2, "Email annotation did not become two paragraph links"
        assert all(a.get("href") == "mailto:editor@example.com" for a in mail_links)
    scribus.setJSActionScript(2, "/* synthetic, never executed */", story)
    scribus.setURIAnnotation("https://example.com", story)
    assert scribus.epubMixedReadingOrderPreflight()["status"] == "unsupported-content", "Extra annotation action was silently discarded"
    scribus.setJSActionScript(2, "", story)
    scribus.setURIAnnotation("https://example.com", story)
    continuation = scribus.createText(40, 650, 350, 80, "Link continuation")
    scribus.linkTextFrames(story, continuation)
    assert scribus.epubMixedReadingOrderPreflight()["status"] == "unsupported-content", "Frame link was expanded across a linked story"
    scribus.isAnnotated(story, deannotate=True)
    scribus.setURIAnnotation("https://example.com", continuation)
    assert scribus.epubMixedReadingOrderPreflight()["status"] == "unsupported-content", "Continuation-frame link was silently discarded"
    scribus.isAnnotated(continuation, deannotate=True)
    scribus.setText("https://example.com is plain authored text", story)
    plain = directory / "plain.epub"
    assert scribus.exportEpubTextOnly(str(plain), *publication)["status"] == "exported"
    with zipfile.ZipFile(plain) as archive:
        main = ET.fromstring(archive.read("OEBPS/chapter.xhtml")).find(".//" + X + "main")
        assert not list(main.iter(X + "a")), "URL auto-detection changed plain text"
    scribus.closeDoc()
print("EPUB_LINKS_PASSED", flush=True)
