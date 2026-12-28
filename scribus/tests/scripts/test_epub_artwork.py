#!/usr/bin/env python3
"""Explicit artwork conversion never flattens neighboring text/tables.

For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program.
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
prefix = 'Before artwork — selectable తెలుగు.'
suffix = 'After artwork — editable العربية.'
description = 'తెలుగు చిత్రం'


def u16(text):
    return len(text.encode('utf-16-le')) // 2


def snapshot(path):
    assert scribus.saveDocAs(str(path))
    return [ET.tostring(n) for n in ET.parse(path).iter() if n.get('AutoName') in tracked]


def verify(path):
    before = snapshot(path.with_suffix('.before.sla'))
    report = scribus.epubMixedReadingOrderPreflight(preserveTextAppearance=True)
    assert report['status'] == 'ready', report
    assert any(i['code'] == 'artwork-conversion' and i['severity'] == 'warning' for i in report['issues']), report
    result = scribus.exportEpubTextAndImages(str(path), *publication, preserveTextAppearance=True)
    assert result['status'] == 'exported', result
    with zipfile.ZipFile(path) as archive:
        raw = archive.read('OEBPS/chapter.xhtml')
        chapter = ET.fromstring(raw)
        text = ''.join(chapter.itertext())
        assert prefix in text and suffix in text, text
        images = chapter.findall('.//' + X + 'img')
        assert len(images) == 2, 'A text frame or whole mixed group was rasterized'
        tables = chapter.findall('.//' + X + 'table')
        assert len(tables) == 1 and 'Still editable table' in ''.join(tables[0].itertext()), 'Semantic table became pixels or disappeared'
        meaningful = next(i for i in images if i.get('alt') == description)
        assert meaningful.get('lang') == 'te'
        assert meaningful.get('{http://www.w3.org/XML/1998/namespace}lang') == 'te'
        parents = {child: parent for parent in chapter.iter() for child in parent}
        ancestor = meaningful
        widths = []
        while ancestor is not None:
            widths.append(ancestor.get('style', ''))
            ancestor = parents.get(ancestor)
        assert any('70%' in style for style in widths), (context, widths)
        decorative = next(i for i in images if i.get('role') == 'presentation')
        assert decorative.get('alt') == '' and decorative.get('lang') is None
        for image in images:
            pixels = archive.read('OEBPS/' + image.get('src'))
            assert pixels.startswith(b'\x89PNG\r\n\x1a\n')
        assert b'\xef\xbf\xbc' not in raw
        assert b'scribus:epub-artwork-image' not in raw, 'Private metadata leaked'
    assert snapshot(path.with_suffix('.after.sla')) == before
    original = path.read_bytes()
    assert scribus.exportEpubTextAndImages(str(path), *publication, preserveTextAppearance=True)['status'] == 'output-exists'
    assert path.read_bytes() == original


with tempfile.TemporaryDirectory(prefix='epub-artwork-', dir=output) as tmp:
    work = Path(tmp)
    for context in ('standalone', 'grouped', 'inline', 'above-line', 'floating', 'anchored-group'):
        publication = ('urn:uuid:' + str(uuid.uuid4()), 'Explicit Artwork — ' + context, 'en')
        assert scribus.newDocument((595, 842), (20, 20, 20, 20), scribus.PORTRAIT, 1, scribus.UNIT_POINTS, scribus.PAGE_1, 0, 1)
        scribus.defineColorRGB('Artwork red', 210, 40, 60)
        scribus.defineColorRGB('Artwork blue', 30, 100, 220)
        story = scribus.createText(40, 40, 330, 600, 'Selectable story')
        source_text = prefix + ('  ' if context == 'inline' else '\n\n') + suffix
        scribus.setText(source_text+'\n\n', story)
        shape = scribus.createEllipse(400, 60, 110, 80, 'Converted ellipse')
        scribus.setGradientFill(scribus.FILL_HORIZONTALG, 'Artwork red', 100, 'Artwork blue', 100, shape)
        scribus.setLineColor('Artwork blue', shape); scribus.setLineWidth(3, shape)
        decorative = scribus.createEllipse(400, 180, 60, 40, 'Decorative artwork')
        scribus.setFillColor('Artwork blue', decorative); scribus.setLineColor('None', decorative)
        assert scribus.epubArtworkPreflight(shape)['status'] == 'unsupported-content'
        assert scribus.epubMixedReadingOrderPreflight()['status'] == 'unsupported-content', 'Implicit conversion was enabled'
        scribus.setEpubArtworkOptions(shape, {'enabled': True, 'description': description, 'language': 'te', 'widthPercent': 70})
        scribus.setEpubArtworkOptions(decorative, {'enabled': True, 'decorative': True, 'widthPercent': 35})
        ready = scribus.epubArtworkPreflight(shape)
        assert ready['status'] == 'ready' and ready['mediaType'] == 'image/png', ready
        assert ready['pixelWidth'] > 200 and ready['pixelHeight'] > 150
        saved = ready['settings']
        for edits in ({'enabled': 1}, {'resolution': True}, {'resolution': 71}, {'resolution': 601},
                      {'widthPercent': 101}, {'resolution': 2**70}, {'description': '\x00'},
                      {'language': 'not_a_language'}, {'decorative': True}, {'unknown': True}, {1: True}):
            try:
                scribus.setEpubArtworkOptions(shape, edits)
            except (TypeError, ValueError, OverflowError):
                pass
            else:
                raise AssertionError(('Invalid edit was accepted', edits))
            assert scribus.epubArtworkPreflight(shape)['settings'] == saved, edits
        try:
            scribus.setEpubArtworkOptions(story, {'enabled': True})
        except ValueError:
            pass
        else:
            raise AssertionError('A text frame was eligible for flattening')
        table = scribus.createTable(400, 260, 120, 40, 1, 1, 'Semantic table')
        scribus.setCellText(0, 0, 'Still editable table', table)
        try:
            scribus.setEpubArtworkOptions(table, {'enabled': True})
        except ValueError:
            pass
        else:
            raise AssertionError('A table was eligible for flattening')
        scribus.insertAnchoredObject(table, story, u16(source_text+'\n'))
        tracked = {story, shape, decorative, table}
        if context in ('grouped', 'anchored-group'):
            group = scribus.groupObjects([story, shape, decorative]); tracked.add(group)
            try:
                scribus.setEpubArtworkOptions(group, {'enabled': True})
            except ValueError:
                pass
            else:
                raise AssertionError('A whole mixed group was eligible for flattening')
            if context == 'anchored-group':
                outer = scribus.createText(20, 20, 500, 760, 'Outer story')
                scribus.setText('Before group\n\nAfter group', outer)
                scribus.insertAnchoredObject(group, outer, u16('Before group\n')); tracked.add(outer)
        elif context in ('inline', 'above-line', 'floating'):
            scribus.insertAnchoredObject(shape, story, u16(prefix + (' ' if context == 'inline' else '\n')))
            scribus.setAnchoredObjectOptions(shape, {'mode': {'inline': 0, 'above-line': 1, 'floating': 2}[context]})
        verify(work/(context+'-first.epub'))
        source = work/(context+'.sla'); assert scribus.saveDocAs(str(source)); scribus.closeDoc()
        assert scribus.openDoc(str(source))
        assert scribus.epubArtworkPreflight(shape)['settings'] == saved
        final = work/(context+'.epub'); verify(final)
        proof_dir = os.environ.get('APSCRIBE_EPUB_ARTWORK_PROOF_DIR')
        if proof_dir:
            target = Path(proof_dir)/(context+'.epub')
            assert target.is_absolute() and target.parent.is_dir() and not target.exists()
            target.write_bytes(final.read_bytes())
            native = target.with_suffix('.sla'); assert not native.exists(); native.write_bytes(source.read_bytes())
        scribus.closeDoc()
    # A damaged saved flag or an unsupported paint request must not create
    # partial output. Explicitly disabled settings stay intact on valid shapes.
    for label, damage in [('bad-metadata', 'metadata'), ('unsupported-pattern', 'pattern')]:
        tree = ET.parse(work/'standalone.sla')
        item = next(n for n in tree.iter() if n.get('AutoName') == 'Converted ellipse')
        if damage == 'metadata':
            attr = next(n for n in item.iter() if n.get('Name') == 'scribus:epub-artwork-image')
            attr.set('Value', '{broken JSON')
        else:
            item.set('GradientType', '8')
        damaged = work/(label+'.sla'); tree.write(damaged, encoding='UTF-8', xml_declaration=True)
        assert scribus.openDoc(str(damaged))
        target = work/(label+'.epub')
        report = scribus.epubMixedReadingOrderPreflight()
        assert report['status'] == 'unsupported-content', report
        assert scribus.exportEpubTextAndImages(str(target), *publication)['status'] != 'exported'
        assert not target.exists()
        scribus.closeDoc()
print('EPUB_ARTWORK_PASSED', flush=True)
