#!/usr/bin/env python3
"""Native semantic table fills/padding/alignment, with opt-out and round trips.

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
publication = ('urn:apscribe:table-appearance', 'Semantic Table Appearance', 'en')
output = Path(os.environ['SCRIBUS_TEST_OUTPUT_DIR'])
output.mkdir(parents=True, exist_ok=True)
texts = [['Name', 'Value'], ['Editable తెలుగు\rSecond line', '12'], ['Merged العربية', '']]
fills = ['#d1e7ff', '#d1e7dd', 'transparent', 'transparent', '#f8d7da']
alignments = ['top', 'middle', 'bottom', 'top', 'middle']


def check(path, appearance):
    def snapshot(suffix):
        # The legacy cell scripting lookup cannot address group descendants.
        # Compare the saved native table subtree instead, including every cell's
        # style, text, dimensions and padding; do not weaken group assertions.
        source = path.with_suffix(suffix + '.sla')
        assert scribus.saveDocAs(str(source))
        tree = ET.parse(source)
        native = next(node for node in tree.iter() if node.get('AutoName') == table)
        return (scribus.getAllText(story), scribus.getAnchoredObjectOptions(anchor), ET.tostring(native))
    before = snapshot('.before')
    report = scribus.epubMixedReadingOrderPreflight(preserveTextAppearance=appearance)
    assert report['status'] == 'ready', report
    warnings = [i for i in report['issues'] if i['code'] in ('table-fidelity', 'group-table-fidelity')]
    assert warnings and all(i['severity'] == 'warning' and 'borders' in i['detail'].lower() for i in warnings), warnings
    assert all(('reader CSS' in i['detail']) == appearance for i in warnings), warnings
    result = scribus.exportEpubTextAndImages(str(path), *publication, preserveTextAppearance=appearance)
    assert result['status'] == 'exported', result
    with zipfile.ZipFile(path) as archive:
        raw = archive.read('OEBPS/chapter.xhtml')
        main = ET.fromstring(raw).find('.//' + X + 'main')
        grid = main.find(X + 'table')
        assert grid is not None and grid.get('dir') == 'rtl'
        assert grid.get('style') == ('background-color: #fff3cd; border-collapse: collapse; border-spacing: 0; border: none;' if appearance else None)
        rows = grid.findall('.//' + X + 'tr')
        assert [len(row) for row in rows] == [2, 2, 1]
        cells = [cell for row in rows for cell in row]
        assert [cell.tag for cell in cells] == [X+'th', X+'th', X+'td', X+'td', X+'td']
        assert all(cell.get('scope') == 'col' for cell in cells[:2])
        assert cells[-1].get('colspan') == '2'
        assert [[''.join(p.itertext()) for p in cell] for cell in cells] == [
            ['Name'], ['Value'], ['Editable తెలుగు', 'Second line'], ['12'], ['Merged العربية']]
        for index, cell in enumerate(cells):
            expected = ('background-color: ' + fills[index] + '; padding: 1.25pt 2.5pt 3.75pt 4pt; vertical-align: '
                        + alignments[index] + ';') if appearance else None
            if appearance:
                actual = cell.get('style')
                assert actual.startswith(expected + ' '), (index, cell.attrib, expected)
                borders = actual[len(expected):].strip().split(';')[:-1]
                assert len(borders) == 4
                assert [b.strip().split(':')[0] for b in borders] == ['border-top', 'border-right', 'border-bottom', 'border-left']
                for border in borders:
                    value = border.split(':', 1)[1].strip()
                    assert value == 'none' or (value.startswith('1pt solid #') and len(value) == len('1pt solid #123456')), value
            else:
                assert cell.get('style') is None
            assert all(p.tag == X+'p' for p in cell), 'cell text became artwork'
        assert '\ufffc' not in raw.decode('utf-8')
        assert ''.join(main[1].itertext()) == 'Before'
        assert ''.join(main[-1].itertext()) == 'After'
    after = snapshot('.after')
    assert before == after, 'export changed native text/anchors/fills'
    saved = path.read_bytes()
    assert scribus.exportEpubTextAndImages(str(path), *publication, preserveTextAppearance=appearance)['status'] == 'output-exists'
    assert saved == path.read_bytes()


with tempfile.TemporaryDirectory(prefix='epub-table-appearance-', dir=output) as generated:
    directory = Path(generated)
    for grouped in (False, True):
        for mode in (0, 1, 2):
            assert scribus.newDocument((595, 842), (20, 20, 20, 20), scribus.PORTRAIT,
                                       1, scribus.UNIT_POINTS, scribus.PAGE_1, 0, 1)
            story = scribus.createText(30, 30, 330, 700, 'Outer table story')
            scribus.setText('Before\n\nAfter', story)
            table = scribus.createTable(400, 40, 140, 120, 3, 2, 'Styled anchored table')
            for name, rgb in [('Table cream', (255, 243, 205)), ('Header blue', (209, 231, 255)),
                              ('Header green', (209, 231, 221)), ('Body pink', (248, 215, 218))]:
                scribus.defineColorRGB(name, *rgb)
            scribus.setTableFillColor('Table cream', table)
            for r in range(3):
                for c in range(2):
                    scribus.setCellText(r, c, texts[r][c], table)
                    scribus.setCellTopPadding(r, c, 1.25, table)
                    scribus.setCellRightPadding(r, c, 2.5, table)
                    scribus.setCellBottomPadding(r, c, 3.75, table)
                    scribus.setCellLeftPadding(r, c, 4, table)
            scribus.setCellFillColor(0, 0, 'Header blue', table)
            scribus.setCellFillColor(0, 1, 'Header green', table)
            scribus.setCellFillColor(2, 0, 'Body pink', table)
            scribus.mergeTableCells(2, 0, 1, 2, table)
            anchor = table
            if grouped:
                tail = scribus.createText(400, 200, 140, 40, 'Group tail')
                scribus.setText('Group tail', tail)
                anchor = scribus.groupObjects([table, tail])
            scribus.insertAnchoredObject(anchor, story, len('Before\n'))
            scribus.setAnchoredObjectOptions(anchor, {'mode': mode, 'xOffset': 13, 'yOffset': 7,
                                                     'wrapMode': 1, 'wrapLeft': 3, 'wrapRight': 5})
            prefix = ('group' if grouped else 'table') + '-' + str(mode)
            source = directory / (prefix + '.sla')
            scribus.saveDocAs(str(source))
            scribus.closeDoc()
            # Configure header/RTL and native alignment in a synthetic SLA only.
            # This also checks named cell-style inheritance, not just local overrides.
            tree = ET.parse(source)
            doc = tree.getroot().find('Document')
            doc.insert(0, ET.Element('TableStyle', {'Name': 'EPUB Styled Table', 'HeaderRows': '1', 'RTL': '1'}))
            doc.insert(0, ET.Element('CellStyle', {'Name': 'EPUB Blue Header', 'FillColor': 'Header blue',
                'FillShade': '100', 'TopPadding': '1.25', 'RightPadding': '2.5', 'BottomPadding': '3.75',
                'LeftPadding': '4', 'VerticalAlignment': '0'}))
            item = next(node for node in tree.iter() if node.get('AutoName') == table)
            item.set('TableStyle', 'EPUB Styled Table')
            data = item.find('TableData')
            assert data is not None
            data.set('Style', 'EPUB Styled Table')
            for cell in data.findall('Cell'):
                r, c = int(cell.get('Row')), int(cell.get('Column'))
                cell.set('VerticalAlignment', str((r * 2 + c) % 3))
                if (r, c) == (0, 0):
                    cell.set('Style', 'EPUB Blue Header')
                    for key in ('FillColor', 'FillShade', 'TopPadding', 'RightPadding', 'BottomPadding', 'LeftPadding', 'VerticalAlignment'):
                        cell.attrib.pop(key, None)
            tree.write(source, encoding='UTF-8', xml_declaration=True)
            assert scribus.openDoc(str(source))
            check(directory / (prefix + '-styled.epub'), True)
            check(directory / (prefix + '-plain.epub'), False)
            reopened = directory / (prefix + '-reopened.sla')
            scribus.saveDocAs(str(reopened))
            scribus.closeDoc()
            assert scribus.openDoc(str(reopened))
            options = scribus.getAnchoredObjectOptions(anchor)
            for key, value in {'mode': mode, 'xOffset': 13, 'yOffset': 7, 'wrapMode': 1, 'wrapLeft': 3, 'wrapRight': 5}.items():
                assert options[key] == value, (key, options)
            final = directory / (prefix + '-reopened.epub')
            check(final, True)
            proof_dir = os.environ.get('APSCRIBE_EPUB_TABLE_APPEARANCE_PROOF_DIR')
            if proof_dir:
                destination = Path(proof_dir) / (prefix + '.epub')
                assert destination.is_absolute() and destination.parent.is_dir() and not destination.exists()
                destination.write_bytes(final.read_bytes())
            scribus.closeDoc()

print('EPUB_TABLE_APPEARANCE_PASSED', flush=True)
