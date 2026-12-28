#!/usr/bin/env python3
"""Semantic anchored table EPUB extraction, rejection and SLA round trips.

For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program.
"""
import os
from pathlib import Path
import tempfile
import xml.etree.ElementTree as ET
import zipfile

import scribus

X = "{http://www.w3.org/1999/xhtml}"
publication = ("urn:apscribe:table-test", "Anchored Table Proof", "en")
cells = [["Name", "Value"], ["Alpha & తెలుగు", "  12  "], ["العربية", "One\rTwo"]]
output = Path(os.environ["SCRIBUS_TEST_OUTPUT_DIR"])
output.mkdir(parents=True, exist_ok=True)
jpeg = Path(__file__).resolve().parents[3] / "resources/templates/textbased/an_image.jpg"


def u16(text):
    return len(text.encode("utf-16-le")) // 2


def snapshot():
    return (scribus.getAllText(story), scribus.getAnchoredObjectOptions(table),
            [[scribus.getCellText(r, c, table) for c in range(2)] for r in range(3)])


def export_check(path, headers=0, rtl=False, spans=None, character_styles=None, semantics=None, paragraph_styles=None, cell_alignments=None, cell_spacing=None):
    spans = spans or {}
    character_styles = character_styles or {}
    paragraph_styles = paragraph_styles or {}
    before = snapshot()
    report = scribus.epubMixedReadingOrderPreflight(paragraph_styles, character_styles)
    assert report["status"] == "ready", report
    assert report["blockKinds"] == ["paragraph", "table", "paragraph"], report
    assert report["imageMediaTypes"] == ["image/jpeg"], report
    if character_styles:
        assert report["usedCharacterStyles"] == sorted(character_styles, key=str.casefold), report
    if paragraph_styles:
        assert report["usedParagraphStyles"] == sorted(paragraph_styles, key=str.casefold), report
    assert any(issue["code"] == "table-fidelity" and issue["severity"] == "warning" for issue in report["issues"])
    result = scribus.exportEpubTextAndImages(str(path), *publication, paragraph_styles, character_styles)
    assert result["status"] == "exported", result
    with zipfile.ZipFile(path) as archive:
        raw = archive.read("OEBPS/chapter.xhtml")
        assert "\ufffc" not in raw.decode("utf-8") and b"\x19" not in raw
        main = ET.fromstring(raw).find(".//" + X + "main")
        assert [item.tag for item in main] == [X + "h1", X + "p", X + "table", X + "p"]
        assert main[1].text == "Before 😀 తెలుగు" and main[3].text == "After "
        assert main[3].find(X + "img").get("alt") == "Later image"
        grid = main[2]
        assert grid.get("dir") == ("rtl" if rtl else "ltr")
        assert grid.find(X + "caption").text == "Data & తెలుగు"
        rows = grid.findall(".//" + X + "tr")
        assert len(rows) == 3
        covered = {(r + dr, c + dc) for (r, c), (rs, cs) in spans.items()
                   for dr in range(rs) for dc in range(cs) if dr or dc}
        explicit_headers = headers > 1 or (headers == 1 and any(r == 0 and cs > 1 for (r, c), (rs, cs) in spans.items()))
        header_ids = {}
        if explicit_headers:
            for r in range(headers):
                for c, cell in zip((c for c in range(2) if (r, c) not in covered), rows[r]):
                    identity = cell.get("id")
                    assert identity and identity not in header_ids.values()
                    rs, cs = spans.get((r, c), (1, 1))
                    for dr in range(rs):
                        for dc in range(cs):
                            header_ids[r + dr, c + dc] = identity
        for r, row in enumerate(rows):
            columns = [c for c in range(2) if (r, c) not in covered]
            assert len(row) == len(columns)
            for c, cell in zip(columns, row):
                assert cell.tag == X + ("th" if r < headers else "td")
                rs, cs = spans.get((r, c), (1, 1))
                assert cell.get("scope") == ("col" if headers == 1 and r == 0 and cs == 1 else None)
                if explicit_headers:
                    if r < headers:
                        assert cell.get("id") == header_ids[r, c]
                    else:
                        assert cell.get("id") is None
                    expected = list(dict.fromkeys(header_ids[tier, c + offset]
                                                  for tier in range(min(r, headers)) for offset in range(cs)))
                    assert cell.get("headers", "").split() == expected
                else:
                    assert cell.get("id") is None and cell.get("headers") is None
                assert cell.get("rowspan") == (str(rs) if rs > 1 else None)
                assert cell.get("colspan") == (str(cs) if cs > 1 else None)
                assert all(p.tag == X + "p" for p in cell)
                assert ["".join(p.itertext()) for p in cell] == before[2][r][c].split("\r")
                if cell_alignments and (r, c) in cell_alignments:
                    assert [p.get("class") for p in cell] == ["scribus-table-cell scribus-align-" + alignment
                                                             for alignment in cell_alignments[(r, c)]]
                if cell_spacing and (r, c) in cell_spacing:
                    assert [p.get("style") for p in cell] == cell_spacing[(r, c)]
                if semantics and (r, c) in semantics:
                    expected = semantics[(r, c)]
                    actual = [(child.tag.removeprefix(X), child.text) for p in cell for child in p]
                    assert actual == expected, (actual, expected)
        assert archive.read("OEBPS/images/image-1.jpg") == jpeg.read_bytes()
    assert snapshot() == before, "Read-only export changed native table/text/anchors"
    saved = path.read_bytes()
    assert scribus.exportEpubTextAndImages(str(path), *publication, paragraph_styles, character_styles)["status"] == "output-exists"
    assert path.read_bytes() == saved


def rejected(name, fragment, paragraph_styles=None, character_styles=None):
    paragraph_styles = paragraph_styles or {}
    character_styles = character_styles or {}
    result = scribus.epubMixedReadingOrderPreflight(paragraph_styles, character_styles)
    assert result["status"] == "unsupported-content", (name, result)
    assert any(fragment in issue["detail"] for issue in result["issues"] if issue["severity"] == "error"), result
    destination = directory / (name + ".epub")
    assert scribus.exportEpubTextAndImages(str(destination), *publication, paragraph_styles, character_styles)["status"] != "exported"
    assert not destination.exists()


with tempfile.TemporaryDirectory(prefix="epub-tables-", dir=output) as generated:
    directory = Path(generated)
    assert scribus.newDocument((595, 842), (20, 20, 20, 20), scribus.PORTRAIT,
                               1, scribus.UNIT_POINTS, scribus.PAGE_1, 0, 1)
    story = scribus.createText(40, 40, 350, 650, "Table story")
    scribus.setText("Before 😀 తెలుగు\n\nAfter ", story)
    for name in ("Cell Emphasis", "Cell Strong", "Unused Cell Style", "Hidden Cell Style"):
        scribus.createCharStyle(name)
    scribus.createParagraphStyle("Cell Body", alignment=2)
    scribus.createParagraphStyle("Cell Other", alignment=1)
    scribus.createParagraphStyle("Unused Cell Paragraph")
    scribus.createParagraphStyle("Hidden Cell Paragraph")
    table = scribus.createTable(400, 40, 150, 100, 3, 2, "Anchored EPUB table")
    for r in range(3):
        for c in range(2):
            scribus.setCellText(r, c, cells[r][c], table)
    scribus.setObjectAttributes([{"Name": "scribus:epub-table-caption", "Type": "String",
                                 "Value": "Data & తెలుగు", "Parameter": "", "Relationship": "",
                                 "RelationshipTo": "", "AutoAddTo": ""}], table)
    scribus.insertAnchoredObject(table, story, u16("Before 😀 తెలుగు\n"))
    image = scribus.createImage(400, 200, 20, 20, "After table image")
    scribus.loadImage(str(jpeg), image)
    scribus.setEpubImageAltText(image, "Later image")
    scribus.insertAnchoredObject(image, story, u16(scribus.getAllText(story)))
    export_check(directory / "plain.epub")
    scribus.setAnchoredObjectOptions(table, {"mode": 1})
    source = directory / "plain.sla"
    scribus.saveDocAs(str(source))
    scribus.closeDoc()
    assert scribus.openDoc(str(source))
    export_check(directory / "plain-reopened.epub")
    scribus.closeDoc()
    # Header semantics are configured in the native table style, never inferred
    # from text, font size or colour. Set that style in the synthetic SLA.
    tree = ET.parse(source)
    doc = tree.getroot().find("Document")
    doc.insert(0, ET.Element("TableStyle", {"Name": "EPUB Header", "HeaderRows": "1", "RTL": "1"}))
    found = [node for node in tree.iter() if node.get("AutoName") == table]
    assert len(found) == 1
    found[0].set("TableStyle", "EPUB Header")
    header_sla = directory / "header.sla"
    tree.write(header_sla, encoding="UTF-8", xml_declaration=True)
    assert scribus.openDoc(str(header_sla))
    export_check(directory / "header.epub", 1, True)
    roundtrip = directory / "header-roundtrip.sla"
    scribus.saveDocAs(str(roundtrip))
    scribus.closeDoc()
    assert scribus.openDoc(str(roundtrip))
    export_check(directory / "header-reopened.epub", 1, True)
    proof = os.environ.get("APSCRIBE_EPUB_TABLE_PROOF")
    if proof:
        proof = Path(proof)
        assert proof.is_absolute() and not proof.exists()
        proof.write_bytes((directory / "header-reopened.epub").read_bytes())
    assert scribus.epubReadingOrderPreflight()["status"] == "unsupported-content"
    scribus.setCellText(1, 0, "Unsupported\u2029line", table)
    rejected("cell-control", "control character")
    scribus.setCellText(1, 0, cells[1][0], table)
    scribus.setAnchoredObjectOptions(table, {"mode": 2, "xOffset": 36, "yOffset": 12,
                                          "wrapMode": 1, "wrapLeft": 4, "wrapRight": 6})
    export_check(directory / "floating.epub", 1, True)
    report = scribus.epubMixedReadingOrderPreflight()
    assert any(issue["code"] == "floating-anchor-reflow" and issue["severity"] == "warning"
               for issue in report["issues"]), report
    floating_sla = directory / "floating.sla"
    scribus.saveDocAs(str(floating_sla))
    scribus.closeDoc()
    assert scribus.openDoc(str(floating_sla))
    assert scribus.getAnchoredObjectOptions(table)["mode"] == 2
    reopened_options = scribus.getAnchoredObjectOptions(table)
    for key, expected in {"xOffset": 36, "yOffset": 12, "wrapMode": 1, "wrapLeft": 4, "wrapRight": 6}.items():
        assert reopened_options[key] == expected, (key, reopened_options)
    export_check(directory / "floating-reopened.epub", 1, True)
    proof = os.environ.get("APSCRIBE_EPUB_FLOATING_TABLE_PROOF")
    if proof:
        proof = Path(proof)
        assert proof.is_absolute() and not proof.exists()
        proof.write_bytes((directory / "floating-reopened.epub").read_bytes())
    scribus.setAnchoredObjectOptions(table, {"mode": 1})
    scribus.mergeTableCells(1, 0, 1, 2, table)
    export_check(directory / "body-colspan.epub", 1, True, {(1, 0): (1, 2)})
    merged_roundtrip = directory / "merged-roundtrip.sla"
    scribus.saveDocAs(str(merged_roundtrip))
    scribus.closeDoc()
    assert scribus.openDoc(str(merged_roundtrip))
    export_check(directory / "body-colspan-reopened.epub", 1, True, {(1, 0): (1, 2)})
    scribus.closeDoc()
    for name, rs, cs in (("rowspan", 2, 1), ("rectangle", 2, 2)):
        publication = ("urn:apscribe:table-spans-test:" + name, "Merged Table Proof — " + name, "en")
        assert scribus.openDoc(str(roundtrip))
        if name == "rowspan":
            scribus.setAnchoredObjectOptions(table, {"mode": 0})
        scribus.mergeTableCells(1, 0, rs, cs, table)
        spans = {(1, 0): (rs, cs)}
        export_check(directory / (name + ".epub"), 1, True, spans)
        saved_merge = directory / (name + ".sla")
        scribus.saveDocAs(str(saved_merge))
        scribus.closeDoc()
        assert scribus.openDoc(str(saved_merge))
        export_check(directory / (name + "-reopened.epub"), 1, True, spans)
        proof = os.environ.get("APSCRIBE_EPUB_TABLE_SPAN_PROOF_DIR")
        if proof:
            destination = Path(proof) / (name + ".epub")
            assert destination.is_absolute() and destination.parent.is_dir() and not destination.exists()
            destination.write_bytes((directory / (name + "-reopened.epub")).read_bytes())
        scribus.closeDoc()
    publication = ("urn:apscribe:table-spans-test:headerless", "Merged Table Proof — headerless", "en")
    assert scribus.openDoc(str(source))
    scribus.mergeTableCells(0, 0, 3, 2, table)
    export_check(directory / "headerless.epub", spans={(0, 0): (3, 2)})
    headerless = directory / "headerless.sla"
    scribus.saveDocAs(str(headerless))
    scribus.closeDoc()
    assert scribus.openDoc(str(headerless))
    export_check(directory / "headerless-reopened.epub", spans={(0, 0): (3, 2)})
    proof = os.environ.get("APSCRIBE_EPUB_TABLE_SPAN_PROOF_DIR")
    if proof:
        destination = Path(proof) / "headerless.epub"
        assert destination.is_absolute() and destination.parent.is_dir() and not destination.exists()
        destination.write_bytes((directory / "headerless-reopened.epub").read_bytes())
    scribus.closeDoc()
    for rtl in (False, True):
        publication = ("urn:apscribe:merged-header-test:" + str(rtl), "Merged Header Proof — " + str(rtl), "en")
        altered = ET.parse(roundtrip)
        style = next(node for node in altered.iter("TableStyle") if node.get("Name") == "EPUB Header")
        style.set("RTL", str(int(rtl)))
        path = directory / ("merged-header-source-" + str(rtl) + ".sla")
        altered.write(path, encoding="UTF-8", xml_declaration=True)
        assert scribus.openDoc(str(path))
        scribus.mergeTableCells(0, 0, 1, 2, table)
        # A body cell under the group must list its header once, not per column.
        scribus.mergeTableCells(1, 0, 1, 2, table)
        spans = {(0, 0): (1, 2), (1, 0): (1, 2)}
        export_check(directory / ("merged-header-" + str(rtl) + ".epub"), 1, rtl, spans)
        saved = directory / ("merged-header-" + str(rtl) + ".sla")
        scribus.saveDocAs(str(saved))
        scribus.closeDoc()
        assert scribus.openDoc(str(saved))
        reopened = directory / ("merged-header-reopened-" + str(rtl) + ".epub")
        export_check(reopened, 1, rtl, spans)
        proof = os.environ.get("APSCRIBE_EPUB_TABLE_HEADER_PROOF_DIR")
        if proof:
            destination = Path(proof) / ("merged-header-" + str(rtl) + ".epub")
            assert destination.is_absolute() and destination.parent.is_dir() and not destination.exists()
            destination.write_bytes(reopened.read_bytes())
        scribus.setCellText(0, 0, "   ", table)
        rejected("empty-merged-header-" + str(rtl), "merged-header labels")
        scribus.closeDoc()
    assert scribus.openDoc(str(roundtrip))
    scribus.mergeTableCells(0, 0, 2, 1, table)
    rejected("header-crossing", "Merged header")
    scribus.closeDoc()
    for rtl in (False, True):
        for mode in ("flat", "horizontal", "vertical"):
            publication = ("urn:apscribe:header-tiers:" + mode + str(rtl), "Header Tiers — " + mode + str(rtl), "en")
            altered = ET.parse(roundtrip)
            style = next(node for node in altered.iter("TableStyle") if node.get("Name") == "EPUB Header")
            style.set("RTL", str(int(rtl)))
            style.set("HeaderRows", "2")
            path = directory / ("header-tiers-" + mode + str(rtl) + ".sla")
            altered.write(path, encoding="UTF-8", xml_declaration=True)
            assert scribus.openDoc(str(path))
            spans = {}
            if mode == "horizontal":
                scribus.mergeTableCells(0, 0, 1, 2, table)
                spans = {(0, 0): (1, 2)}
            elif mode == "vertical":
                scribus.mergeTableCells(0, 0, 2, 1, table)
                spans = {(0, 0): (2, 1)}
            export_check(directory / ("tiers-" + mode + str(rtl) + ".epub"), 2, rtl, spans)
            saved = directory / ("tiers-" + mode + str(rtl) + ".sla")
            scribus.saveDocAs(str(saved))
            scribus.closeDoc()
            assert scribus.openDoc(str(saved))
            reopened = directory / ("tiers-reopened-" + mode + str(rtl) + ".epub")
            export_check(reopened, 2, rtl, spans)
            proof = os.environ.get("APSCRIBE_EPUB_TABLE_HEADER_PROOF_DIR")
            if proof:
                destination = Path(proof) / ("tiers-" + mode + str(rtl) + ".epub")
                assert destination.is_absolute() and destination.parent.is_dir() and not destination.exists()
                destination.write_bytes(reopened.read_bytes())
            scribus.closeDoc()
    for name, attributes, fragment in (
        ("complex-header", {"HeaderRows": "4"}, "header rows"),
        ("totals", {"TotalRows": "1"}, "total-row"),
        ("named-paragraph", {"ParagraphStyleName": "Needs explicit mapping"}, "named table paragraph"),
    ):
        altered = ET.parse(roundtrip)
        style = next(node for node in altered.iter("TableStyle") if node.get("Name") == "EPUB Header")
        for key, value in attributes.items():
            style.set(key, value)
        path = directory / (name + ".sla")
        altered.write(path, encoding="UTF-8", xml_declaration=True)
        assert scribus.openDoc(str(path))
        rejected(name, fragment)
        scribus.closeDoc()
    # Use native named character styles in cell stories, without touching layout.
    styled = ET.parse(roundtrip)
    table_node = next(node for node in styled.iter() if node.get("AutoName") == table)
    cell_nodes = {(int(node.get("Row")), int(node.get("Column"))): node
                  for node in table_node.findall("TableData/Cell")}
    assert len(cell_nodes) == 6
    cell_nodes[(0, 0)].find("StoryText/Content").set("CParent", "Cell Strong")
    body = cell_nodes[(1, 0)].find("StoryText")
    for node in list(body):
        if node.tag == "Content":
            body.remove(node)
    for index, (text, style) in enumerate((("Alpha 😀 ", "Cell Emphasis"), ("& ", None), ("తెలుగు", "Cell Strong")), 1):
        attributes = {"Chars": text}
        if style:
            attributes["CParent"] = style
        body.insert(index, ET.Element("Content", attributes))
    parts = cell_nodes[(2, 1)].findall("StoryText/Content")
    assert [part.get("Chars") for part in parts] == ["One", "Two"]
    for part, style in zip(parts, ("Cell Emphasis", "Cell Strong")):
        part.set("CParent", style)
    styled_path = directory / "styled-table.sla"
    styled.write(styled_path, encoding="UTF-8", xml_declaration=True)
    assert scribus.openDoc(str(styled_path))
    publication = ("urn:apscribe:styled-table-test", "Styled Table Proof", "en")
    mappings = {"Cell Emphasis": "emphasis", "Cell Strong": "strong"}
    expected_semantics = {(0, 0): [("strong", "Name")],
                          (1, 0): [("em", "Alpha 😀 "), ("strong", "తెలుగు")],
                          (2, 1): [("em", "One"), ("strong", "Two")]}
    report = scribus.epubMixedReadingOrderPreflight()
    assert report["usedCharacterStyles"] == ["Cell Emphasis", "Cell Strong"], report
    rejected("unmapped-cell-style", "explicit EPUB semantic mapping")
    partial = scribus.epubMixedReadingOrderPreflight({}, {"Cell Strong": "strong"})
    assert partial["status"] == "unsupported-content" and "Cell Emphasis" in partial["detail"], partial
    partial_path = directory / "partial-map.epub"
    assert scribus.exportEpubTextAndImages(str(partial_path), *publication, {}, {"Cell Strong": "strong"})["status"] != "exported"
    assert not partial_path.exists()
    export_check(directory / "styled.epub", 1, True, character_styles=mappings, semantics=expected_semantics)
    saved_styled = directory / "styled-roundtrip.sla"
    scribus.saveDocAs(str(saved_styled))
    scribus.closeDoc()
    assert scribus.openDoc(str(saved_styled))
    export_check(directory / "styled-reopened.epub", 1, True, character_styles=mappings, semantics=expected_semantics)
    proof = os.environ.get("APSCRIBE_EPUB_TABLE_STYLE_PROOF")
    if proof:
        destination = Path(proof)
        assert destination.is_absolute() and not destination.exists()
        destination.write_bytes((directory / "styled-reopened.epub").read_bytes())
    scribus.closeDoc()
    hidden = ET.parse(saved_styled)
    hidden_table = next(node for node in hidden.iter() if node.get("AutoName") == table)
    hidden_cell = next(node for node in hidden_table.findall("TableData/Cell")
                       if node.get("Row") == "1" and node.get("Column") == "1")
    hidden_cell.find("StoryText/Content").set("CParent", "Hidden Cell Style")
    hidden_path = directory / "hidden-style.sla"
    hidden.write(hidden_path, encoding="UTF-8", xml_declaration=True)
    assert scribus.openDoc(str(hidden_path))
    hidden_report = scribus.epubMixedReadingOrderPreflight({}, mappings)
    assert hidden_report["status"] == "unsupported-content" and "Hidden Cell Style" in hidden_report["usedCharacterStyles"], hidden_report
    scribus.mergeTableCells(1, 0, 1, 2, table)
    export_check(directory / "styled-merged.epub", 1, True, {(1, 0): (1, 2)}, mappings, expected_semantics)
    scribus.closeDoc()
    paragraphs = ET.parse(saved_styled)
    paragraph_table = next(node for node in paragraphs.iter() if node.get("AutoName") == table)
    paragraph_cells = {(int(node.get("Row")), int(node.get("Column"))): node
                       for node in paragraph_table.findall("TableData/Cell")}
    for position in ((0, 0), (1, 0), (2, 0), (2, 1)):
        cell_story = paragraph_cells[position].find("StoryText")
        if position == (2, 0):
            # Also exercise the named style of an empty paragraph.
            for node in list(cell_story):
                if node.tag == "Content":
                    cell_story.remove(node)
        for node in cell_story:
            if node.tag in ("DefaultStyle", "para", "trail"):
                node.set("Parent", "Cell Body")
                for key in ("Alignment", "Direction", "LeftMargin", "RightMargin", "FirstIndent", "GapBefore", "GapAfter",
                            "LineSpacing", "LineSpacingMode"):
                    node.attrib.pop(key, None)
        if position == (2, 1):
            cell_story.find("trail").set("Parent", "Cell Other")
    paragraphs_path = directory / "cell-paragraphs.sla"
    paragraphs.write(paragraphs_path, encoding="UTF-8", xml_declaration=True)
    assert scribus.openDoc(str(paragraphs_path))
    publication = ("urn:apscribe:table-paragraph-test", "Paragraph Table Proof", "en")
    bodies = {"Cell Body": 0, "Cell Other": 0}
    alignment = {(0, 0): ["right"], (1, 0): ["right"], (2, 0): ["right"], (2, 1): ["right", "center"]}
    report = scribus.epubMixedReadingOrderPreflight({}, mappings)
    assert report["usedParagraphStyles"] == ["Cell Body", "Cell Other"], report
    rejected("unmapped-cell-paragraph", "explicit EPUB Body mapping", character_styles=mappings)
    rejected("partial-cell-paragraph", "Cell Other", {"Cell Body": 0}, mappings)
    rejected("heading-cell-paragraph", "must map to Body", {"Cell Body": 1, "Cell Other": 0}, mappings)
    rejected("last-cell-heading", "must map to Body", {"Cell Body": 0, "Cell Other": 6}, mappings)
    export_check(directory / "paragraphs.epub", 1, True, character_styles=mappings,
                 semantics=expected_semantics, paragraph_styles=bodies, cell_alignments=alignment)
    saved_paragraphs = directory / "paragraphs-roundtrip.sla"
    scribus.saveDocAs(str(saved_paragraphs))
    scribus.closeDoc()
    assert scribus.openDoc(str(saved_paragraphs))
    export_check(directory / "paragraphs-reopened.epub", 1, True, character_styles=mappings,
                 semantics=expected_semantics, paragraph_styles=bodies, cell_alignments=alignment)
    proof = os.environ.get("APSCRIBE_EPUB_TABLE_PARAGRAPH_PROOF")
    if proof:
        destination = Path(proof)
        assert destination.is_absolute() and not destination.exists()
        destination.write_bytes((directory / "paragraphs-reopened.epub").read_bytes())
    scribus.closeDoc()
    hidden_paragraph = ET.parse(saved_paragraphs)
    hidden_table = next(node for node in hidden_paragraph.iter() if node.get("AutoName") == table)
    covered_cell = next(node for node in hidden_table.findall("TableData/Cell")
                        if node.get("Row") == "1" and node.get("Column") == "1")
    for node in covered_cell.find("StoryText"):
        if node.tag in ("DefaultStyle", "para", "trail"):
            node.set("Parent", "Hidden Cell Paragraph")
    hidden_paragraph_path = directory / "hidden-paragraph.sla"
    hidden_paragraph.write(hidden_paragraph_path, encoding="UTF-8", xml_declaration=True)
    assert scribus.openDoc(str(hidden_paragraph_path))
    hidden_report = scribus.epubMixedReadingOrderPreflight(bodies, mappings)
    assert "Hidden Cell Paragraph" in hidden_report["usedParagraphStyles"], hidden_report
    rejected("unmapped-visible-paragraph", "Hidden Cell Paragraph", bodies, mappings)
    scribus.mergeTableCells(1, 0, 1, 2, table)
    export_check(directory / "paragraphs-merged.epub", 1, True, {(1, 0): (1, 2)}, mappings,
                 expected_semantics, bodies, alignment)
    scribus.closeDoc()
    # Preserve the same bounded distances as ordinary EPUB paragraphs, including
    # RTL start/end indents, without changing native cell layout or text.
    for direction in (0, 1):
        spaced = ET.parse(paragraphs_path)
        definition = next(node for node in spaced.iter("ParagraphStyle") if node.get("Name") == "Cell Body")
        for key, value in {"LeftMargin": "18", "RightMargin": "7", "FirstIndent": "-4",
                           "GapBefore": "6", "GapAfter": "3", "Direction": str(direction)}.items():
            definition.set(key, value)
        source_metrics = directory / ("cell-spacing-%d.sla" % direction)
        spaced.write(source_metrics, encoding="UTF-8", xml_declaration=True)
        assert scribus.openDoc(str(source_metrics))
        publication = ("urn:apscribe:cell-spacing:%d" % direction, "Cell Spacing Proof %d" % direction, "en")
        left, right = (7, 18) if direction else (18, 7)
        css = ("margin-left:%.6fpt; margin-right:%.6fpt; text-indent:-4.000000pt; "
               "margin-top:6.000000pt; margin-bottom:3.000000pt") % (left, right)
        spacing = {(0, 0): [css], (1, 0): [css], (2, 0): [css], (2, 1): [css, None]}
        export_check(directory / ("spacing-%d.epub" % direction), 1, True, character_styles=mappings,
                     semantics=expected_semantics, paragraph_styles=bodies, cell_alignments=alignment, cell_spacing=spacing)
        saved_metrics = directory / ("spacing-%d-roundtrip.sla" % direction)
        scribus.saveDocAs(str(saved_metrics))
        scribus.closeDoc()
        assert scribus.openDoc(str(saved_metrics))
        exported = directory / ("spacing-%d-reopened.epub" % direction)
        export_check(exported, 1, True, character_styles=mappings, semantics=expected_semantics,
                     paragraph_styles=bodies, cell_alignments=alignment, cell_spacing=spacing)
        proof = os.environ.get("APSCRIBE_EPUB_TABLE_SPACING_PROOF_DIR")
        if proof:
            destination = Path(proof) / ("cell-spacing-%d.epub" % direction)
            assert destination.is_absolute() and destination.parent.is_dir() and not destination.exists()
            destination.write_bytes(exported.read_bytes())
        scribus.mergeTableCells(1, 0, 1, 2, table)
        export_check(directory / ("spacing-%d-merged.epub" % direction), 1, True, {(1, 0): (1, 2)},
                     mappings, expected_semantics, bodies, alignment, spacing)
        scribus.closeDoc()
    # Body mapping cannot bypass invalid distances, grids or empty list items.
    for name, attributes, fragment in (("invalid-indent", {"LeftMargin": "10001"}, "out-of-range"),
                                       ("mapped-grid", {"LineSpacingMode": "2"}, "Baseline-grid"),
                                       ("mapped-empty-list", {"Bullet": "1", "BulletStr": "•", "ParagraphEffectOffset": "2"}, "cell text")):
        altered = ET.parse(paragraphs_path)
        definition = next(node for node in altered.iter("ParagraphStyle") if node.get("Name") == "Cell Body")
        for key, value in attributes.items():
            definition.set(key, value)
        path = directory / (name + ".sla")
        altered.write(path, encoding="UTF-8", xml_declaration=True)
        assert scribus.openDoc(str(path))
        rejected(name, fragment, bodies, mappings)
        scribus.closeDoc()
    assert scribus.newDocument((595, 842), (20, 20, 20, 20), scribus.PORTRAIT,
                               1, scribus.UNIT_POINTS, scribus.PAGE_1, 0, 1)
    standalone = scribus.createTable(40, 40, 100, 100, 1, 1, "Standalone table")
    scribus.setCellText(0, 0, "Not yet rankable", standalone)
    rejected("standalone", "cannot be preserved")
    scribus.closeDoc()

print("EPUB_ANCHORED_TABLES_PASSED", flush=True)
