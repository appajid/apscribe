#!/usr/bin/env python3
"""Verify readable IDML master names and facing assignments using generated files.

For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program. Following this notice may exist
a copyright and/or license notice that predates the release of Scribus 1.3.2
for which a new license (GPL+exception) is in place.
"""

import os
from pathlib import Path
from xml.etree import ElementTree as ET
from zipfile import ZipFile, ZIP_DEFLATED

import scribus


output = Path(os.environ["SCRIBUS_TEST_OUTPUT_DIR"])
output.mkdir(parents=True, exist_ok=True)


def master(spread_id, attributes, reverse=False, single=False):
    pages = [("left", -80), ("right", 0)] if not single else [("only", 0)]
    if reverse:
        pages.reverse()
    page_xml = "".join(
        '<Page Self="%s-%s" ItemTransform="1 0 0 1 %d -30"/>'
        % (spread_id, side, x) for side, x in pages
    )
    return '<idPkg:MasterSpread><MasterSpread Self="%s" %s>%s</MasterSpread></idPkg:MasterSpread>' % (
        spread_id, attributes, page_xml
    )


def fixture(case, facing, masters, applications):
    source = output / (case + ".idml")
    pages = "".join(
        '<Page Self="doc-%d" AppliedMaster="%s" ItemTransform="1 0 0 1 0 -30"/>' % (i, value)
        for i, value in enumerate(applications)
    )
    design = '''<Document xmlns:idPkg="http://ns.adobe.com/AdobeInDesign/idml/1.0/">
      <idPkg:Preferences><DocumentPreference PageWidth="80" PageHeight="60" FacingPages="%s"/>
      <MarginPreference Top="0" Left="0" Right="0" Bottom="0" ColumnCount="1" ColumnGutter="0"/>
      </idPkg:Preferences>%s<idPkg:Spread><Spread Self="doc-spread">%s</Spread></idPkg:Spread>
      </Document>''' % (str(facing).lower(), "".join(masters), pages)
    with ZipFile(source, "w", ZIP_DEFLATED) as archive:
        archive.writestr("designmap.xml", design)
    return source


def check(case, facing, masters, applications, expected, sides):
    source = fixture(case, facing, masters, applications)
    assert scribus.openDoc(str(source)), "Could not import " + case
    assert scribus.pageCount() == len(expected), "Page count changed: " + case
    for page, name in enumerate(expected, 1):
        assert scribus.getMasterPage(page) == name, (case, page, scribus.getMasterPage(page), name)
    assert set(sides).issubset(scribus.masterPageNames()), "Readable masters missing: " + case
    saved = output / (case + ".sla")
    scribus.saveDocAs(str(saved))
    scribus.closeDoc()
    root = ET.parse(saved)
    saved_masters = {page.get("PageName"): page for page in root.iter("MasterPage")}
    for name, side in sides.items():
        assert saved_masters[name].get("LeftPage") == str(side), (case, name, "wrong side")
    assert scribus.openDoc(str(saved)), "Could not reopen " + case
    for page, name in enumerate(expected, 1):
        assert scribus.getMasterPage(page) == name, (case, page, "assignment lost on reopen")
    assert set(sides).issubset(scribus.masterPageNames()), "Names lost on reopen: " + case
    scribus.closeDoc()


left, right = "A-Master — L", "A-Master — R"
check("named-facing", True,
      [master("ub9", 'Name="A-Master" NamePrefix="A" BaseName="Master"')],
      ["ub9"] * 3, [right, left, right], {left: 1, right: 0})
# Side assignment follows page geometry, not the lexical order of internal IDs
# or the order in which the two pages occur in XML.
check("reversed-facing", True,
      [master("ube", 'Name="A Master"', reverse=True)],
      ["ube"] * 3, ["A Master — R", "A Master — L", "A Master — R"],
      {"A Master — L": 1, "A Master — R": 0})
check("prefix-base-fallback", True,
      [master("internal", 'NamePrefix="B" BaseName="తెలుగు"')],
      ["internal"] * 2, ["B-తెలుగు — R", "B-తెలుగు — L"],
      {"B-తెలుగు — L": 1, "B-తెలుగు — R": 0})
# Equal labels from different source IDs must not overwrite one another or
# steal the other spread's document-page assignments.
check("colliding-names", True,
      [master("first", 'Name="A-Master"'), master("second", 'Name="A-Master"')],
      ["first", "second", "second", "first"],
      [right, left + " (2)", right + " (2)", left],
      {left: 1, right: 0, left + " (2)": 1, right + " (2)": 0})
# A one-page parent has no invented facing suffix, even in a facing document.
check("single-in-facing", True,
      [master("cover", 'Name="C-Cover"', single=True)],
      ["cover"] * 3, ["C-Cover"] * 3, {"C-Cover": 0})
check("single-page", False,
      [master("title", 'Name="Title page"', single=True)],
      ["title"] * 2, ["Title page"] * 2, {"Title page": 0})
check("unnamed-fallback", False, [master("internal-id", "", single=True)],
      ["internal-id"], ["Imported Master"], {"Imported Master": 0})
# A spread wider than an ordinary pair must have distinct numbered names,
# rather than falsely labelling every page L or R. Full multi-page/RTL mapping
# is not introduced by this naming fix.
multi = '<idPkg:MasterSpread><MasterSpread Self="wide" Name="D-Foldout">' + "".join(
    '<Page Self="wide-%d" ItemTransform="1 0 0 1 %d -30"/>' % (i, i * 80)
    for i in range(3)
) + '</MasterSpread></idPkg:MasterSpread>'
check("multi-page-names", False, [multi], ["wide"], ["D-Foldout — 1"],
      {"D-Foldout — 1": 0, "D-Foldout — 2": 0, "D-Foldout — 3": 0})

print("IDML_MASTER_NAMES_PASSED", flush=True)
