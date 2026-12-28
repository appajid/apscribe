#!/usr/bin/env python3
"""Export-only paragraph splitting retains native mixed anchored content.

For copyright/licensing information see the repository COPYING file.
"""
import os
from pathlib import Path
import struct
import tempfile
import uuid
import xml.etree.ElementTree as ET
import zipfile
import zlib
import scribus

X = '{http://www.w3.org/1999/xhtml}'
before = 'Before 😀 తెలుగు '
between = ' Between '
after = ' After العربية'
output = Path(os.environ['SCRIBUS_TEST_OUTPUT_DIR'])
output.mkdir(parents=True, exist_ok=True)


def u16(text):
    return len(text.encode('utf-16-le')) // 2


def chunk(kind, data):
    return struct.pack('>I', len(data)) + kind + data + struct.pack('>I', zlib.crc32(kind + data) & 0xffffffff)


def native_snapshot(path):
    assert scribus.saveDocAs(str(path))
    nodes = [ET.tostring(n) for n in ET.parse(path).iter() if n.tag in ('PageObject', 'FrameObject')]
    assert nodes, 'No native objects captured'
    return nodes


with tempfile.TemporaryDirectory(prefix='epub-mixed-anchors-', dir=output) as tmp:
    work = Path(tmp)
    image_path = work / 'art.png'
    image_path.write_bytes(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', 20, 20, 8, 2, 0, 0, 0))
                          + chunk(b'IDAT', zlib.compress((b'\0' + bytes((30, 110, 200))*20)*20)) + chunk(b'IEND', b''))
    cases = [(kind, mode) for kind in ('group', 'table') for mode in (0, 1, 2)] + [('image', 1), ('combined', 2), ('rotated-image', 1)]
    cases += [('spaced-' + kind, 1) for kind in ('group', 'table', 'image')]
    for case_kind, mode in cases:
        spaced = case_kind.startswith('spaced-')
        kind = case_kind[7:] if spaced else case_kind
        name = case_kind + '-' + str(mode)
        publication = ('urn:uuid:' + str(uuid.uuid4()), 'Mixed Anchor Proof — ' + name, 'en')
        assert scribus.newDocument((595, 842), (20, 20, 20, 20), scribus.PORTRAIT, 1, scribus.UNIT_POINTS, scribus.PAGE_1, 0, 1)
        story = scribus.createText(40, 40, 330, 600, 'Outer body')
        scribus.setText(before + (between if kind == 'combined' else '') + after, story)
        style_map = {}
        if spaced:
            scribus.createParagraphStyle('Spaced body', leftmargin=18, rightmargin=7, firstindent=-4, gapbefore=6, gapafter=3)
            scribus.setParagraphStyle('Spaced body', story)
            style_map = {'Spaced body': 0}
        scribus.createCharStyle('Mixed Bold')
        scribus.selectText(0, 6, story)
        scribus.setCharacterStyle('Mixed Bold', story)
        scribus.selectText(0, 0, story)
        characters = {'Mixed Bold': 'strong'}
        image = scribus.createImage(400, 100, 100, 100, 'Meaningful image')
        scribus.loadImage(str(image_path), image)
        scribus.setEpubImageAltText(image, 'తెలుగు చిత్రం')
        scribus.setEpubImageAltLanguage(image, 'te')
        if kind in ('group', 'combined'):
            text = scribus.createText(400, 40, 150, 40, 'Group body')
            scribus.setText('Selectable group text', text)
            group = scribus.groupObjects([image, text])
            scribus.insertAnchoredObject(group, story, u16(before))
            scribus.setAnchoredObjectOptions(group, {'mode': mode, 'xOffset': 17, 'yOffset': 9})
        if kind in ('table', 'combined'):
            if kind == 'table':
                scribus.insertAnchoredObject(image, story, u16(scribus.getAllText(story)))
            table = scribus.createTable(400, 240, 150, 70, 2, 2, 'Semantic table')
            for row, column, value in ((0, 0, 'Name'), (0, 1, 'Value'), (1, 0, 'తెలుగు'), (1, 1, '42')):
                scribus.setCellText(row, column, value, table)
            scribus.insertAnchoredObject(table, story, u16(before) + (1 + u16(between) if kind == 'combined' else 0))
            scribus.setAnchoredObjectOptions(table, {'mode': mode})
        if kind in ('image', 'rotated-image'):
            if kind == 'rotated-image':
                # The general legacy rotation command resolves page items,
                # unlike the anchor-aware EPUB metadata API below.
                scribus.rotateObjectAbs(33, image)
            scribus.insertAnchoredObject(image, story, u16(before))
            scribus.setAnchoredObjectOptions(image, {'mode': 1})
            scribus.setEpubImageCaption(image, 'Visible caption')
            if kind == 'rotated-image':
                scribus.setEpubUseImageFrameCrop(image, True)
        source_text = scribus.getAllText(story)
        source = work / (name + '.sla')
        original = native_snapshot(source)
        for reopened in (False, True):
            if reopened:
                scribus.closeDoc()
                assert scribus.openDoc(str(source))
                # ItemID hashes follow live pointers. Compare exact snapshots
                # within each opened session, not across pointer allocation.
                original = native_snapshot(work / (name + '-reopened-baseline.sla'))
            report = scribus.epubMixedReadingOrderPreflight(style_map, characters)
            assert report['status'] == 'ready', report
            assert any(i['code'] == 'anchored-block-reflow' and i['severity'] == 'warning' for i in report['issues']), report
            destination = work / (name + ('-reopened' if reopened else '') + '.epub')
            result = scribus.exportEpubTextAndImages(str(destination), *publication, style_map, characters)
            assert result['status'] == 'exported', result
            with zipfile.ZipFile(destination) as archive:
                raw = archive.read('OEBPS/chapter.xhtml')
                main = ET.fromstring(raw).find('.//' + X + 'main')
                assert b'\xef\xbf\xbc' not in raw
                prose = ''.join(main.itertext())
                assert before in prose and after in prose, prose
                assert main.find('.//' + X + 'strong').text == 'Before'
                if spaced:
                    boxes = main.findall(X + 'div')
                    assert len(boxes) == 1
                    css = boxes[0].get('style', '')
                    assert 'margin-left: 18pt' in css and 'margin-right: 7pt' in css and 'margin-top: 6pt' in css and 'margin-bottom: 3pt' in css, css
                    fragments = boxes[0].findall(X + "p[@class='scribus-anchor-fragment']")
                    assert len(fragments) == 2 and 'text-indent:-4.000000pt' in fragments[0].get('style', '')
                    assert 'text-indent:-4' not in fragments[1].get('style', '')
                assert not any(p.find('.//' + X + 'table') is not None or p.find('.//' + X + 'figure') is not None for p in main.findall('.//' + X + 'p'))
                picture = main.find('.//' + X + 'img')
                assert picture.get('lang') == 'te' and picture.get('alt') == 'తెలుగు చిత్రం'
                if kind in ('group', 'combined'):
                    assert prose.index(before) < prose.index('Selectable group text') < prose.index(after)
                if kind in ('table', 'combined'):
                    grid = main.find('.//' + X + 'table')
                    assert [''.join(cell.itertext()) for row in grid.findall('.//' + X + 'tr') for cell in row] == ['Name', 'Value', 'తెలుగు', '42']
                    assert prose.index(before) < prose.index('Name') < prose.index(after)
                if kind == 'combined':
                    assert prose.index('Selectable group text') < prose.index(between) < prose.index('Name')
                if kind in ('image', 'rotated-image'):
                    assert prose.index(before) < prose.index('Visible caption') < prose.index(after)
                if kind == 'rotated-image':
                    assert archive.read('OEBPS/' + picture.get('src')).startswith(b'\x89PNG')
            assert scribus.getAllText(story) == source_text
            assert native_snapshot(work / (name + '-after.sla')) == original
            bytes_before = destination.read_bytes()
            assert scribus.exportEpubTextAndImages(str(destination), *publication, style_map, characters)['status'] == 'output-exists'
            assert destination.read_bytes() == bytes_before
            if reopened and os.environ.get('APSCRIBE_EPUB_MIXED_ANCHOR_PROOFS'):
                retained = Path(os.environ['APSCRIBE_EPUB_MIXED_ANCHOR_PROOFS']) / (name + '.epub')
                assert retained.is_absolute() and retained.parent.is_dir() and not retained.exists()
                retained.write_bytes(bytes_before)
        scribus.closeDoc()

print('EPUB_MIXED_ANCHORS_PASSED', flush=True)
