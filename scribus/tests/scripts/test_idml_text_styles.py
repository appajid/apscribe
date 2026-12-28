#!/usr/bin/env python3
"""Check imported named text styles, inheritance and editable assignments.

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
source = output / "named-text-styles.idml"
styles = '''<idPkg:Styles>
  <RootCharacterStyleGroup>
    <CharacterStyleGroup Name="Type"><CharacterStyleGroup Name="Deep">
      <CharacterStyle Self="CharacterStyle/child" Name="Emphasis" Tracking="45">
        <Properties><BasedOn>CharacterStyle/base</BasedOn></Properties>
      </CharacterStyle>
      <CharacterStyle Self="CharacterStyle/base" Name="Type base" PointSize="17" Underline="true"/>
      <CharacterStyle Self="CharacterStyle/unused" Name="Unused type" PointSize="13"/>
    </CharacterStyleGroup></CharacterStyleGroup>
    <CharacterStyleGroup Name="Other">
      <CharacterStyle Self="CharacterStyle/other" Name="Emphasis" PointSize="21"/>
    </CharacterStyleGroup>
  </RootCharacterStyleGroup>
  <RootParagraphStyleGroup>
    <ParagraphStyleGroup Name="Text"><ParagraphStyleGroup Name="Deep">
      <ParagraphStyle Self="ParagraphStyle/child" Name="తెలుగు Body" LeftIndent="8">
        <Properties><BasedOn>ParagraphStyle/base</BasedOn></Properties>
      </ParagraphStyle>
      <ParagraphStyle Self="ParagraphStyle/base" Name="Body base" PointSize="18" SpaceAfter="7">
        <Properties><Leading type="unit">26</Leading></Properties>
      </ParagraphStyle>
      <ParagraphStyle Self="ParagraphStyle/unused" Name="Unused paragraph" PointSize="14"/>
    </ParagraphStyleGroup></ParagraphStyleGroup>
    <ParagraphStyleGroup Name="Other">
      <ParagraphStyle Self="ParagraphStyle/other" Name="తెలుగు Body" PointSize="23"/>
    </ParagraphStyleGroup>
  </RootParagraphStyleGroup>
</idPkg:Styles>'''


def frame(name, offset):
    return '''<TextFrame Self="%s" ParentStory="story-%s" ItemTransform="1 0 0 1 %d 0">
      <Properties><PathGeometry><GeometryPathType PathOpen="false"><PathPointArray>
        <PathPointType Anchor="0 0" LeftDirection="0 0" RightDirection="0 0"/>
        <PathPointType Anchor="180 0" LeftDirection="180 0" RightDirection="180 0"/>
        <PathPointType Anchor="180 80" LeftDirection="180 80" RightDirection="180 80"/>
        <PathPointType Anchor="0 80" LeftDirection="0 80" RightDirection="0 80"/>
      </PathPointArray></GeometryPathType></PathGeometry></Properties></TextFrame>''' % (name, name, offset)


def story(name, paragraph, character="", override=""):
    return '''<idPkg:Story><Story Self="story-%s"><ParagraphStyleRange AppliedParagraphStyle="%s">
      <CharacterStyleRange %s %s><Content>%s</Content></CharacterStyleRange>
      </ParagraphStyleRange></Story></idPkg:Story>''' % (
        name, paragraph, ('AppliedCharacterStyle="%s"' % character) if character else "", override, name
    )


design = '''<Document xmlns:idPkg="http://ns.adobe.com/AdobeInDesign/idml/1.0/">
  <idPkg:Styles src="Resources/Styles.xml"/>
  <idPkg:Spread><Spread><Page Self="page"/>%s</Spread></idPkg:Spread>%s</Document>''' % (
    "".join(frame(name, index * 185) for index, name in enumerate(("styled", "plain", "override", "duplicate"))),
    story("styled", "ParagraphStyle/child", "CharacterStyle/child")
    + story("plain", "ParagraphStyle/child")
    + story("override", "ParagraphStyle/child", "CharacterStyle/child", 'PointSize="11"')
    + story("duplicate", "ParagraphStyle/other", "CharacterStyle/other"),
)
with ZipFile(source, "w", ZIP_DEFLATED) as archive:
    archive.writestr("designmap.xml", design)
    archive.writestr("Resources/Styles.xml", '<idPkg:Styles xmlns:idPkg="http://ns.adobe.com/AdobeInDesign/idml/1.0/">'
                     + styles.removeprefix("<idPkg:Styles>").removesuffix("</idPkg:Styles>") + '</idPkg:Styles>')


def check():
    assert {"తెలుగు Body", "తెలుగు Body (2)", "Body base", "Unused paragraph"}.issubset(scribus.getParagraphStyles()), (
        "Paragraph styles inside nested groups were lost or merged", scribus.getParagraphStyles()
    )
    assert {"Emphasis", "Emphasis (2)", "Type base", "Unused type"}.issubset(scribus.getCharStyles()), (
        "Character styles inside nested groups were lost or merged", scribus.getCharStyles()
    )
    for name, paragraph, character, size in (
        ("styled", "తెలుగు Body", "Emphasis", 17),
        ("plain", "తెలుగు Body", None, 18),
        ("override", "తెలుగు Body", "Emphasis", 11),
        ("duplicate", "తెలుగు Body (2)", "Emphasis (2)", 21),
    ):
        assert scribus.getAllText(name) == name
        scribus.selectText(0, 1, name)
        assert scribus.getParagraphStyle(name) == paragraph, (name, "paragraph assignment")
        if character:
            assert scribus.getCharacterStyle(name) == character, (name, "character assignment", scribus.getCharacterStyle(name))
        assert abs(scribus.getFontSize(name) - size) < 0.01, (name, "font size", scribus.getFontSize(name))
        if character == "Emphasis":
            assert abs(scribus.getTracking(name) - 4.5) < 0.01, (name, "tracking")
        # Named fixed leading must survive, not turn into an auto-leading override.
        if name != "duplicate":
            assert abs(scribus.getLineSpacing(name) - 26) < 0.01, (name, "inherited leading", scribus.getLineSpacing(name))


assert scribus.openDoc(str(source)), "Named-style fixture did not import"
check()
saved = output / "named-text-styles.sla"
scribus.saveDocAs(str(saved))
scribus.closeDoc()
root = ET.parse(saved)
paragraphs = {style.get("Name"): style for style in root.iter("ParagraphStyle")}
characters = {style.get("Name"): style for style in root.iter("CharacterStyle")}
assert paragraphs["తెలుగు Body"].get("Parent") == "Body base", "Paragraph inheritance was flattened"
assert characters["Emphasis"].get("CParent") == "Type base", "Character inheritance was flattened"
assert characters["Emphasis"].get("Features") is None, "Inherited character effects were frozen"
assert "underline" in characters["Type base"].get("Features", ""), "Base underline was lost"
assert scribus.openDoc(str(saved)), "Imported named styles did not reopen"
check()
# Editing an imported base must update named-style users, not just a flattened
# snapshot. A local point-size override remains local.
scribus.createCharStyle(name="Type base", fontsize=19, features="underline")
scribus.selectText(0, 1, "styled")
assert abs(scribus.getFontSize("styled") - 19) < 0.01, "Imported style edit stayed cached until reopen"
scribus.selectText(0, 1, "override")
assert abs(scribus.getFontSize("override") - 11) < 0.01, "Live style edit erased local override"
edited = output / "edited-text-styles.sla"
scribus.saveDocAs(str(edited))
scribus.closeDoc()
assert scribus.openDoc(str(edited)), "Edited imported style did not reopen"
scribus.selectText(0, 1, "styled")
assert abs(scribus.getFontSize("styled") - 19) < 0.01, "Imported style edit did not persist"
scribus.selectText(0, 1, "override")
assert abs(scribus.getFontSize("override") - 11) < 0.01, "Style edit erased local override"
scribus.closeDoc()
print("IDML_TEXT_STYLES_PASSED", flush=True)
