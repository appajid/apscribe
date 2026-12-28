#!/usr/bin/env python3
"""Reconstruct local, script-free focus controls for manual Safari comparison.

For general Scribus copyright/licensing information, refer to COPYING.
These are diagnostics, not native exported pages or EPUB reader certification.
"""
import argparse
import hashlib
import json
from pathlib import Path
import re
from urllib.parse import unquote, urlsplit
import xml.etree.ElementTree as ET
from xml.sax.saxutils import escape

XHTML = 'http://www.w3.org/1999/xhtml'
SVG = 'http://www.w3.org/2000/svg'
XLINK = 'http://www.w3.org/1999/xlink'
ROOT = Path(__file__).resolve().parents[1]
LABELS = ['HTML native anchor', 'SVG xlink baseline', 'SVG xlink tabindex zero',
          'SVG dual href baseline', 'SVG dual href tabindex zero']


def native_css():
    source = (ROOT / 'scribus/epubexport.cpp').read_text()
    section = source.split('QByteArray fixedStylesheet(', 1)[1]
    declaration = section.split('QByteArray css = ', 1)[1].split('\n\tfor ', 1)[0]
    return ''.join(json.loads(s) for s in re.findall(r'"(?:\\.|[^"\\])*"', declaration))


def page(title, css, body):
    return ('<?xml version="1.0" encoding="utf-8"?>\n'
            f'<html xmlns="{XHTML}" lang="en" xml:lang="en"><head>'
            f'<title>{escape(title)}</title>'
            '<meta name="viewport" content="width=600,height=800"/>'
            f'<link rel="stylesheet" href="{css}"/></head>'
            f'<body>{body}</body></html>\n')


def controls(destination=False):
    if destination:
        body = '<h1>Destination and exact return controls</h1><p>Authored returns, not reader history.</p>'
    else:
        body = '<h1>Reconstructed keyboard controls</h1><p>Blue solid = focus; orange dashed = target without focus. Not app output.</p>'
    for i, label in enumerate(LABELS, 1):
        top = 100 + (i - 1) * 125
        if destination:
            link = f'<a id="dest{i}" href="page-1.xhtml#call{i}">{i}. Return exactly to {label}</a>'
        elif i == 1:
            link = '<a id="call1" href="page-2.xhtml#dest1">1. HTML native anchor</a>'
        else:
            attrs = f'id="call{i}" xlink:href="page-2.xhtml#dest{i}"'
            if i in (3, 5):
                attrs += ' tabindex="0"'
            if i in (4, 5):
                attrs += f' href="page-2.xhtml#dest{i}"'
            link = (f'<svg xmlns="{SVG}" xmlns:xlink="{XLINK}" width="520" height="70" viewBox="0 0 520 70">'
                    f'<a {attrs}><text x="0" y="30" font-size="20">{i}. {label}</text></a></svg>')
        body += f'<div class="row" style="top:{top}px">{link}</div>'
    return page('Apscribe Safari reconstructed controls — ' + ('returns' if destination else 'source'), 'controls.css', body)


def native_style(destination=False):
    # Reuse the current writer's SVG nesting, namespaces and page-size CSS.
    # Geometry/fonts/text are synthetic; this is not native extraction output.
    label = 'return' if destination else 'source'
    body = '<main id="page" class="fxl-page" aria-label="Native-style diagnostic" style="width:600px;height:800px;">'
    body += (f'<svg xmlns="{SVG}" xmlns:xlink="{XLINK}" class="fxl-object" id="fxl-heading" '
             'viewBox="0 0 600 800" style="z-index:0;"><g transform="matrix(1 0 0 1 0 0)" opacity="1">'
             '<text x="30" y="35" style="font-size:18px;">Native-style reconstruction — not app output</text></g></svg>')
    for i in range(1, 6):
        href = f'native-source.xhtml#fxl-source-{i}' if destination else 'native-return.xhtml#page'
        body += (f'<svg xmlns="{SVG}" xmlns:xlink="{XLINK}" id="fxl-{label}-{i}" class="fxl-object" '
                 f'viewBox="0 0 600 800" style="z-index:{i};"><a xlink:href="{href}">'
                 '<g transform="matrix(1 0 0 1 0 0)" opacity="1">'
                 f'<text x="40" y="{110 + (i-1)*125}" direction="ltr" unicode-bidi="embed" xml:space="preserve" '
                 f'style="font-family:serif; font-size:22px;">Native-style {label} link {i}</text></g></a></svg>')
    body += '</main>'
    return page('Apscribe Safari native-style reconstruction — ' + label, 'native.css', body)


def fixture_files():
    css = ('html,body{margin:0;padding:0;width:600px;height:800px;background:white;color:black;font:20px sans-serif;}\n'
           '.row{position:absolute;left:40px;width:520px;height:70px;}\n'
           'h1{position:absolute;left:40px;top:10px;font-size:24px;}\n'
           'p{position:absolute;left:40px;top:60px;font-size:12px;}\n'
           # Unlike the old diagnostic, :target must not hide an actual focus ring.
           'a:target:not(:focus){outline:3px dashed orange;}\n'
           'a:focus{outline:4px solid blue !important;}\n')
    files = {'page-1.xhtml': controls(), 'page-2.xhtml': controls(True),
            'controls.css': css, 'native-source.xhtml': native_style(),
            'native-return.xhtml': native_style(True), 'native.css': native_css()}
    # A Safari file-open grant can leave sibling stylesheets unapplied. Keep
    # script-free, self-contained copies for the styled comparison; no browser
    # preference/security change or file access expansion is required.
    for name in ('page-1.xhtml', 'page-2.xhtml', 'native-source.xhtml', 'native-return.xhtml'):
        style_name = 'native.css' if name.startswith('native-') else 'controls.css'
        inline = files[name].replace(f'<link rel="stylesheet" href="{style_name}"/>',
                                     '<style>' + files[style_name] + '</style>')
        for other in ('page-1.xhtml', 'page-2.xhtml', 'native-source.xhtml', 'native-return.xhtml'):
            inline = inline.replace(other + '#', other.replace('.xhtml', '-inline.xhtml') + '#')
        files[name.replace('.xhtml', '-inline.xhtml')] = inline
    # Isolate target placement from explicit tabindex. These are hypotheses,
    # not changes to the production exporter or native annotation mapping.
    for suffix, tabindex in (('anchor', ''), ('anchor-tabindex', ' tabindex="0"')):
        for destination in (False, True):
            label = 'return' if destination else 'source'
            text = native_style(destination)
            for i in range(1, 6):
                text = text.replace(f' id="fxl-{label}-{i}"', '')
                href = f'native-source.xhtml#fxl-source-{i}' if destination else 'native-return.xhtml#page'
                text = text.replace(f'<a xlink:href="{href}">',
                                    f'<a id="fxl-{label}-{i}"{tabindex} xlink:href="{href}">', 1)
            for other in ('source', 'return'):
                text = text.replace(f'native-{other}.xhtml#', f'native-{other}-{suffix}.xhtml#')
            text = text.replace('</title>', f' [{suffix}]</title>')
            files[f'native-{label}-{suffix}.xhtml'] = text
    return files


def verify(output):
    expected = fixture_files()
    for name, content in expected.items():
        assert (output / name).read_text() == content, f'Changed fixture: {name}'
    documents = {n: ET.fromstring((output/n).read_bytes()) for n in expected if n.endswith('.xhtml')}
    ids = {}
    for name, document in documents.items():
        values = [e.get('id') for e in document.iter() if e.get('id')]
        assert len(values) == len(set(values)), f'Duplicate id: {name}'
        ids[name] = set(values)
    local_targets = 0
    for name, document in documents.items():
        for e in document.iter():
            assert e.tag.split('}')[-1] not in ('script', 'iframe', 'object')
            assert not any(k.lower().startswith('on') for k in e.attrib)
            target = e.get('href') or e.get(f'{{{XLINK}}}href')
            if target:
                uri = urlsplit(target)
                assert not uri.scheme and not uri.netloc and not uri.query
                assert '/' not in uri.path and '\\' not in uri.path
                assert (output/unquote(uri.path)).is_file()
                if e.tag.split('}')[-1] == 'a':
                    assert uri.fragment in ids[uri.path], f'Missing target {name}: {target}'
                    local_targets += 1
    assert local_targets == 60
    source_anchors = [e for e in documents['page-1.xhtml'].iter() if e.tag.split('}')[-1] == 'a']
    assert len(source_anchors) == 5
    assert [e.get('tabindex') for e in source_anchors] == [None, None, '0', None, '0']
    for name in ('native-source.xhtml','native-return.xhtml'):
        for e in documents[name].iter():
            if e.tag.split('}')[-1] == 'a':
                assert e.tag == f'{{{SVG}}}a' and e.get(f'{{{XLINK}}}href')
                assert e.get('tabindex') is None and e.get('id') is None
    for suffix, tabindex in (('anchor', None), ('anchor-tabindex', '0')):
        for label in ('source', 'return'):
            anchors = [e for e in documents[f'native-{label}-{suffix}.xhtml'].iter() if e.tag == f'{{{SVG}}}a']
            assert len(anchors) == 5
            assert [e.get('id') for e in anchors] == [f'fxl-{label}-{i}' for i in range(1, 6)]
            assert all(e.get('tabindex') == tabindex for e in anchors)
    def paint(e):
        ignored = {'id', 'tabindex', 'href', f'{{{XLINK}}}href'}
        return (e.tag, sorted((k, v) for k, v in e.attrib.items() if k not in ignored),
                e.text or '', [paint(child) for child in e])
    for label in ('source', 'return'):
        original = [paint(e) for e in documents[f'native-{label}.xhtml'].iter() if e.tag == f'{{{SVG}}}svg']
        for suffix in ('anchor', 'anchor-tabindex'):
            changed = [paint(e) for e in documents[f'native-{label}-{suffix}.xhtml'].iter() if e.tag == f'{{{SVG}}}svg']
            assert changed == original, f'Paint/geometry changed: {label}-{suffix}'
    return {'passed': True, 'xhtmlDocuments': 12, 'localAnchorTargets': local_targets,
            'uniqueIds': True, 'scriptsOrNetworkResources': False,
            'nativeCssMatchesCurrentWriterPrefix': True, 'reconstructionNotNativeOutput': True,
            'focusIndicatorCannotBeMaskedByTargetIndicator': True,
            'anchorVariantsPreserveSvgPaintGeometryAndCss': True,
            'sha256': {n: hashlib.sha256((output/n).read_bytes()).hexdigest() for n in expected},
            'writerSha256': hashlib.sha256((ROOT/'scribus/epubexport.cpp').read_bytes()).hexdigest()}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--output', type=Path, required=True)
    parser.add_argument('--verify-only', action='store_true')
    args = parser.parse_args()
    if not args.output.is_absolute():
        parser.error('--output must be absolute')
    if not args.verify_only:
        if args.output.exists():
            parser.error('--output must not exist; existing files are never overwritten')
        args.output.mkdir(parents=False)
        for name, content in fixture_files().items():
            (args.output/name).write_text(content, encoding='utf-8')
    print(json.dumps(verify(args.output), indent=2))


if __name__ == '__main__':
    main()
