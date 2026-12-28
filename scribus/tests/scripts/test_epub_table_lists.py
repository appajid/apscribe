#!/usr/bin/env python3
"""Semantic cell-local EPUB lists, actual native labels and anchored SLA round trips.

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
styles = {'Cell Body': 0, 'Cell Bullet': 0, 'Cell Number': 0, 'Cell Root': 0}
lines = ['Before list', 'Root bullet', 'Child number', 'Second number', 'Next bullet', 'After list']


def snapshot(path):
    assert scribus.saveDocAs(str(path))
    tree = ET.parse(path)
    objects = [ET.tostring(n) for n in tree.iter() if n.tag in ('PageObject', 'FrameObject')]
    definitions = [ET.tostring(n) for n in tree.iter('ParagraphStyle') if n.get('Name') in styles]
    assert objects and len(definitions) == len(styles)
    return objects, definitions


with tempfile.TemporaryDirectory(prefix='epub-cell-lists-', dir=output) as tmp:
    work = Path(tmp)
    for grouped in (False, True):
        for mode in (0, 1, 2):
            for rtl in (False, True):
                name = f'group{int(grouped)}-mode{mode}-rtl{int(rtl)}'
                assert scribus.newDocument((595,842),(20,20,20,20),scribus.PORTRAIT,1,scribus.UNIT_POINTS,scribus.PAGE_1,0,1)
                for style in styles: scribus.createParagraphStyle(style, linespacingmode=1)
                story = scribus.createText(30,30,320,700,'Outer story')
                scribus.setText('Before\n\nAfter',story)
                table = scribus.createTable(400,40,150,180,2,2,'List table')
                scribus.setCellText(0,0,'Name',table); scribus.setCellText(0,1,'Values',table)
                # Cell text API takes native CR paragraph separators.
                scribus.setCellText(1,0,'\r'.join(lines),table); scribus.setCellText(1,1,'Other cell',table)
                anchor = table
                if grouped:
                    tail = scribus.createText(400,240,120,50,'Group tail')
                    scribus.setText('Selectable group tail',tail)
                    anchor = scribus.groupObjects([table,tail])
                scribus.insertAnchoredObject(anchor,story,len('Before\n'))
                scribus.setAnchoredObjectOptions(anchor,{'mode':mode,'xOffset':13,'yOffset':7})
                source = work/(name+'.sla')
                assert scribus.saveDocAs(str(source));scribus.closeDoc()
                tree = ET.parse(source);document=tree.getroot().find('Document')
                document.insert(0,ET.Element('TableStyle',{'Name':'List table style','HeaderRows':'1','RTL':str(int(rtl))}))
                definitions = {n.get('Name'):n for n in tree.iter('ParagraphStyle')}
                for style in styles:
                    definitions[style].set('Direction',str(int(rtl)))
                definitions['Cell Bullet'].attrib.update(Bullet='1',BulletStr='•',Numeration='0',NumerationLevel='0')
                definitions['Cell Number'].attrib.update(Bullet='0',Numeration='1',NumerationName='<local block>',
                    NumerationFormat='0',NumerationLevel='1',NumerationStart='3',NumerationPrefix='',
                    NumerationSuffix='.',NumerationRestart='0')
                definitions['Cell Root'].attrib.update(definitions['Cell Number'].attrib)
                definitions['Cell Root'].attrib.update(Name='Cell Root',NumerationLevel='0',NumerationStart='1')
                item=next(n for n in tree.iter() if n.get('AutoName')==table)
                item.set('TableStyle','List table style');data=item.find('TableData');data.set('Style','List table style')
                cell=next(n for n in data.findall('Cell') if n.get('Row')=='1' and n.get('Column')=='0')
                paragraphs=[n for n in cell.iter() if n.tag in ('para','trail')]
                assert len(paragraphs)==len(lines),(len(paragraphs),ET.tostring(cell))
                for node,style in zip(paragraphs,['Cell Body','Cell Root','Cell Number','Cell Number','Cell Bullet','Cell Body']):
                    node.set('Parent',style)
                tree.write(source,encoding='utf-8',xml_declaration=True)
                assert scribus.openDoc(str(source));scribus.updateDocument()
                normalized=work/(name+'-normalized.sla')
                original=snapshot(normalized)
                # SLA intentionally omits generated numbering marks. This
                # controlled start=1/3 fixture must regenerate 1./1.3./1.4.; native unit
                # checks separately compare extraction with actual mark strings.
                for reopened in (False,True):
                    if reopened:
                        scribus.closeDoc();assert scribus.openDoc(str(normalized));scribus.updateDocument()
                        original=snapshot(work/(name+'-reopened-baseline.sla'))
                    for appearance in (False,True):
                        pub=('urn:apscribe:cell-lists:'+name,'Cell Lists '+name,'en')
                        target=work/(name+f'-reopened{int(reopened)}-appearance{int(appearance)}.epub')
                        before=snapshot(work/(name+'-before.sla'))
                        report=scribus.epubMixedReadingOrderPreflight(styles,preserveTextAppearance=appearance)
                        assert report['status']=='ready',report
                        assert any(i['code']=='table-list' and i['severity']=='warning' for i in report['issues'])
                        result=scribus.exportEpubTextAndImages(str(target),*pub,styles,preserveTextAppearance=appearance)
                        assert result['status']=='exported',result
                        with zipfile.ZipFile(target) as z:
                            chapter=ET.fromstring(z.read('OEBPS/chapter.xhtml'))
                            tables=list(chapter.iter(X+'table'));assert len(tables)==1
                            rendered=tables[0];assert rendered.get('dir')==('rtl' if rtl else 'ltr')
                            assert len(list(rendered.iter(X+'th')))==2
                            body=list(rendered.iter(X+'td'))[0]
                            labels=[n.text for n in body.iter(X+'bdi')]
                            assert labels==['1.','1.3.','1.4.','•'],labels
                            outer=body.find(X+'ol');assert outer is not None and outer.get('role')=='list'
                            root=outer.find(X+'li');nested=root.find(X+'ol')
                            assert nested is not None and nested.get('role')=='list' and len(nested.findall(X+'li'))==2
                            assert all(line in ''.join(body.itertext()) for line in lines)
                            text=''.join(chapter.itertext());assert 'Before' in text and 'After' in text
                            if grouped:assert 'Selectable group tail' in text
                            assert '\x19' not in text and '\ufffc' not in text
                        assert snapshot(work/(name+'-after.sla'))==before==original
                        old=target.read_bytes()
                        assert scribus.exportEpubTextAndImages(str(target),*pub,styles,preserveTextAppearance=appearance)['status']=='output-exists'
                        assert target.read_bytes()==old
                        root=os.environ.get('APSCRIBE_EPUB_TABLE_LIST_PROOFS')
                        if root:
                            dest=Path(root)/target.name;assert dest.is_absolute() and dest.parent.is_dir() and not dest.exists()
                            dest.write_bytes(old)
                scribus.closeDoc()
print('EPUB_TABLE_LISTS_PASSED',flush=True)
