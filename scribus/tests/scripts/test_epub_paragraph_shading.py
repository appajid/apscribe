#!/usr/bin/env python3
"""Paragraph shading stays semantic across native stories, lists, cells and notes.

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
lines = ['Chapter One', 'Inherited తెలుగు', 'Unshaded body', 'Parent bullet', 'Child bullet',
         'Sibling bullet', 'العربية 123', '', '', 'Chapter Two', 'End paragraph']
names = ['Shading Heading', 'Shading Inherited', 'Shading Normal', 'Shading Parent', 'Shading Child',
         'Shading Sibling', 'Shading RTL', 'Shading Empty', 'Shading Normal', 'Shading Second', 'Shading End']
styles = {name: 1 if name in ('Shading Heading', 'Shading Second') else 0
          for name in ['Shading Base'] + sorted((set(names) | {'Shading Cell'}) - {'Shading Base'})}


def paragraphs(node):
    return [n for n in node.iter() if n.tag in ('para', 'trail')]


def apply_parents(node, parents):
    found = paragraphs(node)
    assert len(found) == len(parents), (len(found), parents, ET.tostring(node)[:250])
    for p, parent in zip(found, parents):
        p.set('Parent', parent)
        p.attrib.pop('ParagraphBackgroundColor', None)
        p.attrib.pop('ParagraphBackgroundColorShade', None)


def snapshot(path):
    assert scribus.saveDocAs(str(path))
    tree = ET.parse(path)
    definitions = [ET.tostring(n) for n in tree.iter('ParagraphStyle')]
    content = [ET.tostring(n) for n in tree.iter() if n.get('AutoName') in tracked]
    return definitions, content


def pages(path):
    with zipfile.ZipFile(path) as archive:
        data = {name: archive.read(name) for name in archive.namelist()
                if name.startswith('OEBPS/') and name.endswith('.xhtml') and name != 'OEBPS/nav.xhtml'}
        assert all('\ufffc' not in raw.decode('utf-8') for raw in data.values())
        return {name: ET.fromstring(raw) for name, raw in data.items()}


def color(node):
    return dict(p.strip().split(':', 1) for p in node.get('style', '').split(';') if p.strip()).get('background-color', '').strip()


def check(path, appearance):
    before = snapshot(path.with_suffix('.before.sla'))
    report = scribus.epubMixedReadingOrderPreflight(styles, preserveTextAppearance=appearance)
    assert report['status'] == 'ready', report
    findings = [i for i in report['issues'] if i['code'] == 'paragraph-shading']
    assert findings and all(i['severity'] == 'warning' for i in findings)
    assert all(('reader CSS' in i['detail']) == appearance for i in findings)
    result = scribus.exportEpubTextAndImages(str(path), *publication, styles, preserveTextAppearance=appearance)
    assert result['status'] == 'exported', result
    documents = pages(path)
    nodes = [n for page in documents.values() for n in page.iter()]
    assert len([n for n in nodes if n.tag == X+'h1' and ''.join(n.itertext()) in ('Chapter One', 'Chapter Two')]) == 2
    assert len([name for name in documents if name.rsplit('/', 1)[-1].startswith('chapter')]) >= 2
    expected = {'Chapter One': '#d1e7ff', 'Inherited తెలుగు': '#d1e7ff', 'Unshaded body': '',
                'العربية 123': '#fff3cd', 'Chapter Two': '#f8d7da', 'End paragraph': '#d1e7dd',
                'Cell shaded': '#d1e7dd', 'Cell plain': ''}
    for text, background in expected.items():
        found = [n for n in nodes if n.tag in (X+'p', X+'h1') and ''.join(n.itertext()) == text]
        assert len(found) == 1, (text, len(found))
        assert color(found[0]) == (background if appearance else ''), (text, found[0].attrib)
    rtl = next(n for n in nodes if n.tag == X+'p' and ''.join(n.itertext()) == 'العربية 123')
    assert rtl.get('dir') == 'rtl'
    parent = next(n for n in nodes if n.tag == X+'li' and n.find(X+'ul') is not None)
    child = parent.find(X+'ul/'+X+'li')
    assert ''.join(child.itertext()) == 'Child bullet'
    assert not color(child) and not color(parent), 'background leaked to a nested list subtree'
    if appearance:
        assert 'list-style-position: outside;' in parent.get('style', '')
        wrapper = parent.find(X+'div[@class="scribus-list-paragraph"]')
        assert wrapper is not None and ''.join(wrapper.itertext()) == 'Parent bullet'
        assert color(wrapper) == '#d1e7ff' and wrapper.find(X+'ul') is None
        sibling = next(n for n in nodes if n.tag == X+'div' and ''.join(n.itertext()) == 'Sibling bullet')
        assert color(sibling) == '#f8d7da'
        blanks = [n for n in nodes if n.tag == X+'p' and not ''.join(n.itertext()) and color(n) == '#eeeeee']
        assert len(blanks) == 1 and 'min-height: 1em;' in blanks[0].get('style')
    else:
        assert not any(n.get('class') == 'scribus-list-paragraph' for n in nodes)
        assert not any(color(n) for n in nodes), 'appearance-off retained shading'
    table = next(n for n in nodes if n.tag == X+'table')
    assert len(table.findall('.//'+X+'th')) == 1 and table.find('.//'+X+'th').get('scope') == 'col'
    assert snapshot(path.with_suffix('.after.sla')) == before, 'export changed native text, styles or objects'
    saved = path.read_bytes()
    assert scribus.exportEpubTextAndImages(str(path), *publication, styles, preserveTextAppearance=appearance)['status'] == 'output-exists'
    assert saved == path.read_bytes()


def retain(source, name):
    destination_dir = os.environ.get('APSCRIBE_EPUB_SHADING_PROOF_DIR')
    if destination_dir:
        destination = Path(destination_dir) / name
        assert destination.is_absolute() and destination.parent.is_dir() and not destination.exists()
        destination.write_bytes(source.read_bytes())


with tempfile.TemporaryDirectory(prefix='epub-shading-', dir=output) as generated:
    directory = Path(generated)
    for context in ('standalone', 'linked', 'grouped', 'anchored-group'):
        publication = ('urn:apscribe:shading:'+context, 'Paragraph Shading — '+context, 'en')
        assert scribus.newDocument((595, 842), (20, 20, 20, 20), scribus.PORTRAIT,
                                   1, scribus.UNIT_POINTS, scribus.PAGE_1, 0, 1)
        for name in styles:
            scribus.createParagraphStyle(name, linespacingmode=1)
        for name, rgb in [('Blue', (209, 231, 255)), ('Pink', (248, 215, 218)), ('Cream', (255, 243, 205)),
                          ('Green', (209, 231, 221)), ('Gray', (238, 238, 238))]:
            scribus.defineColorRGB('Shading '+name, *rgb)
        story = scribus.createText(40, 40, 330, 650, 'Shading story')
        scribus.setText('\n'.join(lines), story)
        table = scribus.createTable(400, 40, 140, 90, 1, 1, 'Shading table')
        scribus.setCellText(0, 0, 'Cell shaded\rCell plain', table)
        position = len('\n'.join(lines[:8])+'\n')
        scribus.insertAnchoredObject(table, story, position)
        tracked = {story, table}
        if context == 'linked':
            continuation = scribus.createText(40, 710, 330, 100, 'Shading continuation')
            scribus.linkTextFrames(story, continuation); tracked.add(continuation)
        if context in ('grouped', 'anchored-group'):
            tail = scribus.createText(400, 180, 140, 40, 'Shading group tail')
            scribus.setText('Unshaded group tail', tail); tracked.add(tail)
            group = scribus.groupObjects([story, tail]); tracked.add(group)
            if context == 'anchored-group':
                outer = scribus.createText(20, 20, 500, 760, 'Outer shading story')
                scribus.setText('Before\n\nAfter', outer)
                scribus.insertAnchoredObject(group, outer, len('Before\n'))
                scribus.setAnchoredObjectOptions(group, {'mode': 2, 'xOffset': 13, 'yOffset': 7, 'wrapMode': 1})
                tracked.add(outer)
        source = directory / (context + '.sla')
        assert scribus.saveDocAs(str(source)); scribus.closeDoc()
        tree = ET.parse(source)
        definitions = {n.get('Name'): n for n in tree.iter('ParagraphStyle')}
        for name, fill in [('Shading Base', 'Blue'), ('Shading Heading', 'Blue'), ('Shading Parent', 'Blue'),
                           ('Shading Sibling', 'Pink'), ('Shading RTL', 'Cream'), ('Shading Empty', 'Gray'),
                           ('Shading Second', 'Pink'), ('Shading End', 'Green'), ('Shading Cell', 'Green')]:
            definitions[name].set('ParagraphBackgroundColor', 'Shading '+fill)
            definitions[name].set('ParagraphBackgroundColorShade', '100')
        definitions['Shading Inherited'].set('Parent', 'Shading Base')
        definitions['Shading Inherited'].attrib.pop('ParagraphBackgroundColor', None)
        definitions['Shading Inherited'].attrib.pop('ParagraphBackgroundColorShade', None)
        for name, level in [('Shading Parent', 0), ('Shading Child', 1), ('Shading Sibling', 0)]:
            definitions[name].set('Bullet', '1'); definitions[name].set('BulletStr', '•'); definitions[name].set('NumerationLevel', str(level))
        definitions['Shading RTL'].set('Direction', '1')
        owner = next(n for n in tree.iter() if n.get('AutoName') == story)
        apply_parents(owner, names)
        item = next(n for n in tree.iter() if n.get('AutoName') == table)
        apply_parents(item.find('TableData').find('Cell'), ['Shading Cell', 'Shading Normal'])
        tree.getroot().find('Document').insert(0, ET.Element('TableStyle', {'Name': 'Shading Header', 'HeaderRows': '1'}))
        item.set('TableStyle', 'Shading Header'); item.find('TableData').set('Style', 'Shading Header')
        tree.write(source, encoding='UTF-8', xml_declaration=True)
        assert scribus.openDoc(str(source))
        check(directory / (context+'-first.epub'), True)
        check(directory / (context+'-plain.epub'), False)
        reopened = directory / (context+'-reopened.sla')
        assert scribus.saveDocAs(str(reopened)); scribus.closeDoc(); assert scribus.openDoc(str(reopened))
        final = directory / (context+'.epub'); check(final, True); retain(final, context+'.epub')
        scribus.closeDoc()
    # A real native note fixture, produced by the existing app-level test.
    assert scribus.openDoc(os.environ['APSCRIBE_EPUB_NOTE_SOURCE'])
    note_publication = ('urn:apscribe:shading:notes', 'Paragraph Shading — notes', 'en')
    for appearance in (False, True):
        destination = directory / ('notes-'+str(appearance)+'.epub')
        result = scribus.exportEpubTextAndImages(str(destination), *note_publication, preserveTextAppearance=appearance)
        assert result['status'] == 'exported', result
        nodes = [n for page in pages(destination).values() for n in page.iter()]
        call_ids = {n.get('id') for n in nodes if n.get('role') == 'doc-noteref'}
        returns = [n for n in nodes if n.get('role') == 'doc-backlink']
        assert len(call_ids) == len(returns) == 3
        assert all(n.get('href').split('#')[-1] in call_ids for n in returns)
        shaded = [n for n in nodes if n.tag == X+'p' and color(n) == '#d1e7ff']
        assert len(shaded) == (4 if appearance else 0), len(shaded)
        if appearance:
            assert any('Nested bullet' in ''.join(n.itertext()) for n in shaded)
            retain(destination, 'notes.epub')
    scribus.closeDoc()
    # Invalid selected native shading must block the whole publication, not
    # disappear or rewrite the style. Off explicitly omits it and stays usable.
    # The SLA loader repairs unknown colour names; in-memory missing colours
    # are covered by epubParagraphShading's native validation rows instead.
    for case, name, attribute, value in [('shade', 'Shading Base', 'ParagraphBackgroundColorShade', '101'),
                                        ('promoted', 'Shading Normal', 'ParagraphBackgroundColor', 'Shading Blue')]:
        tree = ET.parse(directory / 'standalone.sla')
        definition = next(n for n in tree.iter('ParagraphStyle') if n.get('Name') == name)
        definition.set(attribute, value)
        source = directory / (case+'-invalid.sla'); tree.write(source, encoding='UTF-8', xml_declaration=True)
        assert scribus.openDoc(str(source))
        tracked = {'Shading story', 'Shading table'}
        before = snapshot(directory / (case+'-before.sla'))
        report = scribus.epubMixedReadingOrderPreflight(styles, preserveTextAppearance=True)
        if case == 'promoted':
            assert report['status'] == 'ready', report
            destination = directory / 'promoted-shading.epub'
            assert scribus.exportEpubTextAndImages(str(destination), *publication, styles, preserveTextAppearance=True)['status'] == 'exported'
            nodes = [n for page in pages(destination).values() for n in page.iter()]
            boxes = [n for n in nodes if n.get('class') == 'scribus-text-container' and color(n) == '#d1e7ff']
            assert any(any(child.tag == X+'table' for child in box.iter()) for box in boxes), 'promoted table lost outer paragraph shading'
            assert before == snapshot(directory / (case+'-after.sla'))
            scribus.closeDoc()
            continue
        assert report['status'] == 'unsupported-content', (case, report)
        assert any(i['severity'] == 'error' and ('shading' in i['detail'] or 'background' in i['detail']) for i in report['issues']), report
        destination = directory / (case+'-must-not-exist.epub')
        assert scribus.exportEpubTextAndImages(str(destination), *publication, styles, preserveTextAppearance=True)['status'] != 'exported'
        assert not destination.exists()
        assert scribus.epubMixedReadingOrderPreflight(styles, preserveTextAppearance=False)['status'] == 'ready'
        assert before == snapshot(directory / (case+'-after.sla'))
        scribus.closeDoc()

print('EPUB_PARAGRAPH_SHADING_PASSED', flush=True)
