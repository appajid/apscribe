#!/usr/bin/env python3
"""Resolved EPUB table edges, header/merged semantics and native nonmutation.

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
publication = ('urn:apscribe:table-border-proof', 'Resolved Table Borders', 'en')
output = Path(os.environ['SCRIBUS_TEST_OUTPUT_DIR'])
output.mkdir(parents=True, exist_ok=True)
spans = {(1, 0): (2, 1), (2, 1): (1, 2)}
origins = [(0, 0), (0, 1), (0, 2), (1, 0), (1, 1), (1, 2), (2, 1)]


def snapshot(path):
    assert scribus.saveDocAs(str(path))
    tree = ET.parse(path)
    item = next(node for node in tree.iter() if node.get('AutoName') == table)
    return ET.tostring(item), scribus.getAllText(story), scribus.getAnchoredObjectOptions(anchor)


def check(path, appearance, rtl):
    before = snapshot(path.with_suffix('.before.sla'))
    report = scribus.epubMixedReadingOrderPreflight(preserveTextAppearance=appearance)
    assert report['status'] == 'ready', report
    warnings = [i for i in report['issues'] if i['code'] in ('table-fidelity', 'group-table-fidelity')]
    assert warnings and all(i['severity'] == 'warning' for i in warnings)
    assert all(('shared-edge precedence' in i['detail']) == appearance for i in warnings), warnings
    result = scribus.exportEpubTextAndImages(str(path), *publication, preserveTextAppearance=appearance)
    assert result['status'] == 'exported', result
    with zipfile.ZipFile(path) as archive:
        raw = archive.read('OEBPS/chapter.xhtml')
        main = ET.fromstring(raw).find('.//' + X + 'main')
        grid = main.find(X + 'table')
        assert grid is not None and grid.get('dir') == ('rtl' if rtl else 'ltr')
        assert ('border-collapse: collapse; border-spacing: 0; border: none;' in grid.get('style', '')) == appearance
        cells = [cell for row in grid.findall('.//' + X + 'tr') for cell in row]
        assert len(cells) == len(origins)
        for cell, (r, c) in zip(cells, origins):
            rs, cs = spans.get((r, c), (1, 1))
            assert cell.tag == X + ('th' if r == 0 else 'td')
            assert cell.get('scope') == ('col' if r == 0 else None)
            assert cell.get('rowspan') == (str(rs) if rs > 1 else None)
            assert cell.get('colspan') == (str(cs) if cs > 1 else None)
            assert ''.join(cell.itertext()) == 'Cell %d,%d తెలుగు' % (r, c)
            css = dict(part.strip().split(': ', 1) for part in cell.get('style', '').split(';') if part.strip())
            if appearance:
                expected = {
                    'border-top': 'none' if (r, c) == (0, 1) else '4pt solid #1464b4' if r == 0 else '2pt solid #1464b4',
                    'border-bottom': '3pt dotted #288c50' if r + rs == 3 else '2pt solid #1464b4',
                    'border-left': '5pt solid #b42814' if c == 0 else '1.25pt dashed #b42814',
                    'border-right': '2pt dashed #783ca0' if c + cs == 3 else '1.25pt dashed #b42814'}
                if rtl:
                    expected['border-left'], expected['border-right'] = expected['border-right'], expected['border-left']
                assert {key: value for key, value in css.items() if key.startswith('border-')} == expected, (r, c, css, expected)
                assert css['padding'] == '2pt 3pt 4pt 5pt'
            else:
                assert not css
            assert all(p.tag == X+'p' for p in cell), 'cell text became pixels'
        assert '\ufffc' not in raw.decode('utf-8')
        assert ''.join(main[1].itertext()) == 'Before' and ''.join(main[-1].itertext()) == 'After'
    assert before == snapshot(path.with_suffix('.after.sla')), 'native border/style/text/anchor changed'
    saved = path.read_bytes()
    assert scribus.exportEpubTextAndImages(str(path), *publication, preserveTextAppearance=appearance)['status'] == 'output-exists'
    assert saved == path.read_bytes()


def check_advanced(path, rtl, case, identity):
    before = snapshot(path.with_suffix('.before.sla'))
    report = scribus.epubMixedReadingOrderPreflight(preserveTextAppearance=True)
    assert report['status'] == 'ready', report
    assert any(i['code'] == 'table-border-grid' and i['severity'] == 'warning' for i in report['issues']), report
    pub = ('urn:apscribe:advanced-borders:' + identity, 'Advanced Table Borders ' + identity, 'en')
    result = scribus.exportEpubTextAndImages(str(path), *pub, preserveTextAppearance=True)
    assert result['status'] == 'exported', result
    with zipfile.ZipFile(path) as archive:
        raw = archive.read('OEBPS/chapter.xhtml')
        grid = ET.fromstring(raw).find('.//' + X + 'table')
        assert grid.get('dir') == ('rtl' if rtl else 'ltr')
        assert 'border-collapse: separate' in grid.get('style', '')
        cells = [cell for row in grid.findall('.//' + X + 'tr') for cell in row]
        assert len(cells) == len(origins)
        for cell, (r, c) in zip(cells, origins):
            assert cell.tag == X + ('th' if r == 0 else 'td')
            assert cell.get('scope') == ('col' if r == 0 else None)
            assert ''.join(cell.itertext()) == 'Cell %d,%d తెలుగు' % (r, c)
            assert all(child.tag == X+'div' for child in cell), 'semantic content wrapper or decoration lost'
        decorations = grid.findall('.//' + X+'div[@class="scribus-grid-border"]')
        assert decorations and all(v.get('aria-hidden') == 'true' and 'pointer-events: none' in v.get('style', '') for v in decorations)
        assert not grid.findall('.//' + X+'img') and not grid.findall('.//' + S+'svg')
        styles = {id(v): dict(part.strip().split(': ', 1) for part in v.get('style', '').split(';') if part.strip()) for v in decorations}
        prominent = [v for v in decorations if styles[id(v)]['background-size'].split(', ')[-1] in ('9pt 100%', '100% 9pt')]
        assert len(prominent) == 1, ET.tostring(grid)
        css = styles[id(prominent[0])]
        patterns = {'dash-dot': [36,18,9,18], 'dash-dot-dot': [36,18,9,18,9,18], 'native-custom': [9,9], 'extended-33': [18,9,4.5,9], 'extended-37': [0.9,0.9]}
        if case in patterns:
            stops, position = [], 0
            for index, length in enumerate(patterns[case]):
                colour = ('#288c50' if case == 'dash-dot-dot' else '#1464b4') if index % 2 == 0 else 'transparent'
                stops.append('%s %.12gpt' % (colour, position)); position += length
                stops.append('%s %.12gpt' % (colour, position))
            direction = 'bottom' if css['background-size'] == '9pt 100%' else 'left' if rtl else 'right'
            assert css['background-image'] == 'repeating-linear-gradient(to %s, %s)' % (direction, ', '.join(stops)), css
        if case == 'compound':
            assert css['background-image'] == 'linear-gradient(#b42814, #b42814), linear-gradient(#1464b4, #1464b4)'
            assert css['background-size'] == '2pt 100%, 9pt 100%'
        if case == 'segmented-merge':
            assert prominent[0] in list(cells[origins.index((1, 1))])
            assert css['background-position'] == ('right' if rtl else 'left')+' 0pt top 0pt'
        assert 'properties="svg"' not in archive.read('OEBPS/content.opf').decode('utf-8')
    assert snapshot(path.with_suffix('.after.sla')) == before
    old = path.read_bytes()
    assert scribus.exportEpubTextAndImages(str(path), *pub, preserveTextAppearance=True)['status'] == 'output-exists'
    assert path.read_bytes() == old


def fixture_border(side, pattern, identity):
    # Legacy border setters do not traverse grouped children. Configure only
    # this synthetic fixture through SLA; no general scripting fix is claimed.
    source = directory / (identity + '-mutation.sla')
    assert scribus.saveDocAs(str(source)); scribus.closeDoc()
    tree = ET.parse(source)
    item = next(node for node in tree.iter() if node.get('AutoName') == table)
    cell = next(node for node in item.find('TableData').findall('Cell') if node.get('Row') == '1' and node.get('Column') == '1')
    tag = 'TableBorder' + side
    for old in cell.findall(tag): cell.remove(old)
    border = ET.SubElement(cell, tag, Width=str(max((p[0] for p in pattern), default=0)))
    for width, style, colour in pattern:
        ET.SubElement(border, 'TableBorderLine', Width=str(width), PenStyle=str(style), Color=colour, Shade='100')
    tree.write(source, encoding='UTF-8', xml_declaration=True)
    assert scribus.openDoc(str(source))


with tempfile.TemporaryDirectory(prefix='epub-borders-', dir=output) as generated:
    directory = Path(generated)
    for grouped in (False, True):
        for rtl in (False, True):
            for mode in (0, 1, 2):
                assert scribus.newDocument((595, 842), (20, 20, 20, 20), scribus.PORTRAIT,
                                           1, scribus.UNIT_POINTS, scribus.PAGE_1, 0, 1)
                story = scribus.createText(30, 30, 330, 700, 'Border story')
                scribus.setText('Before\n\nAfter', story)
                table = scribus.createTable(400, 40, 140, 150, 3, 3, 'Bordered table')
                for name, rgb in [('Edge Blue', (20, 100, 180)), ('Edge Red', (180, 40, 20)),
                                  ('Edge Green', (40, 140, 80)), ('Edge Purple', (120, 60, 160)), ('Pale', (255, 243, 205))]:
                    scribus.defineColorRGB(name, *rgb)
                scribus.setTableFillColor('Pale', table)
                scribus.setTableTopBorder([(4, scribus.LINE_SOLID, 'Edge Blue')], table)
                scribus.setTableBottomBorder([(3, scribus.LINE_DOT, 'Edge Green')], table)
                scribus.setTableLeftBorder([(5, scribus.LINE_SOLID, 'Edge Red')], table)
                scribus.setTableRightBorder([(2, scribus.LINE_DASH, 'Edge Purple')], table)
                for r in range(3):
                    for c in range(3):
                        scribus.setCellText(r, c, 'Cell %d,%d తెలుగు' % (r, c), table)
                        for side in ('Top', 'Bottom'):
                            getattr(scribus, 'setCell'+side+'Border')(r, c, [(2, scribus.LINE_SOLID, 'Edge Blue')], table)
                        for side in ('Left', 'Right'):
                            getattr(scribus, 'setCell'+side+'Border')(r, c, [(1.25, scribus.LINE_DASH, 'Edge Red')], table)
                        for side, value in [('Top', 2), ('Right', 3), ('Bottom', 4), ('Left', 5)]:
                            getattr(scribus, 'setCell'+side+'Padding')(r, c, value, table)
                scribus.setCellTopBorder(0, 1, [], table)  # Explicit clear beats table fallback.
                scribus.setCellTopBorder(1, 1, [(5, scribus.LINE_SOLID, 'Edge Purple')], table)  # Header priority wins.
                for (r, c), (rs, cs) in spans.items():
                    scribus.mergeTableCells(r, c, rs, cs, table)
                anchor = table
                if grouped:
                    tail = scribus.createText(400, 250, 140, 30, 'Border group tail')
                    scribus.setText('Group tail', tail)
                    anchor = scribus.groupObjects([table, tail])
                scribus.insertAnchoredObject(anchor, story, len('Before\n'))
                scribus.setAnchoredObjectOptions(anchor, {'mode': mode, 'xOffset': 13, 'yOffset': 7,
                                                         'wrapMode': 1, 'wrapLeft': 3, 'wrapRight': 5})
                prefix = ('group' if grouped else 'table') + '-' + ('rtl' if rtl else 'ltr') + '-' + str(mode)
                source = directory / (prefix + '.sla')
                assert scribus.saveDocAs(str(source))
                scribus.closeDoc()
                tree = ET.parse(source)
                tree.getroot().find('Document').insert(0, ET.Element('TableStyle', {'Name': 'Border Header', 'HeaderRows': '1', 'RTL': str(int(rtl))}))
                item = next(node for node in tree.iter() if node.get('AutoName') == table)
                item.set('TableStyle', 'Border Header'); item.find('TableData').set('Style', 'Border Header')
                tree.write(source, encoding='UTF-8', xml_declaration=True)
                assert scribus.openDoc(str(source))
                check(directory / (prefix + '.epub'), True, rtl)
                check(directory / (prefix + '-plain.epub'), False, rtl)
                reopened = directory / (prefix + '-reopened.sla')
                assert scribus.saveDocAs(str(reopened))
                scribus.closeDoc()
                assert scribus.openDoc(str(reopened))
                options = scribus.getAnchoredObjectOptions(anchor)
                for key, value in {'mode': mode, 'xOffset': 13, 'yOffset': 7, 'wrapMode': 1, 'wrapLeft': 3, 'wrapRight': 5}.items():
                    assert options[key] == value, (key, options)
                final = directory / (prefix + '-final.epub')
                check(final, True, rtl)
                proof_dir = os.environ.get('APSCRIBE_EPUB_TABLE_BORDER_PROOF_DIR')
                if proof_dir:
                    destination = Path(proof_dir) / (prefix + '.epub')
                    assert destination.is_absolute() and destination.parent.is_dir() and not destination.exists()
                    destination.write_bytes(final.read_bytes())
                for case, side, pattern in [
                    ('compound', 'Right', [(9, scribus.LINE_SOLID, 'Edge Blue'), (2, scribus.LINE_SOLID, 'Edge Red')]),
                    ('dash-dot', 'Right', [(9, scribus.LINE_DASHDOT, 'Edge Blue')]),
                    ('dash-dot-dot', 'Right', [(9, scribus.LINE_DASHDOTDOT, 'Edge Green')]),
                    ('native-custom', 'Right', [(9, 6, 'Edge Blue')]),
                    ('extended-33', 'Right', [(9, 33, 'Edge Blue')]),
                    ('extended-37', 'Right', [(9, 37, 'Edge Blue')]),
                    ('segmented-merge', 'Left', [(9, scribus.LINE_SOLID, 'Edge Blue')])]:
                    identity = prefix + '-' + case
                    if grouped or case in ('native-custom', 'extended-33', 'extended-37'): fixture_border(side, pattern, identity)
                    else: getattr(scribus, 'setCell'+side+'Border')(1, 1, pattern, table)
                    check_advanced(directory / (identity + '.epub'), rtl, case, identity)
                    advanced_source = directory / (identity + '.sla')
                    assert scribus.saveDocAs(str(advanced_source))
                    scribus.closeDoc(); assert scribus.openDoc(str(advanced_source))
                    destination = directory / (identity + '-reopened.epub')
                    check_advanced(destination, rtl, case, identity)
                    check(directory / (identity + '-plain.epub'), False, rtl)
                    if proof_dir:
                        retained = Path(proof_dir) / (identity + '.epub')
                        assert not retained.exists(); retained.write_bytes(destination.read_bytes())
                    restored = [(1.25, scribus.LINE_DASH, 'Edge Red')]
                    if grouped: fixture_border(side, restored, identity + '-restored')
                    else: getattr(scribus, 'setCell'+side+'Border')(1, 1, restored, table)
                if not grouped and not rtl and mode == 0:
                    for case, lines in [('zero', [(1, scribus.LINE_SOLID, 'Edge Blue')]),
                                        ('none-colour', [(9, scribus.LINE_SOLID, 'None')]), ('clear', [])]:
                        for side in ('Top', 'Right', 'Bottom', 'Left'):
                            getattr(scribus, 'setTable'+side+'Border')(lines, table)
                            for r, c in origins:
                                getattr(scribus, 'setCell'+side+'Border')(r, c, lines, table)
                        if case == 'zero':
                            # Legacy border Scripter setters prohibit zero widths;
                            # imported/native files can contain them. Exercise the
                            # real loader using this synthetic document only.
                            zero = directory / 'native-zero.sla'
                            assert scribus.saveDocAs(str(zero))
                            scribus.closeDoc()
                            tree = ET.parse(zero)
                            item = next(node for node in tree.iter() if node.get('AutoName') == table)
                            for node in item.find('TableData').iter():
                                if node.tag.startswith('TableBorder'):
                                    node.set('Width', '0')
                            tree.write(zero, encoding='UTF-8', xml_declaration=True)
                            assert scribus.openDoc(str(zero))
                        before = snapshot(directory / (case + '-before.sla'))
                        destination = directory / ('invisible-' + case + '.epub')
                        assert scribus.exportEpubTextAndImages(str(destination), *publication, preserveTextAppearance=True)['status'] == 'exported'
                        with zipfile.ZipFile(destination) as archive:
                            grid = ET.fromstring(archive.read('OEBPS/chapter.xhtml')).find('.//' + X + 'table')
                            cells = [cell for row in grid.findall('.//' + X + 'tr') for cell in row]
                            assert len(cells) == len(origins)
                            for cell in cells:
                                css = dict(part.strip().split(': ', 1) for part in cell.get('style').split(';') if part.strip())
                                assert all(css['border-'+side] == 'none' for side in ('top', 'right', 'bottom', 'left')), css
                        assert snapshot(directory / (case + '-after.sla')) == before
                        if proof_dir:
                            retained = Path(proof_dir) / destination.name
                            assert not retained.exists()
                            retained.write_bytes(destination.read_bytes())
                scribus.closeDoc()

    # Interleaved nonuniform spans follow shared text-sized grid tracks,
    # never guessed print-height percentages.
    for horizontal in (False, True):
        assert scribus.newDocument((595, 842), (20, 20, 20, 20), scribus.PORTRAIT, 1, scribus.UNIT_POINTS, scribus.PAGE_1, 0, 1)
        story = scribus.createText(30, 30, 330, 700, 'Interleaved story')
        scribus.setText('Before\n\nAfter', story)
        rows, columns = (2, 3) if horizontal else (3, 2)
        table = scribus.createTable(400, 40, 140, 150, rows, columns, 'Interleaved table')
        scribus.defineColorRGB('Test Blue', 20, 100, 180)
        scribus.defineColorRGB('Test Red', 180, 40, 20)
        for r in range(rows):
            for c in range(columns):
                scribus.setCellText(r, c, 'Semantic cell %d,%d' % (r, c), table)
                for side in ('Top', 'Right', 'Bottom', 'Left'):
                    getattr(scribus, 'setCell'+side+'Border')(r, c, [(1, scribus.LINE_SOLID, 'Test Blue')], table)
        scribus.mergeTableCells(0, 0, 1 if horizontal else 2, 2 if horizontal else 1, table)
        scribus.mergeTableCells(1, 1, 1 if horizontal else 2, 2 if horizontal else 1, table)
        for r, c, after, width, colour in ((0, 0, True, 2, 'Test Red'), (1, 1, False, 4, 'Test Blue'), (2, 0, True, 6, 'Test Red')):
            row, column = (c, r) if horizontal else (r, c)
            side = ('Bottom' if after else 'Top') if horizontal else ('Right' if after else 'Left')
            getattr(scribus, 'setCell'+side+'Border')(row, column, [(width, scribus.LINE_SOLID, colour)], table)
        anchor = table
        scribus.insertAnchoredObject(anchor, story, len('Before\n'))
        before = snapshot(directory / ('interleaved-%s-before.sla' % horizontal))
        report = scribus.epubMixedReadingOrderPreflight(preserveTextAppearance=True)
        assert report['status'] == 'ready', report
        assert any(i['code'] == 'table-interleaved-border-grid' and i['severity'] == 'warning' for i in report['issues']), report
        destination = directory / ('interleaved-%s.epub' % horizontal)
        assert scribus.exportEpubTextAndImages(str(destination), *publication, preserveTextAppearance=True)['status'] == 'exported'
        with zipfile.ZipFile(destination) as archive:
            main = ET.fromstring(archive.read('OEBPS/chapter.xhtml'))
            assert main.find('.//' + X+'div[@class="scribus-interleaved-grid"]') is not None
            assert main.findall('.//' + X+'div[@class="scribus-grid-border"]') and not main.findall('.//' + X+'img')
        saved = destination.read_bytes()
        assert scribus.exportEpubTextAndImages(str(destination), *publication, preserveTextAppearance=True)['status'] == 'output-exists'
        assert destination.read_bytes() == saved
        assert snapshot(directory / ('interleaved-%s-after.sla' % horizontal)) == before
        plain = directory / ('interleaved-%s-plain.epub' % horizontal)
        assert scribus.exportEpubTextAndImages(str(plain), *publication, preserveTextAppearance=False)['status'] == 'exported'
        with zipfile.ZipFile(plain) as archive: assert b'http://www.w3.org/2000/svg' not in archive.read('OEBPS/chapter.xhtml')
        scribus.closeDoc()

print('EPUB_TABLE_BORDERS_PASSED', flush=True)
