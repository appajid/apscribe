#!/usr/bin/env python3
"""Interleaved merged seams through the real native exporter, without mutation.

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
S = '{http://www.w3.org/2000/svg}'
output = Path(os.environ['SCRIBUS_TEST_OUTPUT_DIR'])
retained = os.environ.get('APSCRIBE_EPUB_INTERLEAVED_NATIVE_PROOFS')
proofs = Path(retained) if retained else None
if proofs:
    assert proofs.is_absolute() and proofs.is_dir()
output.mkdir(parents=True, exist_ok=True)


def snapshot(path):
    assert scribus.saveDocAs(str(path))
    tree = ET.parse(path)
    node = next(n for n in tree.iter() if n.get('AutoName') == table)
    assert node.find('TableData') is not None
    return ET.tostring(node), scribus.getAllText(story), scribus.getAnchoredObjectOptions(anchor)


def check(path, appearance, identity):
    before = snapshot(path.with_suffix('.before.sla'))
    report = scribus.epubMixedReadingOrderPreflight(preserveTextAppearance=appearance)
    assert report['status'] == 'ready', report
    warnings = [i for i in report['issues'] if i['code'] == 'table-interleaved-border-grid']
    assert bool(warnings) == appearance, report
    assert all(i['severity'] == 'warning' and 'CSS Grid' in i['detail'] for i in warnings)
    pub = ('urn:apscribe:interleaved:' + identity, 'Interleaved Native ' + identity, 'en')
    result = scribus.exportEpubTextAndImages(str(path), *pub, preserveTextAppearance=appearance)
    assert result['status'] == 'exported', result
    with zipfile.ZipFile(path) as archive:
        raw = archive.read('OEBPS/chapter.xhtml')
        root = ET.fromstring(raw)
        tables = root.findall('.//' + X+'table')
        assert len(tables) == 1
        grid = tables[0]
        assert grid.get('dir') == ('rtl' if rtl else 'ltr')
        cells = [c for tr in grid.findall('.//' + X+'tr') for c in tr if c.tag in (X+'th', X+'td')]
        assert len(cells) == len(origins)
        for cell, (r, c) in zip(cells, origins):
            assert cell.tag == X+('th' if r < headers else 'td')
            assert ''.join(cell.itertext()) == texts[r, c], (identity, r, c, ET.tostring(cell))
            rs, cs = spans.get((r, c), (1, 1))
            assert cell.get('rowspan') == (str(rs) if rs > 1 else None)
            assert cell.get('colspan') == (str(cs) if cs > 1 else None)
            if r < headers:
                assert (cell.get('scope') == 'col') if headers == 1 else bool(cell.get('id'))
            if headers == 2 and r >= headers:
                assert len(cell.get('headers', '').split()) == 2*cs
        wrappers = root.findall('.//' + X+'div[@class="scribus-interleaved-grid"]')
        svgs = grid.findall('.//' + S+'svg')
        if appearance:
            assert len(wrappers) == 1 and wrappers[0].get('dir') == grid.get('dir')
            assert grid.get('role') == 'table'
            assert grid.get('aria-rowcount') == str(rows) and grid.get('aria-colcount') == str(columns)
            assert len(grid.findall('.//' + X+'div[@class="scribus-grid-cell-content"]')) == len(origins)
            decorations = grid.findall('.//' + X+'div[@class="scribus-grid-border"]')
            assert decorations and not svgs
            assert all(d.get('aria-hidden') == 'true' and 'grid-row:' in d.get('style', '') and 'background-image:' in d.get('style', '') for d in decorations)
            styles = [d.get('style', '') for d in decorations]
            for width, color in [('2pt', '#b42814'), ('4pt', '#1464b4'), ('6pt', '#288c50')]:
                assert any(width in style and color in style for style in styles), (identity, width)
            assert any('repeating-linear-gradient' in style and '#1464b4 16pt' in style and 'transparent 24pt' in style and '#1464b4 28pt' in style and 'transparent 36pt' in style for style in styles)
            assert all('height:' not in d.get('style', '') for d in grid.findall('.//' + X+'div[@class="scribus-grid-cell-content"]'))
            css = archive.read('OEBPS/styles.css')
            assert b'grid-auto-rows: minmax(1em, auto)' in css and b'@supports' in css
            assert b'properties="svg"' not in archive.read('OEBPS/content.opf')
        else:
            assert not wrappers and not svgs
            assert b'scribus-interleaved-grid' not in archive.read('OEBPS/styles.css')
        assert not root.findall('.//' + X+'img') and not root.findall('.//' + X+'script')
        assert '\ufffc' not in raw.decode('utf-8')
        text = ''.join(root.itertext())
        assert text.index('Before') < text.index(texts[0, 0]) < text.index('After')
    assert snapshot(path.with_suffix('.after.sla')) == before, 'export mutated native table/story/anchor'
    saved = path.read_bytes()
    assert scribus.exportEpubTextAndImages(str(path), *pub, preserveTextAppearance=appearance)['status'] == 'output-exists'
    assert saved == path.read_bytes()


with tempfile.TemporaryDirectory(prefix='epub-interleaved-', dir=output) as generated:
    directory = Path(generated)
    cases = [(horizontal, rtl, grouped, mode, 1) for horizontal in (False, True)
             for rtl in (False, True) for grouped in (False, True) for mode in (0, 1, 2)]
    cases += [(horizontal, rtl, False, 1, 2) for horizontal in (False, True) for rtl in (False, True)]
    for horizontal, rtl, grouped, mode, headers in cases:
        assert scribus.newDocument((595, 842), (20, 20, 20, 20), scribus.PORTRAIT, 1, scribus.UNIT_POINTS, scribus.PAGE_1, 0, 1)
        story = scribus.createText(30, 30, 330, 700, 'Interleaved story')
        scribus.setText('Before\n\nAfter', story)
        rows, columns = (headers+2, 4) if horizontal else (headers+3, 3)
        table = scribus.createTable(400, 40, 140, 150, rows, columns, 'Interleaved table')
        for name, rgb in [('Blue', (20, 100, 180)), ('Red', (180, 40, 20)), ('Green', (40, 140, 80)), ('Pale', (255, 243, 205))]:
            scribus.defineColorRGB(name, *rgb)
        scribus.setTableFillColor('Pale', table)
        texts = {}
        for r in range(rows):
            for c in range(columns):
                texts[r, c] = 'Cell %d,%d తెలుగు' % (r, c)
                if r >= headers and c == columns-1:
                    texts[r, c] += ' Variable length readable cell text.' * (1+(r % 3)*2)
                scribus.setCellText(r, c, texts[r, c], table)
                for side in ('Top', 'Right', 'Bottom', 'Left'):
                    getattr(scribus, 'setCell'+side+'Border')(r, c, [(1, scribus.LINE_SOLID, 'Blue')], table)
                    getattr(scribus, 'setCell'+side+'Padding')(r, c, 3, table)
        spans = {(headers, 0): (1, 2), (headers+1, 1): (1, 2)} if horizontal else {(headers, 0): (2, 1), (headers+1, 1): (2, 1)}
        covered = set()
        for (r, c), (rs, cs) in spans.items():
            scribus.mergeTableCells(r, c, rs, cs, table)
            covered.update((rr, cc) for rr in range(r, r+rs) for cc in range(c, c+cs) if (rr, cc) != (r, c))
        origins = [(r, c) for r in range(rows) for c in range(columns) if (r, c) not in covered]
        border_cases = [(headers, 0, True, 2, 'Red'), (headers+1, 1, False, 4, 'Blue'),
                        (headers, 2, True, 6, 'Green')] if horizontal else [
                        (headers, 0, True, 2, 'Red'), (headers+1, 1, False, 4, 'Blue'), (headers+2, 0, True, 6, 'Green')]
        for r, c, after, width, colour in border_cases:
            side = ('Bottom' if after else 'Top') if horizontal else ('Right' if after else 'Left')
            getattr(scribus, 'setCell'+side+'Border')(r, c, [(width, scribus.LINE_DASHDOT if width == 4 else scribus.LINE_SOLID, colour)], table)
        anchor = table
        if grouped:
            tail = scribus.createText(400, 250, 140, 30, 'Interleaved tail')
            scribus.setText('Group tail', tail)
            anchor = scribus.groupObjects([table, tail])
        scribus.insertAnchoredObject(anchor, story, len('Before\n'))
        scribus.setAnchoredObjectOptions(anchor, {'mode': mode, 'xOffset': 13, 'yOffset': 7, 'wrapMode': 1})
        identity = '%s-%s-%s-%d-h%d' % ('horizontal' if horizontal else 'vertical', 'rtl' if rtl else 'ltr', 'group' if grouped else 'direct', mode, headers)
        source = directory / (identity+'.sla')
        assert scribus.saveDocAs(str(source)); scribus.closeDoc()
        tree = ET.parse(source)
        doc = tree.getroot().find('Document')
        doc.insert(0, ET.Element('TableStyle', {'Name': 'Interleaved Header', 'HeaderRows': str(headers), 'RTL': str(int(rtl))}))
        node = next(n for n in tree.iter() if n.get('AutoName') == table)
        node.set('TableStyle', 'Interleaved Header'); node.find('TableData').set('Style', 'Interleaved Header')
        tree.write(source, encoding='UTF-8', xml_declaration=True)
        assert scribus.openDoc(str(source))
        name = identity + ('-'+proofs.name if proofs else '')
        check(directory/(identity+'.epub'), True, name)
        check(directory/(identity+'-plain.epub'), False, name+'-plain')
        reopened = directory/(identity+'-reopened.sla')
        assert scribus.saveDocAs(str(reopened)); scribus.closeDoc(); assert scribus.openDoc(str(reopened))
        final = directory/(identity+'-final.epub')
        check(final, True, name)
        if proofs:
            target = proofs/(identity+'.epub')
            assert not target.exists()
            target.write_bytes(final.read_bytes())
        scribus.closeDoc()

print('EPUB_INTERLEAVED_BORDERS_PASSED', flush=True)
