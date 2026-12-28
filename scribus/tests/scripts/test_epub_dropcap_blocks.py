#!/usr/bin/env python3
"""Drop-cap paragraphs split once around semantic image/table/group blocks.

For copyright/licensing information see the repository COPYING file.
"""
import os
from pathlib import Path
import struct
import tempfile
import xml.etree.ElementTree as ET
import zipfile
import zlib
import scribus

X='{http://www.w3.org/1999/xhtml}'
output=Path(os.environ['SCRIBUS_TEST_OUTPUT_DIR']);output.mkdir(parents=True,exist_ok=True)
prefix='Opening తెలుగు Before '
suffix=' After العربية end.'
styles={'Closure Drop Host':0,'Closure Body':0}
characters={'Closure Strong':'strong'}


def snapshot(path):
    assert scribus.saveDocAs(str(path))
    tree=ET.parse(path)
    objects=[ET.tostring(n) for n in tree.iter() if n.tag in ('PageObject','FrameObject')]
    definitions=[ET.tostring(n) for n in tree.iter('ParagraphStyle') if n.get('Name') in styles]
    assert objects and len(definitions)==2
    return objects,definitions


def chunk(kind,data):
    return struct.pack('>I',len(data))+kind+data+struct.pack('>I',zlib.crc32(kind+data)&0xffffffff)


with tempfile.TemporaryDirectory(prefix='epub-dropcap-blocks-',dir=output) as tmp:
    work=Path(tmp)
    picture=work/'blue.png'
    picture.write_bytes(b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',8,8,8,2,0,0,0))+
                        chunk(b'IDAT',zlib.compress((b'\0'+bytes((30,110,200))*8)*8))+chunk(b'IEND',b''))
    for kind in ('image','table','group'):
        for mode in (1,2):
            for rtl in (False,True):
                for spaced in (False,True):
                    name=f'{kind}-mode{mode}-rtl{int(rtl)}-spaced{int(spaced)}'
                    promoted=kind!='image' or mode==1
                    assert scribus.newDocument((595,842),(20,20,20,20),scribus.PORTRAIT,1,scribus.UNIT_POINTS,scribus.PAGE_1,0,1)
                    for style in styles:scribus.createParagraphStyle(style,linespacingmode=1)
                    scribus.createCharStyle('Closure Strong')
                    scribus.defineColorRGB('Closure Shade',225,238,255)
                    story=scribus.createText(40,40,330,600,'Drop-cap host')
                    scribus.setText(prefix+suffix,story);scribus.setParagraphStyle('Closure Drop Host',story)
                    scribus.selectText(0,7,story);scribus.setCharacterStyle('Closure Strong',story);scribus.selectText(0,0,story)
                    if kind=='table':
                        anchor=scribus.createTable(400,100,140,80,1,1,'Anchored table')
                        scribus.setCellText(0,0,'Semantic cell',anchor)
                    else:
                        image=scribus.createImage(400,100,30,30,'Anchored image')
                        scribus.loadImage(str(picture),image);scribus.setEpubImageAltText(image,'Blue square')
                        anchor=image
                        if kind=='group':
                            member=scribus.createText(400,40,140,45,'Group text')
                            scribus.setText('Selectable group words',member);scribus.setParagraphStyle('Closure Body',member)
                            anchor=scribus.groupObjects([member,image])
                    scribus.insertAnchoredObject(anchor,story,len(prefix))
                    scribus.setAnchoredObjectOptions(anchor,{'mode':mode,'xOffset':13,'yOffset':7})
                    source=work/(name+'.sla');assert scribus.saveDocAs(str(source));scribus.closeDoc()
                    tree=ET.parse(source);style=next(n for n in tree.iter('ParagraphStyle') if n.get('Name')=='Closure Drop Host')
                    style.attrib.update(HasDropCap='1',DropCapLines='3',ParagraphEffectOffset='2.5',Direction=str(int(rtl)))
                    if spaced:style.attrib.update(LeftMargin='18',RightMargin='7',FirstIndent='-4',GapBefore='6',GapAfter='3',ParagraphBackgroundColor='Closure Shade',ParagraphBackgroundColorShade='100')
                    tree.write(source,encoding='utf-8',xml_declaration=True)
                    assert scribus.openDoc(str(source))
                    normalized=work/(name+'-normalized.sla');snapshot(normalized)
                    for phase,appearance in (('initial',True),('plain',False),('reopened',True)):
                        if phase=='reopened':
                            scribus.closeDoc();assert scribus.openDoc(str(normalized))
                        before=snapshot(work/(name+'-before.sla'))
                        source_text=scribus.getAllText(story);options=scribus.getAnchoredObjectOptions(anchor)
                        pub=('urn:apscribe:closure-dropcap:'+name,'Drop-cap Block '+name,'en')
                        target=work/(name+'-'+phase+'.epub')
                        result=scribus.exportEpubTextAndImages(str(target),*pub,styles,characters,preserveTextAppearance=appearance)
                        assert result['status']=='exported',result
                        with zipfile.ZipFile(target) as z:
                            chapter=ET.fromstring(z.read('OEBPS/chapter.xhtml'))
                            main=chapter.find('.//'+X+'main')
                            paragraphs=list(main.iter(X+'p'))
                            initials=[p for p in paragraphs if 'scribus-dropcap' in p.get('class','')]
                            assert len(initials)==int(appearance),name
                            if appearance:assert ''.join(initials[0].itertext())==(prefix if promoted else prefix+suffix)
                            source_parts=[p for p in paragraphs if ''.join(p.itertext()) in ((prefix,suffix) if promoted else (prefix+suffix,))]
                            assert len(source_parts)==(2 if promoted else 1)
                            assert all('scribus-dropcap' not in p.get('class','') for p in source_parts if ''.join(p.itertext())==suffix)
                            for p in paragraphs:assert not any(n.tag in (X+'table',X+'figure') for n in p.iter() if n is not p)
                            text=''.join(main.itertext())
                            assert text.index(prefix)<text.index(suffix)
                            assert len(list(main.iter(X+'strong')))==1
                            if kind=='table':assert text.index(prefix)<text.index('Semantic cell')<text.index(suffix)
                            if kind=='group':assert text.index(prefix)<text.index('Selectable group words')<text.index(suffix)
                            if kind!='table':
                                image_node=next(main.iter(X+'img'));assert image_node.get('alt')=='Blue square'
                                assert z.read('OEBPS/'+image_node.get('src'))==picture.read_bytes()
                            if spaced and promoted:
                                boxes=[n for n in main.iter(X+'div') if n.get('class')=='scribus-text-container']
                                assert boxes
                            if rtl:assert source_parts[0].get('dir')=='rtl'
                        assert snapshot(work/(name+'-after.sla'))==before
                        assert scribus.getAllText(story)==source_text and scribus.getAnchoredObjectOptions(anchor)==options
                        previous=target.read_bytes()
                        assert scribus.exportEpubTextAndImages(str(target),*pub,styles,characters,preserveTextAppearance=appearance)['status']=='output-exists'
                        assert target.read_bytes()==previous
                        root=os.environ.get('APSCRIBE_EPUB_DROP_CAP_BLOCK_PROOFS')
                        if root:
                            dest=Path(root)/target.name;assert dest.is_absolute() and dest.parent.is_dir() and not dest.exists();dest.write_bytes(previous)
                    scribus.closeDoc()
print('EPUB_DROP_CAP_BLOCKS_PASSED',flush=True)
