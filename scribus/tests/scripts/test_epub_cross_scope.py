#!/usr/bin/env python3
"""Whole-publication references across native anchored-group boundaries.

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


def snapshot(path):
    assert scribus.saveDocAs(str(path))
    root = ET.parse(path)
    objects = [ET.tostring(n) for n in root.iter() if n.tag in ('PageObject', 'FrameObject')]
    marks = [ET.tostring(n) for n in root.iter('Mark')]
    assert objects and marks, 'Native objects or marks were not captured'
    return objects + marks


with tempfile.TemporaryDirectory(prefix='epub-cross-scope-', dir=output) as tmp:
    work = Path(tmp)
    for nested in (False, True):
        for mode in (0, 1, 2):
            case = ('nested' if nested else 'direct') + '-' + str(mode)
            publication = ('urn:uuid:' + str(uuid.uuid4()), 'Cross Scope References — ' + case, 'en')
            assert scribus.newDocument((595, 842), (20, 20, 20, 20), scribus.PORTRAIT, 1, scribus.UNIT_POINTS, scribus.PAGE_1, 0, 1)
            outer = scribus.createText(40, 40, 330, 650, 'Outer story')
            scribus.setText('Outer destination\nBefore\n\nAfter\nForward: ', outer)
            child = scribus.createText(400, 40, 150, 120, 'Inner story')
            scribus.setText('Inner destination\nBack: ', child)
            tail = scribus.createText(400, 200, 150, 40, 'Group tail')
            scribus.setText('Group tail', tail)
            external = scribus.createText(40, 740, 330, 50, 'External destination frame')
            scribus.setText('External destination', external)
            scribus.createCrossReferenceTarget('outside', outer, 0)
            scribus.createCrossReferenceTarget('inside', child, 0)
            scribus.createCrossReferenceTarget('external', external, 0)
            scribus.insertCrossReference('outside', child, -1, 'Back link', 'paragraph')
            scribus.insertCrossReference('inside', outer, -1, 'Forward link', 'paragraph')
            scribus.insertText('\nExternal: ', -1, child)
            scribus.insertCrossReference('external', child, -1, 'External link', 'paragraph')
            group = scribus.groupObjects([tail, child])
            if nested:
                sibling = scribus.createText(400, 260, 150, 40, 'Outer group tail')
                scribus.setText('Nested continuation', sibling)
                group = scribus.groupObjects([group, sibling])
            text = scribus.getAllText(outer)
            position = len(text[:text.index('Before') + len('Before') + 1].encode('utf-16-le')) // 2
            scribus.insertAnchoredObject(group, outer, position)
            scribus.setAnchoredObjectOptions(group, {'mode': mode})
            source = work / (case + '.sla')
            original = snapshot(source)
            for reopened in (False, True):
                if reopened:
                    scribus.closeDoc()
                    assert scribus.openDoc(str(source))
                    original = snapshot(work / (case + '-reopened-baseline.sla'))
                report = scribus.epubMixedReadingOrderPreflight()
                assert report['status'] == 'ready', report
                destination = work / (case + ('-reopened' if reopened else '') + '.epub')
                result = scribus.exportEpubTextAndImages(str(destination), *publication)
                assert result['status'] == 'exported', result
                with zipfile.ZipFile(destination) as archive:
                    main = ET.fromstring(archive.read('OEBPS/chapter.xhtml')).find('.//' + X + 'main')
                    ids = {e.get('id') for e in main.iter() if e.get('id')}
                    links = main.findall('.//' + X + 'a')
                    assert len(links) == 3
                    assert {''.join(a.itertext()) for a in links} == {'Inner destination', 'Outer destination', 'External destination'}
                    assert all(a.get('href').partition('#')[0] in ('', 'chapter.xhtml') and
                               a.get('href').partition('#')[2] in ids for a in links), [(a.get('href'), ids) for a in links]
                    assert ''.join(main.itertext()).index('Before') < ''.join(main.itertext()).index('Group tail') < ''.join(main.itertext()).index('After')
                assert snapshot(work / (case + '-after.sla')) == original
                old = destination.read_bytes()
                assert scribus.exportEpubTextAndImages(str(destination), *publication)['status'] == 'output-exists'
                assert destination.read_bytes() == old
                if reopened and os.environ.get('APSCRIBE_EPUB_CROSS_SCOPE_PROOFS'):
                    retained = Path(os.environ['APSCRIBE_EPUB_CROSS_SCOPE_PROOFS']) / (case + '.epub')
                    assert retained.is_absolute() and retained.parent.is_dir() and not retained.exists()
                    retained.write_bytes(old)
            # Excluding the destination must fail final whole-publication target
            # validation, even though a group fragment can inspect its reference.
            scribus.setObjectAttributes([{'Name': 'scribus:epub-excluded', 'Type': 'Boolean', 'Value': 'true',
                'Parameter': '', 'Relationship': '', 'RelationshipTo': '', 'AutoAddTo': ''}], external)
            rejected = work / (case + '-excluded.epub')
            assert scribus.exportEpubTextAndImages(str(rejected), *publication)['status'] != 'exported'
            assert not rejected.exists()
            scribus.closeDoc()

print('EPUB_CROSS_SCOPE_PASSED', flush=True)
