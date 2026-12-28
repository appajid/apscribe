#!/usr/bin/env python3
"""Native drop caps stay readable text in reflowable EPUB.

For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program.
"""
import os
import struct
import zlib
from pathlib import Path
import tempfile
import xml.etree.ElementTree as ET
import zipfile
import scribus

X = '{http://www.w3.org/1999/xhtml}'
output = Path(os.environ['SCRIBUS_TEST_OUTPUT_DIR'])
output.mkdir(parents=True, exist_ok=True)
prose = 'Readers can resize this text. The initial must not overlap the next paragraph. ' * 7
lines = ['Opening chapter', 'A beginning. '+prose, 'E\u0301 combining text. '+prose,
         'క్షి శ్రీ తెలుగు కీ క్రై కౌ '+prose, 'العربية 123 (ABC) '+prose,
         '“Quoted opening.” '+prose, '', 'After the initials.', '', 'Second chapter', 'End of proof.']
names = ['DC Heading', 'DC Body', 'DC Combining', 'DC Telugu', 'DC Arabic', 'DC Quote',
         'DC Blank', 'DC Plain', 'DC Plain', 'DC Heading', 'DC Plain']
mapping = {name: 1 if name == 'DC Heading' else 0 for name in sorted(set(names) | {'DC Base', 'DC Cell'})}


def pars(node):
    return [n for n in node.iter() if n.tag in ('para', 'trail')]


def snapshot(path):
    assert scribus.saveDocAs(str(path))
    tree = ET.parse(path)
    selected = [n for n in tree.iter() if n.get('AutoName') in tracked]
    assert selected, 'No native source objects captured'
    if inline_images:
        assert len([n for n in selected if n.tag in ('PageObject', 'FrameObject') and n.get('ItemType') == '2']) == 3
    return ([ET.tostring(n) for n in tree.iter('ParagraphStyle')], [ET.tostring(n) for n in selected])


def read(path):
    with zipfile.ZipFile(path) as archive:
        css = archive.read('OEBPS/styles.css').decode()
        docs = [ET.fromstring(archive.read(name)) for name in archive.namelist()
                if name.startswith('OEBPS/') and name.endswith('.xhtml') and name != 'OEBPS/nav.xhtml']
        return css, [n for doc in docs for n in doc.iter()]


def check(path, selected):
    before = snapshot(path.with_suffix('.before.sla'))
    report = scribus.epubMixedReadingOrderPreflight(mapping, preserveTextAppearance=selected)
    assert report['status'] == 'ready', report
    warnings = [i for i in report['issues'] if i['code'] == 'drop-cap']
    assert warnings and all(i['severity'] == 'warning' for i in warnings)
    assert all(('opening typographic-unit box' in i['detail']) == selected for i in warnings)
    result = scribus.exportEpubTextAndImages(str(path), *publication, mapping, preserveTextAppearance=selected)
    assert result['status'] == 'exported', result
    css, nodes = read(path)
    assert len([n for n in nodes if n.tag == X+'img']) == (3 if inline_images else 0)
    assert '::first-letter' not in css
    assert any(n.get('class') == 'scribus-dropcap-initial' for n in nodes) == selected
    for text in lines[:8]:
        kind = X+'h1' if text == lines[0] else X+'p'
        matches = [n for n in nodes if n.tag == kind and ''.join(n.itertext()) == text]
        assert len(matches) == 1, (text[:30], len(matches))
        assert ('scribus-dropcap' in matches[0].get('class', '')) == (selected and text != lines[7])
        if selected and text == lines[1]:
            assert 'dc-3-2_500000' in matches[0].get('class', ''), matches[0].attrib
        if selected and text and text != lines[7]:
            initials = [n for n in matches[0].iter() if n.get('class') == 'scribus-dropcap-initial']
            assert len(initials) == 1
            expected = ['O', 'A', 'E\u0301', 'క్షి', 'العربية', '“Q'][lines.index(text)]
            assert ''.join(initials[0].itertext()) == expected
    arabic = next(n for n in nodes if n.tag == X+'p' and ''.join(n.itertext()) == lines[4])
    assert arabic.get('dir') == 'rtl'
    cell = next(n for n in nodes if n.tag == X+'p' and ''.join(n.itertext()) == 'Cell initial stays semantic.')
    assert ('scribus-dropcap' in cell.get('class', '')) == selected
    table = next(n for n in nodes if n.tag == X+'table')
    assert (table.get('class') == 'scribus-dropcap-table') == selected
    assert ('width: 100%; table-layout: fixed;' in table.get('style', '')) == selected
    if selected:
        assert '[dir=rtl] .scribus-dropcap-initial { float: right;' in css and 'clear: both;' in css
        assert 'margin-right: 2.500000pt;' in css
        assert '-webkit-initial-letter: 3; initial-letter: 3;' in css
    assert snapshot(path.with_suffix('.after.sla')) == before, 'export mutated native source'
    data = path.read_bytes()
    assert scribus.exportEpubTextAndImages(str(path), *publication, mapping, preserveTextAppearance=selected)['status'] == 'output-exists'
    assert data == path.read_bytes()


def retain(path, name):
    proof = os.environ.get('APSCRIBE_EPUB_DROP_CAP_PROOF_DIR')
    if proof:
        dest = Path(proof) / name
        assert dest.is_absolute() and dest.parent.is_dir() and not dest.exists()
        dest.write_bytes(path.read_bytes())


with tempfile.TemporaryDirectory(prefix='epub-dropcaps-', dir=output) as tmp:
    directory = Path(tmp)
    def chunk(kind, data):
        return struct.pack('>I', len(data)) + kind + data + struct.pack('>I', zlib.crc32(kind+data) & 0xffffffff)
    picture = directory / 'inline.png'
    picture.write_bytes(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', 8, 8, 8, 2, 0, 0, 0))
                        + chunk(b'IDAT', zlib.compress((b'\0'+bytes((30,110,200))*8)*8)) + chunk(b'IEND', b''))
    for context in ('standalone', 'linked', 'grouped', 'anchored-group',
                    'inline-standalone', 'inline-linked', 'inline-grouped', 'inline-anchored-group'):
        inline_images = context.startswith('inline-')
        layout = context.removeprefix('inline-')
        publication = ('urn:apscribe:dropcaps:'+context, 'Drop Cap QA — '+context, 'en')
        assert scribus.newDocument((595, 842), (20, 20, 20, 20), scribus.PORTRAIT, 1, scribus.UNIT_POINTS, scribus.PAGE_1, 0, 1)
        for name in ['DC Base'] + sorted(set(mapping)-{'DC Base'}):
            scribus.createParagraphStyle(name, linespacingmode=1)
        story = scribus.createText(40, 40, 330, 650, 'Drop-cap story')
        scribus.setText('\n'.join(lines), story)
        table = scribus.createTable(400, 40, 140, 100, 1, 1, 'Drop-cap table')
        scribus.setCellText(0, 0, 'Cell initial stays semantic.', table)
        scribus.insertAnchoredObject(table, story, len('\n'.join(lines[:8])+'\n'))
        tracked = {story, table}
        if inline_images:
            offsets = [len('\n'.join(lines[:4])+'\n')+len('العربية '), len(lines[0]+'\nA beginning. '), len('Opening ')]
            for number, offset in enumerate(offsets):
                image = scribus.createImage(400, 300+number*30, 20, 20, 'Inline drop-cap image '+str(number))
                scribus.loadImage(str(picture), image)
                scribus.setEpubImageAltText(image, 'Blue inline square '+str(number))
                scribus.insertAnchoredObject(image, story, offset)
                scribus.setAnchoredObjectOptions(image, {'mode': 0})
                tracked.add(image)
        if layout == 'linked':
            tail = scribus.createText(40, 720, 330, 90, 'Continuation')
            scribus.linkTextFrames(story, tail); tracked.add(tail)
        if layout in ('grouped', 'anchored-group'):
            tail = scribus.createText(400, 180, 140, 60, 'Group tail')
            scribus.setText('Unstyled group tail.', tail); tracked.add(tail)
            group = scribus.groupObjects([story, tail]); tracked.add(group)
            if layout == 'anchored-group':
                outer = scribus.createText(20, 20, 500, 760, 'Outer story')
                scribus.setText('Before\n\nAfter', outer)
                scribus.insertAnchoredObject(group, outer, len('Before\n'))
                scribus.setAnchoredObjectOptions(group, {'mode': 2, 'xOffset': 13, 'yOffset': 7, 'wrapMode': 1})
                tracked.add(outer)
        source = directory / (context+'.sla')
        assert scribus.saveDocAs(str(source)); scribus.closeDoc()
        tree = ET.parse(source)
        definitions = {n.get('Name'): n for n in tree.iter('ParagraphStyle')}
        for name in ('DC Base', 'DC Heading', 'DC Combining', 'DC Telugu', 'DC Arabic', 'DC Quote', 'DC Blank', 'DC Cell'):
            definitions[name].set('HasDropCap', '1')
            definitions[name].set('DropCapLines', '2' if name == 'DC Heading' else '3')
            definitions[name].set('ParagraphEffectOffset', '2.5')
        definitions['DC Body'].set('Parent', 'DC Base')
        for attr in ('HasDropCap', 'DropCapLines', 'ParagraphEffectOffset'):
            definitions['DC Body'].attrib.pop(attr, None)
        definitions['DC Arabic'].set('Direction', '1')
        owner = next(n for n in tree.iter() if n.get('AutoName') == story)
        assert len(pars(owner)) == len(names)
        for node, name in zip(pars(owner), names): node.set('Parent', name)
        item = next(n for n in tree.iter() if n.get('AutoName') == table)
        for node in pars(item.find('TableData').find('Cell')): node.set('Parent', 'DC Cell')
        tree.write(source, encoding='UTF-8', xml_declaration=True)
        assert scribus.openDoc(str(source))
        first = directory / (context+'-first.epub'); check(first, True); retain(first, context+'-first.epub')
        plain = directory / (context+'-plain.epub'); check(plain, False); retain(plain, context+'-plain.epub')
        reopened = directory / (context+'-reopened.sla')
        assert scribus.saveDocAs(str(reopened)); scribus.closeDoc(); assert scribus.openDoc(str(reopened))
        final = directory / (context+'.epub'); check(final, True); retain(final, context+'.epub')
        scribus.closeDoc()
    assert scribus.openDoc(os.environ['APSCRIBE_EPUB_NOTE_SOURCE'])
    for selected in (False, True):
        path = directory / ('notes-'+str(selected)+'.epub')
        result = scribus.exportEpubTextAndImages(str(path), 'urn:apscribe:dropcaps:notes', 'Drop Cap QA — notes', 'en', preserveTextAppearance=selected)
        assert result['status'] == 'exported', result
        css, nodes = read(path)
        initials = [n for n in nodes if n.tag == X+'p' and 'scribus-dropcap' in n.get('class', '')]
        assert len(initials) == (2 if selected else 0), len(initials)
        assert all('Second paragraph' in ''.join(n.itertext()) for n in initials)
        calls = {n.get('id') for n in nodes if n.get('role') == 'doc-noteref'}
        backs = [n for n in nodes if n.get('role') == 'doc-backlink']
        assert len(calls) == len(backs) == 3
        assert all(n.get('href').split('#')[-1] in calls for n in backs)
        if selected: retain(path, 'notes.epub')
    scribus.closeDoc()
    inline_images = False
    for case, name, attr, value in [('lines', 'DC Base', 'DropCapLines', '100'),
                                    ('gap', 'DC Base', 'ParagraphEffectOffset', '-1'),
                                    ('object', 'DC Plain', 'HasDropCap', '1')]:
        tree = ET.parse(directory / 'standalone.sla')
        node = next(n for n in tree.iter('ParagraphStyle') if n.get('Name') == name)
        node.set(attr, value)
        path = directory / (case+'.sla'); tree.write(path, encoding='UTF-8', xml_declaration=True)
        assert scribus.openDoc(str(path))
        tracked = {'Drop-cap story', 'Drop-cap table'}
        before = snapshot(directory / (case+'-before.sla'))
        report = scribus.epubMixedReadingOrderPreflight(mapping, preserveTextAppearance=True)
        assert report['status'] == 'unsupported-content', (case, report)
        assert any(i['severity'] == 'error' and 'Drop caps' in i['detail'] for i in report['issues']), report
        target = directory / (case+'-must-not-exist.epub')
        assert scribus.exportEpubTextAndImages(str(target), *publication, mapping, preserveTextAppearance=True)['status'] != 'exported'
        assert not target.exists()
        assert scribus.epubMixedReadingOrderPreflight(mapping, preserveTextAppearance=False)['status'] == 'ready'
        assert snapshot(directory / (case+'-after.sla')) == before
        scribus.closeDoc()
print('EPUB_DROP_CAPS_PASSED', flush=True)
