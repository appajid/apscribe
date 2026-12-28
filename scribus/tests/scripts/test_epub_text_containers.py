#!/usr/bin/env python3
"""Semantic text-frame boxes retain text and native source state.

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
output = Path(os.environ['SCRIBUS_TEST_OUTPUT_DIR'])
output.mkdir(parents=True, exist_ok=True)


def snapshot(path):
    assert scribus.saveDocAs(str(path))
    root = ET.parse(path)
    return [ET.tostring(n) for n in root.iter() if n.get('AutoName') in tracked]


def verify(path, selected):
    before = snapshot(path.with_suffix('.before.sla'))
    report = scribus.epubMixedReadingOrderPreflight(preserveTextAppearance=selected)
    assert report['status'] == 'ready', report
    warnings = [i for i in report['issues'] if i['code'] == 'text-container-reflow']
    assert bool(warnings) == selected, report
    assert all(i['severity'] == 'warning' for i in warnings)
    result = scribus.exportEpubTextAndImages(str(path), *publication, preserveTextAppearance=selected)
    assert result['status'] == 'exported', result
    with zipfile.ZipFile(path) as archive:
        docs = [ET.fromstring(archive.read(n)) for n in archive.namelist()
                if n.startswith('OEBPS/') and n.endswith('.xhtml') and n != 'OEBPS/nav.xhtml']
        nodes = [n for doc in docs for n in doc.iter()]
        boxes = [n for n in nodes if n.get('class') == 'scribus-text-container']
        assert bool(boxes) == selected
        if selected:
            main = next(n for n in boxes if 'padding: 4pt 6pt 8pt 10pt;' in n.get('style', ''))
            assert 'background-color: rgba(51, 102, 153, 0.5);' in main.get('style', '')
            assert 'border-top: 2pt solid #000000;' in main.get('style', ''), main.attrib
            assert 'border-radius: 6pt;' in main.get('style', '')
            assert any(n.tag == X+'table' for n in main.iter()), 'promoted table escaped text container'
            assert all(any(n.tag == X+'p' and text in ''.join(n.itertext()) for n in main.iter())
                       for text in ('Before table — తెలుగు العربية.', 'After table: selectable text.'))
            assert all('frame:' not in archive.read(n).decode() for n in archive.namelist() if n.endswith(('.xhtml', '.css')))
        assert len([n for n in nodes if n.tag == X+'table']) == 1
        assert any(n.tag == X+'td' and 'Semantic cell' in ''.join(n.itertext()) for n in nodes)
        assert all(n.tag != X+'img' for n in nodes), 'text/table was flattened into an image'
    assert snapshot(path.with_suffix('.after.sla')) == before
    original = path.read_bytes()
    assert scribus.exportEpubTextAndImages(str(path), *publication, preserveTextAppearance=selected)['status'] == 'output-exists'
    assert path.read_bytes() == original


with tempfile.TemporaryDirectory(prefix='epub-containers-', dir=output) as tmp:
    work = Path(tmp)
    for context in ('standalone', 'linked', 'grouped', 'anchored-group'):
        publication = ('urn:apscribe:containers:'+context, 'Semantic Text Containers — '+context, 'en')
        assert scribus.newDocument((595, 842), (20, 20, 20, 20), scribus.PORTRAIT, 1, scribus.UNIT_POINTS, scribus.PAGE_1, 0, 1)
        scribus.defineColorRGB('Container blue', 51, 102, 153)
        scribus.defineColorRGB('Container ink', 0, 0, 0)
        story = scribus.createText(40, 40, 330, 600, 'Container story')
        text = 'Before table — తెలుగు العربية.\n\nAfter table: selectable text.'
        scribus.setText(text, story)
        scribus.setFillColor('Container blue', story)
        scribus.setFillTransparency(0.5, story)
        scribus.setLineColor('Container ink', story); scribus.setLineWidth(2, story)
        scribus.setTextDistances(10, 6, 4, 8, story)
        scribus.setCornerRadius(6, story)
        table = scribus.createTable(400, 40, 140, 90, 1, 1, 'Container table')
        scribus.setCellText(0, 0, 'Semantic cell', table)
        scribus.insertAnchoredObject(table, story, len('Before table — తెలుగు العربية.\n'))
        tracked = {story, table}
        if context == 'linked':
            tail = scribus.createText(40, 700, 330, 90, 'Container continuation')
            scribus.setFillColor('Container blue', tail); scribus.setFillTransparency(0.5, tail)
            scribus.setLineColor('Container ink', tail); scribus.setLineWidth(2, tail)
            scribus.setTextDistances(10, 6, 4, 8, tail); scribus.setCornerRadius(6, tail)
            scribus.linkTextFrames(story, tail); tracked.add(tail)
        if context in ('grouped', 'anchored-group'):
            tail = scribus.createText(400, 180, 140, 60, 'Container group tail')
            scribus.setText('Independent group story.', tail); tracked.add(tail)
            group = scribus.groupObjects([story, tail]); tracked.add(group)
            if context == 'anchored-group':
                outer = scribus.createText(20, 20, 500, 760, 'Container outer story')
                scribus.setText('Before group\n\nAfter group', outer)
                scribus.insertAnchoredObject(group, outer, len('Before group\n')); tracked.add(outer)
        verify(work/(context+'-first.epub'), True)
        verify(work/(context+'-plain.epub'), False)
        source = work/(context+'.sla'); assert scribus.saveDocAs(str(source)); scribus.closeDoc()
        assert scribus.openDoc(str(source))
        final = work/(context+'.epub'); verify(final, True)
        proof_dir = os.environ.get('APSCRIBE_EPUB_TEXT_CONTAINER_PROOF_DIR')
        if proof_dir:
            dest = Path(proof_dir)/(context+'.epub')
            assert dest.is_absolute() and dest.parent.is_dir() and not dest.exists()
            dest.write_bytes(final.read_bytes())
            native = dest.with_suffix('.sla'); assert not native.exists(); native.write_bytes(source.read_bytes())
        scribus.closeDoc()
    # Persisted malformed appearance cannot produce a partial output. Opt-out
    # remains explicit and must not rewrite the native frame to silence it.
    source = work/'standalone.sla'
    for label, attribute, value in [('negative-padding', 'TextToFrameDistanceLeft', '-1'), ('gradient', 'GradientType', '1')]:
        tree = ET.parse(source)
        item = next(n for n in tree.iter() if n.get('AutoName') == 'Container story')
        if label == 'negative-padding': assert attribute in item.attrib, (attribute, item.attrib)
        item.set(attribute, value)
        damaged = work/(label+'.sla'); tree.write(damaged, encoding='UTF-8', xml_declaration=True)
        assert scribus.openDoc(str(damaged))
        tracked = {'Container story', 'Container table'}
        before = snapshot(work/(label+'-before.sla'))
        report = scribus.epubMixedReadingOrderPreflight(preserveTextAppearance=True)
        assert report['status'] == 'unsupported-content', report
        target = work/(label+'-must-not-exist.epub')
        assert scribus.exportEpubTextAndImages(str(target), *publication, preserveTextAppearance=True)['status'] != 'exported'
        assert not target.exists()
        assert scribus.epubMixedReadingOrderPreflight(preserveTextAppearance=False)['status'] == 'ready'
        assert snapshot(work/(label+'-after.sla')) == before
        scribus.closeDoc()
print('EPUB_TEXT_CONTAINERS_PASSED', flush=True)
