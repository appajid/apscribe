#!/usr/bin/env python3
"""Long whole-side border exports, native anchors and immutable SLA round trips.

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
retained = os.environ.get('APSCRIBE_EPUB_WHOLE_NATIVE_PROOFS')
proofs = Path(retained) if retained else None
if proofs:
    assert proofs.is_absolute() and proofs.is_dir()
output.mkdir(parents=True, exist_ok=True)


def snapshot(path):
    assert scribus.saveDocAs(str(path))
    node = next(n for n in ET.parse(path).iter() if n.get('AutoName') == table)
    assert node.find('TableData') is not None
    return ET.tostring(node), scribus.getAllText(story), scribus.getAnchoredObjectOptions(anchor)


def check(path, appearance):
    before = snapshot(path.with_suffix('.before.sla'))
    report = scribus.epubMixedReadingOrderPreflight(preserveTextAppearance=appearance)
    assert report['status'] == 'ready', report
    capability = [i for i in report['issues'] if i['code'] == 'table-border-grid']
    assert bool(capability) == appearance and all(i['severity'] == 'warning' for i in capability), report
    assert not any(i['code'] == 'table-interleaved-border-grid' for i in report['issues']), 'fixture must exercise whole-side coverage'
    pub = ('urn:apscribe:whole-native:' + identity, 'Whole Native ' + identity, 'en')
    assert scribus.exportEpubTextAndImages(str(path), *pub, preserveTextAppearance=appearance)['status'] == 'exported'
    with zipfile.ZipFile(path) as archive:
        payload = {name: archive.read(name) for name in archive.namelist()}
        package = ET.fromstring(payload['OEBPS/content.opf'])
        for node in package.iter():
            if node.get('property') == 'dcterms:modified':
                node.text = 'NORMALIZED-MODIFICATION-TIME'
        payload['OEBPS/content.opf'] = ET.tostring(package)
        raw = archive.read('OEBPS/chapter.xhtml')
        root = ET.fromstring(raw)
        grid = root.find('.//' + X+'table')
        assert grid is not None and grid.get('dir') == ('rtl' if rtl else 'ltr')
        cells = [cell for tr in grid.findall('.//' + X+'tr') for cell in tr]
        assert len(cells) == len(origins)
        for cell, rc in zip(cells, origins):
            assert ''.join(cell.itertext()) == texts[rc], (identity, rc)
            assert cell.tag == X+('th' if rc[0] == 0 else 'td')
            assert cell.get('scope') == ('col' if rc[0] == 0 else None)
            assert cell.get('rowspan') == ('2' if merged and rc == (1, 0) else None)
            assert cell.get('colspan') == ('2' if wide and rc == (1, 0) else None)
        assert not root.findall('.//' + X+'img') and not root.findall('.//' + X+'script')
        assert b'<svg' not in raw and b'properties="svg"' not in archive.read('OEBPS/content.opf')
        decorations = grid.findall('.//' + X+'div[@class="scribus-grid-border"]')
        css = archive.read('OEBPS/styles.css')
        if appearance:
            assert decorations and grid.get('role') == 'table'
            assert all(n.get('aria-hidden') == 'true' and 'pointer-events: none' in n.get('style', '') for n in decorations)
            styles = '\n'.join(n.get('style', '') for n in decorations)
            assert 'linear-gradient(#ffffff, #ffffff), linear-gradient(#1464b4, #1464b4)' in styles
            assert '#1464b4 20pt, transparent 20pt, transparent 30pt' in styles
            assert 'grid-auto-rows: minmax(1em, auto)' in css.decode()
            assert 'CSS Grid and display: contents' in ''.join(grid.itertext())
            content = grid.findall('.//' + X+'div[@class="scribus-grid-cell-content"]')
            assert len(content) == len(origins) and all('height:' not in c.get('style', '') for c in content)
        else:
            assert not decorations and b'scribus-interleaved-grid' not in css
        text = ''.join(root.itertext())
        assert text.index('Before') < text.index(texts[0, 0]) < text.index('After')
        assert '\ufffc' not in text
    assert snapshot(path.with_suffix('.after.sla')) == before
    saved = path.read_bytes()
    assert scribus.exportEpubTextAndImages(str(path), *pub, preserveTextAppearance=appearance)['status'] == 'output-exists'
    assert path.read_bytes() == saved
    return payload


with tempfile.TemporaryDirectory(prefix='epub-whole-side-', dir=output) as generated:
    directory = Path(generated)
    for layout in ('rows', 'rowspan', 'colspan'):
        merged, wide = layout == 'rowspan', layout == 'colspan'
        for rtl in (False, True):
            for grouped in (False, True):
                for mode in (0, 1, 2):
                    assert scribus.newDocument((595, 842), (20, 20, 20, 20), scribus.PORTRAIT, 1, scribus.UNIT_POINTS, scribus.PAGE_1, 0, 1)
                    story = scribus.createText(30, 30, 330, 700, 'Whole border story')
                    scribus.setText('Before\n\nAfter', story)
                    table = scribus.createTable(400, 40, 140, 150, 3, 2, 'Whole border table')
                    for name, rgb in [('Blue', (20,100,180)), ('Red', (180,40,20)), ('Green', (40,140,80)), ('Pale', (255,243,205))]:
                        scribus.defineColorRGB(name, *rgb)
                    scribus.setTableFillColor('Pale', table)
                    texts = {(r,c): 'Cell %d,%d తెలుగు' % (r,c) for r in range(3) for c in range(2)}
                    texts[1,0] = 'Start tall cell. ' + ' '.join('word%d' % n for n in range(1,201)) + ' End tall cell.'
                    texts[2,1] = 'Last neighbor. ' + ' '.join('neighbor%d' % n for n in range(1,91)) + ' End neighbor.'
                    for (r,c), text in texts.items():
                        scribus.setCellText(r,c,text,table)
                        for side in ('Top','Right','Bottom','Left'):
                            getattr(scribus,'setCell'+side+'Border')(r,c,[(1,scribus.LINE_SOLID,'Blue')],table)
                            getattr(scribus,'setCell'+side+'Padding')(r,c,3,table)
                    if merged:
                        scribus.mergeTableCells(1,0,2,1,table)
                    if wide:
                        scribus.mergeTableCells(1,0,1,2,table)
                    origins = [(r,c) for r in range(3) for c in range(2) if not ((merged and (r,c)==(2,0)) or (wide and (r,c)==(1,1)))]
                    for r,c in origins:
                        if r == 0: scribus.setCellTopBorder(r,c,[(6,scribus.LINE_SOLID,'Blue'),(2,scribus.LINE_SOLID,'White')],table)
                        if c == 0: scribus.setCellLeftBorder(r,c,[(6,scribus.LINE_SOLID,'Blue'),(2,scribus.LINE_SOLID,'White')],table)
                        if c == 1: scribus.setCellRightBorder(r,c,[(2,scribus.LINE_DASHDOT,'Red')],table)
                        if r == 2 or (merged and (r,c)==(1,0)): scribus.setCellBottomBorder(r,c,[(3,scribus.LINE_DOT,'Green')],table)
                    if wide:
                        scribus.setCellRightBorder(1,0,[(2,scribus.LINE_DASHDOT,'Red')],table)
                    else:
                        scribus.setCellLeftBorder(1,1,[(3,scribus.LINE_SOLID,'Red')],table)
                    scribus.setCellLeftBorder(2,1,[(5,scribus.LINE_DASHDOT,'Blue')],table)
                    anchor = table
                    if grouped:
                        tail = scribus.createText(400,250,140,30,'Whole border tail')
                        scribus.setText('Group tail',tail); anchor = scribus.groupObjects([table,tail])
                    scribus.insertAnchoredObject(anchor,story,len('Before\n'))
                    scribus.setAnchoredObjectOptions(anchor,{'mode':mode,'xOffset':13,'yOffset':7,'wrapMode':1})
                    tag = '%s-%s-%s-%d' % (layout,'rtl' if rtl else 'ltr','group' if grouped else 'direct',mode)
                    identity = tag + ('-'+proofs.name if proofs else '')
                    source = directory/(tag+'.sla')
                    assert scribus.saveDocAs(str(source)); scribus.closeDoc()
                    tree = ET.parse(source)
                    tree.getroot().find('Document').insert(0,ET.Element('TableStyle',{'Name':'Whole Header','HeaderRows':'1','RTL':str(int(rtl))}))
                    node = next(n for n in tree.iter() if n.get('AutoName') == table)
                    node.set('TableStyle','Whole Header'); node.find('TableData').set('Style','Whole Header')
                    tree.write(source,encoding='UTF-8',xml_declaration=True)
                    assert scribus.openDoc(str(source))
                    original_payload = check(directory/(tag+'.epub'),True)
                    check(directory/(tag+'-plain.epub'),False)
                    reopened = directory/(tag+'-reopened.sla')
                    assert scribus.saveDocAs(str(reopened)); scribus.closeDoc(); assert scribus.openDoc(str(reopened))
                    final = directory/(tag+'-final.epub')
                    assert check(final,True) == original_payload, (tag, 'reopened EPUB payload changed')
                    if proofs:
                        target = proofs/(tag+'.epub'); assert not target.exists(); target.write_bytes(final.read_bytes())
                        plain = proofs/(tag+'-plain.epub'); assert not plain.exists()
                        plain.write_bytes((directory/(tag+'-plain.epub')).read_bytes())
                    scribus.closeDoc()

print('EPUB_WHOLE_SIDE_BORDERS_PASSED', flush=True)
