#!/usr/bin/env python3
"""Production image-effect/mask extraction, anchor/group and SLA round trips.

For copyright/licensing information see the repository COPYING file.
"""
import os
from pathlib import Path
import struct
import tempfile
import uuid
import xml.etree.ElementTree as ET
import zipfile
import zlib
import scribus

X = '{http://www.w3.org/1999/xhtml}'


def chunk(kind, data):
    return struct.pack('>I', len(data)) + kind + data + struct.pack('>I', zlib.crc32(kind + data) & 0xffffffff)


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


def snapshot(path):
    assert scribus.saveDocAs(str(path))
    tree = ET.parse(path)
    nodes = [ET.tostring(n) for n in tree.iter() if n.tag in ('PageObject', 'FrameObject')]
    assert nodes, 'No native objects captured'
    colours = list(tree.iter('Color'))
    assert colours, 'No native colours captured'
    if kind.startswith('colorize-'):
        tint = [n for n in colours if n.get('Name') == 'EPUB తెలుగు Tint']
        assert len(tint) == 1 and tint[0].get('Space') == 'RGB'
        assert tint[0].get('Spot', '0') == tint[0].get('Register', '0') == '0'
    return nodes, [ET.tostring(n) for n in colours]


output = Path(os.environ['SCRIBUS_TEST_OUTPUT_DIR'])
output.mkdir(parents=True, exist_ok=True)
with tempfile.TemporaryDirectory(prefix='epub-image-effects-', dir=output) as tmp:
    work = Path(tmp)
    source = work / 'pixels.png'
    source.write_bytes(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', 20, 20, 8, 2, 0, 0, 0))
                      + chunk(b'IDAT', zlib.compress((b'\0' + bytes((30, 110, 200))*20)*20)) + chunk(b'IEND', b''))
    sharp_source = work / 'sharpen.png'
    raw = b''.join(b'\0' + b''.join(bytes((40+((x+y)%3)*60, 50+(x%3)*55, 60+(y%3)*50))
                                   for x in range(20)) for y in range(20))
    sharp_source.write_bytes(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', 20, 20, 8, 2, 0, 0, 0))
                            + chunk(b'IDAT', zlib.compress(raw)) + chunk(b'IEND', b''))
    input_sharp = rgba(sharp_source.read_bytes())[2]
    sharp_reference = None
    curve_references = {}
    colorize_references = {}
    for context in ('page', 'anchor', 'group'):
        for kind, masked in ((kind, masked) for kind in ('invert', 'sharpen', 'curve-linear', 'curve-spline', 'colorize-full', 'colorize-half', 'colorize-native-octal', 'colorize-native-hex', 'duotone', 'tritone', 'quadtone') for masked in (False, True)):
            sharpened = kind == 'sharpen'
            curved = kind.startswith('curve-')
            name = context + ('-mask' if masked else '-effect') + ('-'+kind if kind != 'invert' else '')
            publication = ('urn:uuid:' + str(uuid.uuid4()), 'Image Effects Proof — ' + name, 'en')
            assert scribus.newDocument((595, 842), (20, 20, 20, 20), scribus.PORTRAIT, 1, scribus.UNIT_POINTS, scribus.PAGE_1, 0, 1)
            scribus.defineColorRGB('EPUB తెలుగు Tint', 255, 0, 0)
            scribus.defineColorCMYK('EPUB Zero Ink', 0, 0, 0, 0)
            scribus.defineColorCMYK('EPUB Cyan Ink', 255, 0, 0, 0)
            story = scribus.createText(40, 40, 300, 300, 'Semantic story')
            scribus.setText('Before image. After image.', story)
            image = scribus.createImage(400, 80, 20, 20, 'Effect image')
            scribus.loadImage(str(sharp_source if kind != 'invert' else source), image)
            scribus.setImageScale(1, 1, image)
            scribus.setImageOffset(0, 0, image)
            scribus.setEpubImageAltText(image, 'Export-local '+kind+' colour pattern' if kind != 'invert' else 'Export-local inverted blue image')
            scribus.setEpubUseImageFrameCrop(image, True)
            if context == 'anchor':
                scribus.insertAnchoredObject(image, story, len('Before image. '))
            elif context == 'group':
                member = scribus.createText(400, 40, 150, 40, 'Group semantic text')
                scribus.setText('Selectable grouped words', member)
                group = scribus.groupObjects([member, image])
                scribus.insertAnchoredObject(group, story, len('Before image. '))
                scribus.setAnchoredObjectOptions(group, {'mode': 1})
            # Configure native effect/mask data through an ordinary SLA fixture;
            # no new public image-effect editor/API is claimed by this test.
            fixture = work / (name + '.sla')
            assert scribus.saveDocAs(str(fixture)); scribus.closeDoc()
            tree = ET.parse(fixture)
            images = [n for n in tree.iter() if n.tag in ('PageObject', 'FrameObject') and n.get('ItemType') == '2']
            assert len(images) == 1
            node = images[0]
            # One source pixel per point, independent of the importer-assigned
            # DPI (the public scale command is relative to that resolution).
            node.attrib.update(ImageScaleX='1', ImageScaleY='1', ImageOffsetX='0', ImageOffsetY='0')
            if kind in ('duotone', 'tritone', 'quadtone'):
                ink_count = {'duotone': 2, 'tritone': 3, 'quadtone': 4}[kind]
                names = ['EPUB Zero Ink']*(ink_count-1) + ['EPUB Cyan Ink']
                parameters = '\n'.join(names)+'\n'+' '.join(['100']*ink_count)+' '+\
                    ' '.join(['2 0 0 1 1 1']*(ink_count-1)+['2 0 1 1 0 1'])
                code = str(ink_count+6)
            else:
                code, parameters = {'invert': ('0', ''), 'sharpen': ('5', '1 1'),
                                'curve-linear': ('11', '2 0 1 1 0 1'),
                                'curve-spline': ('11', '3 0 0 0.5 0.8 1 1 0'),
                                'colorize-full': ('2', 'EPUB తెలుగు Tint\n100'),
                                'colorize-half': ('2', 'EPUB తెలుగు Tint\n50'),
                                'colorize-native-octal': ('2', 'EPUB తెలుగు Tint\n010'),
                                'colorize-native-hex': ('2', 'EPUB తెలుగు Tint\n0x32')}[kind]
            ET.SubElement(node, 'ImageEffect', Code=code, Param=parameters)
            if masked:
                node.attrib.update(GradientMaskType='1', GradientMaskStartX='0', GradientMaskStartY='0',
                                   GradientMaskEndX='20', GradientMaskEndY='0', GradientMaskFocalX='0',
                                   GradientMaskFocalY='0', GradientMaskScale='1', GradientMaskSkew='0')
                ET.SubElement(node, 'ColorStopMaskGradient', Ramp='0', Name='Black', Shade='100', Opacity='0')
                ET.SubElement(node, 'ColorStopMaskGradient', Ramp='1', Name='White', Shade='100', Opacity='1')
            tree.write(fixture, encoding='utf-8', xml_declaration=True)
            assert scribus.openDoc(str(fixture))
            original = snapshot(work / (name + '-normalized.sla'))
            story_text = scribus.getAllText(story)
            for reopened in (False, True):
                if reopened:
                    scribus.closeDoc(); assert scribus.openDoc(str(work / (name + '-normalized.sla')))
                    original = snapshot(work / (name + '-reopened-baseline.sla'))
                target = work / (name + ('-reopened' if reopened else '') + '.epub')
                if kind in ('duotone', 'tritone', 'quadtone'):
                    report = scribus.epubMixedReadingOrderPreflight()
                    assert report['status'] == 'ready', report
                    assert any(i['code'] == 'image-process-ink-approximation' and i['severity'] == 'warning'
                               and 'not ICC-managed' in i['detail'] for i in report['issues']), report
                result = scribus.exportEpubTextAndImages(str(target), *publication)
                assert result['status'] == 'exported', result
                with zipfile.ZipFile(target) as archive:
                    main = ET.fromstring(archive.read('OEBPS/chapter.xhtml')).find('.//' + X + 'main')
                    text = ''.join(main.itertext())
                    assert 'Before image.' in text and 'After image.' in text
                    if context == 'group': assert 'Selectable grouped words' in text
                    picture = main.find('.//' + X + 'img')
                    width, height, pixels = rgba(archive.read('OEBPS/' + picture.get('src')))
                    assert (width, height) == (20, 20), (name, width, height)
                    if sharpened:
                        if sharp_reference is None:
                            assert not masked and context == 'page'
                            sharp_reference = pixels
                            assert pixels != input_sharp, 'Sharpening was silently skipped'
                        assert all(max(abs(p[i]-expected[i]) for i in range(3)) <= 2
                                   for p, expected in zip(pixels, sharp_reference) if p[3] > 100)
                    elif curved:
                        if kind not in curve_references:
                            assert not masked and context == 'page'
                            assert pixels != input_sharp, 'Tone curve was silently skipped'
                            curve_references[kind] = pixels
                            if kind == 'curve-linear':
                                assert all(p[:3] == tuple(255-v for v in source_pixel[:3])
                                           for p, source_pixel in zip(pixels, input_sharp))
                        assert all(max(abs(p[i]-expected[i]) for i in range(3)) <= 2
                                   for p, expected in zip(pixels, curve_references[kind]) if p[3] > 100)
                    elif kind in ('duotone', 'tritone', 'quadtone'):
                        for p, source_pixel in zip(pixels, input_sharp):
                            if p[3] <= 100: continue
                            r, g, b = source_pixel[:3]
                            luminance = int(0.3*r + 0.59*g + 0.11*b + 0.5)
                            cyan = (255*luminance) >> 8
                            assert max(abs(p[i]-v) for i, v in enumerate((255-cyan, 255, 255))) <= 2
                    elif kind.startswith('colorize-'):
                        if kind not in colorize_references:
                            assert not masked and context == 'page'
                            assert pixels != input_sharp, 'Colorize was silently skipped'
                            colorize_references[kind] = pixels
                            if kind == 'colorize-native-hex':
                                assert pixels == colorize_references['colorize-half'], 'Native hexadecimal shade differs from decimal 50'
                            if kind == 'colorize-full':
                                for p, source_pixel in zip(pixels, input_sharp):
                                    r, g, b = source_pixel[:3]
                                    luminance = int(0.3*r + 0.59*g + 0.11*b + 0.5)
                                    assert max(abs(p[i]-v) for i, v in enumerate((255, luminance, luminance))) <= 1
                        assert all(max(abs(p[i]-expected[i]) for i in range(3)) <= 2
                                   for p, expected in zip(pixels, colorize_references[kind]) if p[3] > 100)
                    else:
                        assert all(max(abs(p[i]-c) for i, c in enumerate((225, 145, 55))) <= 2 for p in pixels if p[3] > 100)
                    if masked: assert min(p[3] for p in pixels) < 20 and max(p[3] for p in pixels) > 230
                    else: assert all(p[3] == 255 for p in pixels)
                assert scribus.getAllText(story) == story_text
                assert snapshot(work / (name + '-after.sla')) == original
                old = target.read_bytes()
                assert scribus.exportEpubTextAndImages(str(target), *publication)['status'] == 'output-exists'
                assert target.read_bytes() == old
                if os.environ.get('APSCRIBE_EPUB_IMAGE_EFFECT_PROOFS'):
                    retained = Path(os.environ['APSCRIBE_EPUB_IMAGE_EFFECT_PROOFS']) / (name + ('-reopened' if reopened else '-initial') + '.epub')
                    assert retained.is_absolute() and retained.parent.is_dir() and not retained.exists()
                    retained.write_bytes(old)
            scribus.closeDoc()
print('EPUB_IMAGE_EFFECTS_PASSED', flush=True)
