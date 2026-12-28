#!/usr/bin/env python3
"""Grouped anchor reflow: real document graph, styles/assets/tables and reopen.

For general Scribus (>=1.3.2) copyright/licensing see the repository COPYING file.
"""
import os
from pathlib import Path
import struct
import tempfile
import xml.etree.ElementTree as ET
import zipfile
import zlib
import scribus

X = '{http://www.w3.org/1999/xhtml}'
output = Path(os.environ['SCRIBUS_TEST_OUTPUT_DIR'])
output.mkdir(parents=True, exist_ok=True)
styles = {'Group Heading': 2, 'Group Body': 0}
characters = {'Group Emphasis': 'emphasis'}
publication = ('urn:apscribe:group-anchor-qa', 'Grouped Anchor Proof', 'en')

def chunk(kind, data):
    return struct.pack('>I', len(data)) + kind + data + struct.pack('>I', zlib.crc32(kind + data) & 0xffffffff)

def new_doc():
    assert scribus.newDocument((595, 842), (20, 20, 20, 20), scribus.PORTRAIT,
                               1, scribus.UNIT_POINTS, scribus.PAGE_1, 0, 1)

def attributes(name, values):
    scribus.setObjectAttributes([{'Name': key, 'Type': kind, 'Value': str(value),
        'Parameter': '', 'Relationship': '', 'RelationshipTo': '', 'AutoAddTo': ''}
        for key, kind, value in values], name)

def check_export(path, expected_texts, expected_images=3, headers=False):
    before = (scribus.getAllText(story), scribus.getAnchoredObjectOptions(group))
    report = scribus.epubMixedReadingOrderPreflight(styles, characters)
    assert report['status'] == 'ready', report
    assert report['usedParagraphStyles'] == sorted(styles, key=str.casefold), report
    assert report['usedCharacterStyles'] == ['Group Emphasis'], report
    warnings = [i for i in report['issues'] if i['code'] == 'group-reading-order']
    assert warnings and all(i['severity'] == 'warning' for i in warnings), report
    result = scribus.exportEpubTextAndImages(str(path), *publication, styles, characters)
    assert result['status'] == 'exported', result
    with zipfile.ZipFile(path) as archive:
        raw = archive.read('OEBPS/chapter.xhtml')
        main = ET.fromstring(raw).find('.//' + X + 'main')
        texts = [(''.join(p.itertext()) if (p := e.find(X+'figcaption')) is not None else '')
                 if e.tag == X+'figure' else ''.join(''.join(p.itertext()) for row in e.findall('.//'+X+'tr') for cell in row for p in cell)
                 if e.tag == X+'table' else ''.join(e.itertext()) for e in main]
        assert texts == [publication[1], *expected_texts], texts
        assert main.find(X+'h2') is not None, 'group heading became pixels/plain text'
        assert main.find('.//'+X+'em').text == 'Editable తెలుగు', 'character semantics lost'
        images = main.findall('.//'+X+'img')
        assert len(images) == expected_images, len(images)
        assert images[0].get('alt') == 'తెలుగు చిత్రం'
        assert images[0].get('lang') == 'te'
        assert images[0].get('{http://www.w3.org/XML/1998/namespace}lang') == 'te'
        assert images[-1].get('role') == 'presentation' and images[-1].get('alt') == ''
        for image in images:
            asset = archive.read('OEBPS/' + image.get('src'))
            if image.get('src').endswith('.svg'):
                box = ET.fromstring(asset).find('{http://www.w3.org/2000/svg}rect')
                assert box is not None and box.get('fill') == '#1464b4'
                assert box.get('stroke') == 'none'
            else:
                assert asset.startswith(b'\x89PNG'), 'original image resource lost'
        table = main.find(X+'table')
        assert table is not None and len(table.findall('.//'+X+'tr')) == 2
        cells = [cell for row in table.findall('.//'+X+'tr') for cell in row]
        assert [''.join(p.itertext()) for cell in cells for p in cell] == ['Name', 'Value', 'Alpha', '12']
        assert [cell.tag for cell in cells] == [X+('th' if headers else 'td')]*2 + [X+'td']*2
        if headers:
            assert all(cell.get('scope') == 'col' for cell in cells[:2])
            assert table.get('dir') == 'rtl'
        assert b'\xef\xbf\xbc' not in raw, 'object token leaked into XHTML'
    assert (scribus.getAllText(story), scribus.getAnchoredObjectOptions(group)) == before
    previous = path.read_bytes()
    assert scribus.exportEpubTextAndImages(str(path), *publication, styles, characters)['status'] == 'output-exists'
    assert path.read_bytes() == previous

with tempfile.TemporaryDirectory(prefix='epub-groups-', dir=output) as generated:
    directory = Path(generated)
    png = directory / 'own.png'
    png.write_bytes(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', 4, 4, 8, 2, 0, 0, 0))
                    + chunk(b'IDAT', zlib.compress((b'\0' + bytes((20, 100, 180))*4)*4)) + chunk(b'IEND', b''))
    for mode in (0, 1, 2):
        new_doc()
        scribus.createParagraphStyle('Group Heading')
        scribus.createParagraphStyle('Group Body')
        scribus.createCharStyle('Group Emphasis')
        story = scribus.createText(30, 30, 320, 700, 'Outer story')
        scribus.setText('Before\n\nAfter', story)
        heading = scribus.createText(400, 40, 130, 35, 'Grouped heading')
        scribus.setText('Group title', heading)
        scribus.setParagraphStyle('Group Heading', heading)
        body = scribus.createText(400, 80, 130, 30, 'Grouped body')
        scribus.setText('Editable తెలుగు', body)
        scribus.setParagraphStyle('Group Body', body)
        scribus.selectText(0, len('Editable తెలుగు'), body)
        scribus.setCharacterStyle('Group Emphasis', body)
        scribus.selectText(0, 0, body)
        continuation = scribus.createText(400, 115, 130, 30, 'Group continuation')
        scribus.linkTextFrames(body, continuation)
        image = scribus.createImage(400, 150, 80, 50, 'Grouped image')
        scribus.loadImage(str(png), image)
        scribus.setEpubImageAltText(image, 'తెలుగు చిత్రం')
        scribus.setEpubImageAltLanguage(image, 'te')
        scribus.setEpubImageCaption(image, 'Authored caption')
        assert scribus.embedImage(image)
        scribus.defineColorRGB('Group Blue', 20, 100, 180)
        rectangle = scribus.createRect(400, 205, 30, 10, 'Grouped rectangle')
        scribus.setFillColor('Group Blue', rectangle)
        scribus.setLineWidth(0, rectangle)
        table = scribus.createTable(400, 220, 130, 60, 2, 2, 'Grouped table')
        for (r, c), text in {(0, 0): 'Name', (0, 1): 'Value', (1, 0): 'Alpha', (1, 1): '12'}.items():
            scribus.setCellText(r, c, text, table)
        tail = scribus.createText(400, 310, 130, 35, 'Nested group text')
        scribus.setText('Nested tail', tail)
        decoration = scribus.createImage(400, 355, 40, 30, 'Nested decorative image')
        scribus.loadImage(str(png), decoration)
        scribus.setEpubImageDecorative(decoration, True)
        nested = scribus.groupObjects([decoration, tail])  # Z order deliberately differs from text order.
        group = scribus.groupObjects([nested, table, rectangle, image, continuation, body, heading])
        scribus.insertAnchoredObject(group, story, len('Before\n'))
        scribus.setAnchoredObjectOptions(group, {'mode': mode, 'xOffset': 24, 'yOffset': 12,
                                               'wrapMode': 1, 'wrapLeft': 4, 'wrapRight': 6})
        expected = ['Before', 'Group title', 'Editable తెలుగు', 'Authored caption', '', 'NameValueAlpha12', 'Nested tail', '', 'After']
        check_export(directory / ('mode-' + str(mode) + '.epub'), expected)
        if mode == 2:
            order = [image, heading, body, rectangle, table, tail, decoration]
            baseline = scribus.epubMixedReadingOrderPreflight(styles, characters)['texts']
            for bad in ([image], [image]*7, ['foreign', heading, body, rectangle, table, tail, decoration],
                        [False, heading, body, rectangle, table, tail, decoration], 'not a list'):
                try:
                    scribus.setEpubGroupReadingOrder(group, bad)
                except (ValueError, TypeError):
                    pass
                else:
                    raise AssertionError(('invalid group order accepted', bad))
                assert scribus.epubMixedReadingOrderPreflight(styles, characters)['texts'] == baseline
            scribus.setEpubGroupReadingOrder(group, order)
            expected = ['Before', 'Authored caption', 'Group title', 'Editable తెలుగు', '', 'NameValueAlpha12', 'Nested tail', '', 'After']
            check_export(directory / 'custom-order.epub', expected)
        native = directory / ('mode-' + str(mode) + '.sla')
        assert scribus.saveDocAs(str(native))
        scribus.closeDoc()
        assert scribus.openDoc(str(native))
        assert scribus.getAnchoredObjectOptions(group)['mode'] == mode
        reopened_options = scribus.getAnchoredObjectOptions(group)
        for key, expected_value in {'xOffset': 24, 'yOffset': 12, 'wrapMode': 1, 'wrapLeft': 4, 'wrapRight': 6}.items():
            assert reopened_options[key] == expected_value, (key, reopened_options)
        check_export(directory / ('reopened-' + str(mode) + '.epub'), expected)
        if mode == 2:
            scribus.setEpubGroupReadingOrder(group, [])
            natural = ['Before', 'Group title', 'Editable తెలుగు', 'Authored caption', '', 'NameValueAlpha12', 'Nested tail', '', 'After']
            check_export(directory / 'natural-restored.epub', natural)
            styled = scribus.exportEpubTextAndImages(str(directory / 'appearance.epub'), *publication, styles, characters, '', True)
            assert styled['status'] == 'exported', styled
            with zipfile.ZipFile(directory / 'appearance.epub') as archive:
                assert b'font-family:' in archive.read('OEBPS/chapter.xhtml')
        if mode == 2:
            proof = os.environ.get('APSCRIBE_EPUB_GROUP_PROOF')
            if proof:
                proof = Path(proof)
                assert proof.is_absolute() and not proof.exists()
                proof.write_bytes((directory / 'reopened-2.epub').read_bytes())
            scribus.closeDoc()
            tree = ET.parse(native)
            tree.getroot().find('Document').insert(0, ET.Element('TableStyle', {'Name': 'Group Header', 'HeaderRows': '1', 'RTL': '1'}))
            table_node = [node for node in tree.iter() if node.get('AutoName') == table]
            assert len(table_node) == 1
            table_node[0].set('TableStyle', 'Group Header')
            header_source = directory / 'group-header.sla'
            tree.write(header_source, encoding='UTF-8', xml_declaration=True)
            assert scribus.openDoc(str(header_source))
            check_export(directory / 'group-header.epub', expected, headers=True)
            header_roundtrip = directory / 'group-header-roundtrip.sla'
            scribus.saveDocAs(str(header_roundtrip))
            scribus.closeDoc()
            assert scribus.openDoc(str(header_roundtrip))
            check_export(directory / 'group-header-reopened.epub', expected, headers=True)
            proof = os.environ.get('APSCRIBE_EPUB_GROUP_HEADER_PROOF')
            if proof:
                proof = Path(proof)
                assert proof.is_absolute() and not proof.exists()
                proof.write_bytes((directory / 'group-header-reopened.epub').read_bytes())
        # Export-only splitting preserves prose before a block-level group.
        scribus.insertText('Inline ', len('Before\n'), story)
        report = scribus.epubMixedReadingOrderPreflight(styles, characters)
        assert report['status'] == 'ready', report
        assert any(i['code'] == 'anchored-block-reflow' for i in report['issues']), report
        mixed = directory / ('mixed-' + str(mode) + '.epub')
        check_export(mixed, ['Before', 'Inline ', *expected[1:]], headers=mode == 2)
        scribus.closeDoc()

print('EPUB_ANCHORED_GROUPS_PASSED', flush=True)
