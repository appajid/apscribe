#!/usr/bin/env python3
"""Relative leading, source preservation and SLA reopen.
For copyright/licensing information see the repository COPYING file.
"""
import os
from pathlib import Path
import tempfile
import uuid
import xml.etree.ElementTree as ET
import zipfile
import scribus

X = '{http://www.w3.org/1999/xhtml}'
output = Path(os.environ['SCRIBUS_TEST_OUTPUT_DIR'])
output.mkdir(parents=True, exist_ok=True)
text = ('Selectable leading తెలుగు العربية. ' * 8).strip()
styles = {'Leading body': 0}
characters = {'Leading character': 'plain'}


def snapshot(path):
    assert scribus.saveDocAs(str(path))
    root = ET.parse(path)
    objects = [ET.tostring(n) for n in root.iter() if n.tag in ('PageObject', 'FrameObject')]
    styles = [ET.tostring(n) for n in root.iter() if n.tag in ('ParagraphStyle', 'CharacterStyle')]
    assert objects and styles, 'Native objects or styles were not captured'
    return objects + styles


with tempfile.TemporaryDirectory(prefix='epub-leading-', dir=output) as tmp:
    work = Path(tmp)
    for grouped in (False, True):
        for mode in (0, 1, 2):
            case = ('group' if grouped else 'body') + '-' + str(mode)
            pub = ('urn:uuid:' + str(uuid.uuid4()), 'Relative Leading — ' + case, 'en')
            assert scribus.newDocument((595, 842), (20, 20, 20, 20), scribus.PORTRAIT, 1, scribus.UNIT_POINTS, scribus.PAGE_1, 0, 1)
            scribus.setBaseLine(24, 0)
            scribus.createCharStyle('Leading character', fontsize=12)
            scribus.createParagraphStyle('Leading body', charstyle='Leading character', linespacingmode=mode, linespacing=18)
            story = scribus.createText(40, 40, 330, 600, 'Leading story')
            scribus.setText(text, story)
            scribus.setParagraphStyle('Leading body', story)
            if grouped:
                outer = scribus.createText(400, 40, 150, 500, 'Outer body')
                scribus.setText('Before\n\nAfter', outer)
                tail = scribus.createText(40, 660, 300, 40, 'Group tail')
                scribus.setText('Group tail', tail)
                group = scribus.groupObjects([tail, story])
                scribus.insertAnchoredObject(group, outer, 7)
            source = work / (case + '.sla')
            original = snapshot(source)
            for reopened in (False, True):
                if reopened:
                    scribus.closeDoc()
                    assert scribus.openDoc(str(source))
                    original = snapshot(work / (case + '-reopened-baseline.sla'))
                report = scribus.epubMixedReadingOrderPreflight(styles, characters, preserveTextAppearance=True)
                assert report['status'] == 'ready', report
                destination = work / (case + ('-reopened' if reopened else '') + '.epub')
                result = scribus.exportEpubTextAndImages(str(destination), *pub, styles, characters, preserveTextAppearance=True)
                assert result['status'] == 'exported', result
                with zipfile.ZipFile(destination) as archive:
                    root = ET.fromstring(archive.read('OEBPS/chapter.xhtml'))
                    paragraph = next(p for p in root.findall('.//' + X + 'p') if ''.join(p.itertext()) == text)
                    css = paragraph.get('style', '')
                    if mode == 1:
                        assert 'line-height:' not in css, css
                    else:
                        assert ('line-height:1.5' if mode == 0 else 'line-height:2') in css, css
                        assert 'line-height:18pt' not in css and 'line-height:24pt' not in css
                assert snapshot(work / (case + '-after.sla')) == original
                old = destination.read_bytes()
                assert scribus.exportEpubTextAndImages(str(destination), *pub, styles, characters, preserveTextAppearance=True)['status'] == 'output-exists'
                assert destination.read_bytes() == old
                if reopened and os.environ.get('APSCRIBE_EPUB_LEADING_PROOFS'):
                    retained = Path(os.environ['APSCRIBE_EPUB_LEADING_PROOFS']) / (case + '.epub')
                    assert retained.is_absolute() and retained.parent.is_dir() and not retained.exists()
                    retained.write_bytes(old)
            plain = work / (case + '-plain.epub')
            result = scribus.exportEpubTextAndImages(str(plain), *pub, styles, characters)
            if mode == 2:
                assert result['status'] != 'exported' and not plain.exists(), result
            else:
                assert result['status'] == 'exported', result
                with zipfile.ZipFile(plain) as archive:
                    assert b'line-height:' not in archive.read('OEBPS/chapter.xhtml')
            scribus.closeDoc()
print('EPUB_LEADING_PASSED', flush=True)
