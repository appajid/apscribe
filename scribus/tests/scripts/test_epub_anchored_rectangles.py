#!/usr/bin/env python3
"""Anchored rectangular vector artwork in EPUB, including SLA persistence.

For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program.
"""
import os
from pathlib import Path
import tempfile
import xml.etree.ElementTree as ET
import zipfile

import scribus

X = '{http://www.w3.org/1999/xhtml}'
SVG = '{http://www.w3.org/2000/svg}'
OPF = '{http://www.idpf.org/2007/opf}'
output = Path(os.environ['SCRIBUS_TEST_OUTPUT_DIR'])
output.mkdir(parents=True, exist_ok=True)
publication = ('urn:apscribe:anchored-rectangles', 'Anchored Rectangles', 'te')


def units(value):
    return len(value.encode('utf-16-le')) // 2


def snapshot():
    return (scribus.getAllText(story), scribus.getAnchoredObjectOptions(inline),
            scribus.getAnchoredObjectOptions(above))


def export_check(destination):
    before = snapshot()
    report = scribus.epubMixedReadingOrderPreflight()
    assert report['status'] == 'ready', report
    assert report['blockKinds'] == ['paragraph', 'image', 'paragraph'], report
    assert report['imageMediaTypes'] == ['image/svg+xml', 'image/svg+xml'], report
    warnings = [issue for issue in report['issues'] if issue['code'] == 'inline-rectangle-fidelity']
    assert len(warnings) == 2 and all(issue['severity'] == 'warning' for issue in warnings)
    assert scribus.exportEpubTextAndImages(str(destination), *publication)['status'] == 'exported'
    with zipfile.ZipFile(destination) as archive:
        chapter = ET.fromstring(archive.read('OEBPS/chapter.xhtml'))
        main = chapter.find('.//' + X + 'main')
        assert [element.tag for element in main] == [X+'h1', X+'p', X+'figure', X+'p']
        assert main[1].text == 'Before 😀 తెలుగు '
        assert main[1].find(X+'img').tail == ' After'
        assert main[3].text == 'Tail'
        images = main.findall('.//' + X + 'img')
        assert len(images) == 2
        assert all(image.get('src').endswith('.svg') and image.get('alt') == '' for image in images)
        assert all(image.get('role') != 'presentation' for image in images)
        for index, image in enumerate(images):
            rectangle = ET.fromstring(archive.read('OEBPS/' + image.get('src'))).find(SVG+'rect')
            assert rectangle is not None
            assert rectangle.get('fill') == '#fe1913'
            assert rectangle.get('fill-opacity') == '0.75', ET.tostring(rectangle)
            assert rectangle.get('width') == '60' and rectangle.get('height') == '30'
            assert rectangle.get('stroke-width') == ('1' if index == 0 else '0')
            assert rectangle.get('stroke') == ('#000000' if index == 0 else 'none')
        manifest = ET.fromstring(archive.read('OEBPS/content.opf'))
        content = next(item for item in manifest.findall('.//' + OPF+'item')
                       if item.get('href') == 'chapter.xhtml')
        assert 'svg' in content.get('properties', '').split()
    assert snapshot() == before, 'export changed text or anchors'
    previous = destination.read_bytes()
    assert scribus.exportEpubTextAndImages(str(destination), *publication)['status'] == 'output-exists'
    assert destination.read_bytes() == previous


with tempfile.TemporaryDirectory(prefix='epub-anchor-rectangles-', dir=output) as generated:
    directory = Path(generated)
    assert scribus.newDocument((595, 842), (20, 20, 20, 20), scribus.PORTRAIT,
        1, scribus.UNIT_POINTS, scribus.PAGE_1, 0, 1)
    scribus.defineColorRGB('EPUB Rectangle Red', 254, 25, 19)
    scribus.defineColorRGB('EPUB Rectangle Black', 0, 0, 0)
    story = scribus.createText(40, 40, 300, 500, 'Rectangle story')
    scribus.setText('Before 😀 తెలుగు  After\n\nTail', story)
    inline = scribus.createRect(400, 40, 60, 30, 'Inline coloured rectangle')
    above = scribus.createRect(400, 100, 60, 30, 'Above-line coloured rectangle')
    for name, border in ((inline, 1), (above, 0)):
        scribus.setFillColor('EPUB Rectangle Red', name)
        scribus.setLineColor('EPUB Rectangle Black', name)
        scribus.setLineWidth(border, name)
        # This legacy Scripter setter takes opacity (1 = opaque), unlike the
        # C++ PageItem transparency setter. Request 75% opacity explicitly.
        scribus.setFillTransparency(0.75, name)
    scribus.insertAnchoredObject(inline, story, units('Before 😀 తెలుగు '))
    value = scribus.getAllText(story)
    first_break = value.index('\r')
    scribus.insertAnchoredObject(above, story, units(value[:first_break+1]))
    scribus.setAnchoredObjectOptions(above, {'mode': 1})
    export_check(directory / 'anchored-rectangles.epub')
    source = directory / 'anchored-rectangles.sla'
    assert scribus.saveDocAs(str(source))
    scribus.closeDoc()
    assert scribus.openDoc(str(source))
    export_check(directory / 'reopened.epub')
    proof = os.environ.get('APSCRIBE_EPUB_RECTANGLE_PROOF')
    if proof:
        proof = Path(proof)
        assert proof.is_absolute() and not proof.exists()
        proof.write_bytes((directory / 'reopened.epub').read_bytes())
    scribus.setAnchoredObjectOptions(inline, {'mode': 2, 'xOffset': 36, 'yOffset': 12,
                                           'wrapMode': 1, 'wrapLeft': 4, 'wrapRight': 6})
    export_check(directory / 'floating.epub')
    report = scribus.epubMixedReadingOrderPreflight()
    assert any(issue['code'] == 'floating-anchor-reflow' and issue['severity'] == 'warning'
               for issue in report['issues']), report
    floating_sla = directory / 'floating.sla'
    scribus.saveDocAs(str(floating_sla))
    scribus.closeDoc()
    assert scribus.openDoc(str(floating_sla))
    assert scribus.getAnchoredObjectOptions(inline)['mode'] == 2
    reopened_options = scribus.getAnchoredObjectOptions(inline)
    for key, expected in {'xOffset': 36, 'yOffset': 12, 'wrapMode': 1, 'wrapLeft': 4, 'wrapRight': 6}.items():
        assert reopened_options[key] == expected, (key, reopened_options)
    export_check(directory / 'floating-reopened.epub')
    proof = os.environ.get('APSCRIBE_EPUB_FLOATING_RECTANGLE_PROOF')
    if proof:
        proof = Path(proof)
        assert proof.is_absolute() and not proof.exists()
        proof.write_bytes((directory / 'floating-reopened.epub').read_bytes())
    scribus.setAnchoredObjectOptions(inline, {'mode': 0})
    export_check(directory / 'restored.epub')
    scribus.closeDoc()

print('EPUB_ANCHORED_RECTANGLES_PASSED', flush=True)
