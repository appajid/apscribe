#!/usr/bin/env python3
"""Native JPEG EXIF orientation in EPUB page/anchor/group conversion and SLA.

For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program.
"""
import base64
import os
from pathlib import Path
import struct
import tempfile
import xml.etree.ElementTree as ET
import zipfile
import zlib
import scribus

X = '{http://www.w3.org/1999/xhtml}'
# Test-owned 24x16 RGB gradient, JPEG quality 100. No external files/codecs or
# optional Python packages needed to create the EXIF fixtures.
JPEG = base64.b64decode('/9j/4AAQSkZJRgABAQEAYABgAAD/2wBDAAEBAQEBAQEBAQEBAQEBAQEBAQEBAQEBAQEBAQEBAQEBAQEBAQEBAQEBAQEBAQEBAQEBAQEBAQEBAQEBAQEBAQH/2wBDAQEBAQEBAQEBAQEBAQEBAQEBAQEBAQEBAQEBAQEBAQEBAQEBAQEBAQEBAQEBAQEBAQEBAQEBAQEBAQEBAQEBAQH/wAARCAAQABgDAREAAhEBAxEB/8QAHwAAAQUBAQEBAQEAAAAAAAAAAAECAwQFBgcICQoL/8QAtRAAAgEDAwIEAwUFBAQAAAF9AQIDAAQRBRIhMUEGE1FhByJxFDKBkaEII0KxwRVS0fAkM2JyggkKFhcYGRolJicoKSo0NTY3ODk6Q0RFRkdISUpTVFVWV1hZWmNkZWZnaGlqc3R1dnd4eXqDhIWGh4iJipKTlJWWl5iZmqKjpKWmp6ipqrKztLW2t7i5usLDxMXGx8jJytLT1NXW19jZ2uHi4+Tl5ufo6erx8vP09fb3+Pn6/8QAHwEAAwEBAQEBAQEBAQAAAAAAAAECAwQFBgcICQoL/8QAtREAAgECBAQDBAcFBAQAAQJ3AAECAxEEBSExBhJBUQdhcRMiMoEIFEKRobHBCSMzUvAVYnLRChYkNOEl8RcYGRomJygpKjU2Nzg5OkNERUZHSElKU1RVVldYWVpjZGVmZ2hpanN0dXZ3eHl6goOEhYaHiImKkpOUlZaXmJmaoqOkpaanqKmqsrO0tba3uLm6wsPExcbHyMnK0tPU1dbX2Nna4uPk5ebn6Onq8vP09fb3+Pn6/9oADAMBAAIRAxEAPwD+UbwD+zPzB/xL/wC7/wAsvp6j8vXr2rXJM4+D3u27X9dXf59j4jw28bH/ALP/ALW/s/b/AOCfbHgH9mfmD/iX/wB3/ll9PUfl69e1fr+SZx8Hvdv60f8AWvkf6A+G3jXL/Z/9rt8P/Lz07Nn2x4B/Zn5g/wCJf/d/5ZfT1H5evXtX6/kmcfB79tur9P67u/c/0C8NvGp/7PfGfy/bv280eyeAv2aP9T/xL/7v/LL6e3Hv37Cv87ckzj4Pe7dU/wCunrp3P+IPw28bf93/ANr/AJft+nmfbPgL9mj/AFP/ABL/AO7/AMsvp7ce/fsK/X8kzj4Pf7bfJdH93yfc/wBAPDbxt/3f/a/5ft+nmfbHgL9mj/U/8S/+7/yy+ntx79+wr9fyTOPg97t1a/rp+HY/0A8NvG3/AHf/AGv+X7fp5n//2Q==')

def rgba(data):
    """Decode the bounded 8-bit RGB/RGBA PNG output without optional modules."""
    assert data.startswith(b'\x89PNG\r\n\x1a\n')
    offset, compressed = 8, b''
    while offset < len(data):
        size = struct.unpack('>I', data[offset:offset+4])[0]
        kind, value = data[offset+4:offset+8], data[offset+8:offset+8+size]
        if kind == b'IHDR':
            width, height, depth, colour, _, _, interlace = struct.unpack('>IIBBBBB', value)
            assert (depth, interlace) == (8, 0) and colour in (2, 6) and width*height <= 10000
        if kind == b'IDAT':
            compressed += value
        offset += size + 12
    raw, rows, previous = zlib.decompress(compressed), [], bytearray(width*(4 if colour == 6 else 3))
    channels, offset = (4 if colour == 6 else 3), 0
    for _ in range(height):
        mode, row = raw[offset], bytearray(raw[offset+1:offset+1+width*channels])
        offset += 1 + width*channels
        for x in range(len(row)):
            left, up, diagonal = row[x-channels] if x >= channels else 0, previous[x], previous[x-channels] if x >= channels else 0
            if mode == 1: predictor = left
            elif mode == 2: predictor = up
            elif mode == 3: predictor = (left+up)//2
            elif mode == 4:
                p = left+up-diagonal
                distances = (abs(p-left), abs(p-up), abs(p-diagonal))
                predictor = (left, up, diagonal)[distances.index(min(distances))]
            else:
                assert mode == 0
                predictor = 0
            row[x] = (row[x]+predictor) & 255
        rows += [tuple(row[x:x+channels]) + (() if channels == 4 else (255,)) for x in range(0, len(row), channels)]
        previous = row
    return width, height, rows


def orientation_pixels(raw, orientation):
    width, height, pixels = raw
    out_width, out_height = (height, width) if orientation >= 5 else (width, height)
    result = []
    for y in range(out_height):
        for x in range(out_width):
            sx, sy = {1: (x, y), 2: (width-1-x, y), 3: (width-1-x, height-1-y),
                      4: (x, height-1-y), 5: (y, x), 6: (y, height-1-x),
                      7: (width-1-y, height-1-x), 8: (width-1-y, x)}[orientation]
            result.append(pixels[sy*width+sx])
    return out_width, out_height, result


def snapshot(path):
    assert scribus.saveDocAs(str(path))
    tree = ET.parse(path)
    objects = [ET.tostring(n) for n in tree.iter() if n.tag in ('PageObject', 'FrameObject')]
    assert objects, 'No source objects captured'
    return objects


output = Path(os.environ['SCRIBUS_TEST_OUTPUT_DIR'])
output.mkdir(parents=True, exist_ok=True)
reference = None
contexts = 0
with tempfile.TemporaryDirectory(prefix='epub-orientation-', dir=output) as tmp:
    work = Path(tmp)
    for orientation in range(1, 9):
        # EXIF IFD is independent of Qt's writer transformation metadata.
        exif = b'Exif\0\0' + b'II\x2a\0\x08\0\0\0' + struct.pack('<H', 1)
        exif += struct.pack('<HHIHHI', 0x112, 3, 1, orientation, 0, 0)
        jpeg = JPEG[:2] + b'\xff\xe1' + struct.pack('>H', len(exif)+2) + exif + JPEG[2:]
        for context in ('page', 'anchor', 'group'):
            for embedded in (False, True):
                name = f'o{orientation}-{context}-' + ('embedded' if embedded else 'linked')
                source = work / (name+'.jpg')
                source.write_bytes(jpeg)
                assert scribus.newDocument((595, 842), (20, 20, 20, 20), scribus.PORTRAIT, 1, scribus.UNIT_POINTS, scribus.PAGE_1, 0, 1)
                story = scribus.createText(40, 40, 300, 300, 'Orientation story')
                scribus.setText('Before camera. After camera.', story)
                width, height = (16, 24) if orientation >= 5 else (24, 16)
                image = scribus.createImage(400, 80, width if context == 'page' else 7, height if context == 'page' else 5, 'Camera image')
                scribus.loadImage(str(source), image)
                scribus.setEpubImageAltText(image, 'Camera gradient '+name)
                scribus.setEpubUseImageFrameCrop(image, True)
                if embedded:
                    assert scribus.embedImage(image)
                    source.unlink()  # Test-owned original; embedded bytes must suffice.
                if context == 'anchor':
                    scribus.insertAnchoredObject(image, story, len('Before camera. '))
                elif context == 'group':
                    tail = scribus.createText(400, 40, 150, 40, 'Group text')
                    scribus.setText('Selectable camera group', tail)
                    group = scribus.groupObjects([tail, image])
                    scribus.insertAnchoredObject(group, story, len('Before camera. '))
                    scribus.setAnchoredObjectOptions(group, {'mode': 1})
                fixture = work / (name+'.sla')
                assert scribus.saveDocAs(str(fixture)); scribus.closeDoc()
                tree = ET.parse(fixture)
                images = [n for n in tree.iter() if n.tag in ('PageObject', 'FrameObject') and n.get('ItemType') == '2']
                assert len(images) == 1
                node = images[0]
                cropped = context != 'page'
                flipped = context == 'group'
                node.attrib.update(ImageScaleX='1', ImageScaleY='1', ImageOffsetX='-2' if cropped else '0',
                                   ImageOffsetY='-3' if cropped else '0', FlippedHorizontal='1' if flipped else '0')
                if flipped:
                    ET.SubElement(node, 'ImageEffect', Code='0', Param='')
                tree.write(fixture, encoding='utf-8', xml_declaration=True)
                assert scribus.openDoc(str(fixture))
                normalized = work / (name+'-normalized.sla')
                before = snapshot(normalized)
                text_before = scribus.getAllText(story)
                for reopened in (False, True):
                    if reopened:
                        scribus.closeDoc(); assert scribus.openDoc(str(normalized))
                        before = snapshot(work / (name+'-reopened-baseline.sla'))
                    target = work / (name+('-reopened' if reopened else '-initial')+'.epub')
                    pub = ('urn:apscribe:orientation:'+name, 'Camera orientation '+name, 'en')
                    assert scribus.exportEpubTextAndImages(str(target), *pub)['status'] == 'exported'
                    with zipfile.ZipFile(target) as archive:
                        chapter = ET.fromstring(archive.read('OEBPS/chapter.xhtml'))
                        text = ''.join(chapter.itertext())
                        assert 'Before camera.' in text and 'After camera.' in text
                        if flipped: assert 'Selectable camera group' in text
                        images = list(chapter.iter(X+'img'))
                        assert len(images) == 1 and images[0].get('alt') == 'Camera gradient '+name
                        payload = archive.read('OEBPS/'+images[0].get('src'))
                        actual = rgba(payload)
                        if reference is None:
                            assert orientation == 1 and context == 'page' and not embedded and not reopened
                            reference = actual
                            assert actual[:2] == (24, 16) and len(set(actual[2])) > 100
                        expected_width, expected_height, expected = orientation_pixels(reference, orientation)
                        if cropped:
                            expected = [expected[y*expected_width+x] for y in range(3, 8) for x in range(2, 9)]
                            expected_width, expected_height = 7, 5
                        if flipped:
                            expected = [expected[y*7+x] for y in range(5) for x in range(6, -1, -1)]
                            expected = [tuple(255-v for v in p[:3])+(p[3],) for p in expected]
                        assert actual == (expected_width, expected_height, expected), name
                    assert scribus.getAllText(story) == text_before
                    assert snapshot(work/(name+'-after.sla')) == before
                    previous = target.read_bytes()
                    assert scribus.exportEpubTextAndImages(str(target), *pub)['status'] == 'output-exists'
                    assert target.read_bytes() == previous
                    retained = os.environ.get('APSCRIBE_EPUB_ORIENTATION_PRODUCTION_PROOFS')
                    if retained:
                        dest = Path(retained)/target.name
                        assert dest.is_absolute() and dest.parent.is_dir() and not dest.exists()
                        dest.write_bytes(previous)
                # Original-byte opt-out remains exact, even with effects/mirrors.
                scribus.closeDoc()
                tree = ET.parse(work/(name+'-after.sla'))
                flags = [(parent, child) for parent in tree.iter() for child in parent
                         if child.tag == 'ItemAttribute' and child.get('Name') == 'scribus:epub-image-frame-crop']
                assert len(flags) == 1
                for parent, child in flags: parent.remove(child)
                optout_source = work/(name+'-optout.sla')
                tree.write(optout_source, encoding='utf-8', xml_declaration=True)
                assert scribus.openDoc(str(optout_source))
                before = snapshot(work/(name+'-optout-before.sla'))
                original = work/(name+'-original.epub')
                assert scribus.exportEpubTextAndImages(str(original), *pub)['status'] == 'exported'
                with zipfile.ZipFile(original) as archive:
                    picture = next(ET.fromstring(archive.read('OEBPS/chapter.xhtml')).iter(X+'img'))
                    assert archive.read('OEBPS/'+picture.get('src')) == jpeg
                assert snapshot(work/(name+'-optout-after.sla')) == before
                if retained:
                    dest = Path(retained)/original.name
                    assert not dest.exists(); dest.write_bytes(original.read_bytes())
                if not embedded: assert source.read_bytes() == jpeg
                contexts += 1
                scribus.closeDoc()
assert contexts == 48
print('EPUB_JPEG_ORIENTATION_PASSED', contexts, flush=True)
