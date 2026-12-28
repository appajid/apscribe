#!/usr/bin/env python3
"""PR #127 adaptation: actual Scripter calls, transforms, marks and persistence.

For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program.
"""
import math
from pathlib import Path
import tempfile
import xml.etree.ElementTree as ET

import scribus


def raises(error, function):
    try:
        function()
    except error:
        return
    raise AssertionError("Expected " + error.__name__)


def near(actual, expected):
    assert len(actual) == len(expected)
    assert all(math.isclose(a, b, abs_tol=0.02) for a, b in zip(actual, expected)), (actual, expected)


raises(Exception, scribus.updateDocument)
raises(Exception, lambda: scribus.getMark(0, "no-document"))
raises(Exception, lambda: scribus.getCharCoordinates(0, "no-document"))
raises(Exception, lambda: scribus.setMarkText(0, "value", "no-document"))
assert scribus.newDocument((595, 842), (20, 20, 20, 20), scribus.PORTRAIT,
                           1, scribus.UNIT_POINTS, scribus.PAGE_1, 0, 2)
frame = scribus.createText(80, 100, 250, 100, "Coordinate text")
scribus.setText("Hello text", frame)
scribus.setFontSize(12, frame)
coords = scribus.getCharCoordinates(0, frame)
assert coords[0] == 1 and coords[1] >= 80 and coords[2] >= 100
assert coords[3] == 0 and coords[4] > 0
assert scribus.getMark(0, frame) is None
scribus.selectObject(frame)
near(scribus.getCharCoordinates(0), coords)
assert scribus.getMark(0) is None
scribus.setUnit(scribus.UNIT_MILLIMETERS)
metric = scribus.getCharCoordinates(0, frame)
near(metric[1:], [x * 25.4 / 72 for x in coords[1:]])
scribus.setUnit(scribus.UNIT_POINTS)
for pos in (-1, 1000):
    raises(IndexError, lambda: scribus.getCharCoordinates(pos, frame))
    raises(IndexError, lambda: scribus.getMark(pos, frame))
    raises(IndexError, lambda: scribus.setMarkText(pos, "x", frame))
raises(ValueError, lambda: scribus.setMarkText(0, "x", frame))
image = scribus.createImage(350, 100, 80, 80, "Not text")
raises(scribus.WrongFrameTypeError, lambda: scribus.getCharCoordinates(0, image))
raises(scribus.WrongFrameTypeError, lambda: scribus.getMark(0, image))
raises(TypeError, lambda: scribus.updateDocument(1))

# Exact rotation about the documented default top-left origin: the returned
# box encloses the transformed caret, not the untransformed vertical segment.
scribus.rotateObjectAbs(90, frame)
rotated = scribus.getCharCoordinates(0, frame)
x0, y0 = scribus.getPosition(frame)
expected_x = x0 + coords[2] - 100
expected_y = y0 - (coords[1] - 80)
near(rotated[1:], (expected_x, expected_y, coords[4], 0))
scribus.rotateObjectAbs(0, frame)
near(scribus.getCharCoordinates(0, frame), coords)

# Moving a rotated group must move the child's returned canvas coordinates.
group = scribus.groupObjects([frame, image])
scribus.rotateObjectAbs(27, group)
before = scribus.getCharCoordinates(0, frame)
scribus.moveObject(15, 25, group)
after = scribus.getCharCoordinates(0, frame)
near(after[1:], (before[1] + 15, before[2] + 25, before[3], before[4]))

# Linked text uses story-wide positions and the actual page, not currentPage.
first = scribus.createText(40, 300, 120, 32, "Story first")
scribus.setText("word " * 100, first)
scribus.gotoPage(2)
second = scribus.createText(40, 60, 250, 600, "Story second")
scribus.linkTextFrames(first, second)
scribus.layoutTextChain(first)
pos = next(i for i in range(500) if scribus.getCharCoordinates(i, first)[0] == 2)
near(scribus.getCharCoordinates(pos, first), scribus.getCharCoordinates(pos, second))
scribus.gotoPage(1)
assert scribus.getCharCoordinates(pos, first)[0] == 2
overset = scribus.createText(400, 400, 20, 10, "Overset")
scribus.setText("too much text for this frame", overset)
raises(IndexError, lambda: scribus.getCharCoordinates(20, overset))
pasteboard = scribus.createText(-900, -900, 100, 100, "Pasteboard")
scribus.setText("x", pasteboard)
raises(ValueError, lambda: scribus.getCharCoordinates(0, pasteboard))

variable_frame = scribus.createText(40, 500, 300, 100, "Variable frame")
other = scribus.createText(40, 650, 300, 100, "Other occurrence")
variable = scribus.createVariable("ఎడిషన్", "First")
scribus.insertVariable(variable, variable_frame, 0)
scribus.insertVariable(variable, other, 0)
mark = scribus.getMark(0, variable_frame)
assert set(mark) == {"Type", "Text", "Label"} and mark["Type"] == 3 and mark["Text"] == "First"
value = "సంచిక — مراجعة & édition"
scribus.setMarkText(0, value, variable_frame)
assert scribus.getVariable(variable) == value
assert scribus.getMark(0, other)["Text"] == value
scribus.setMarkText(0, value, other)  # A no-op must not consume an Undo step.
scribus.undo()
assert scribus.getMark(0, other)["Text"] == "First"
scribus.redo()
assert scribus.getMark(0, other)["Text"] == value
scribus.insertVariable("document-title", variable_frame, 1)
raises(ValueError, lambda: scribus.setMarkText(1, "override", variable_frame))
scribus.updateDocument()
flip_frame = scribus.createText(400, 40, 150, 100, "Flipped text")
scribus.setText("Flip check", flip_frame)
flip_before = scribus.getCharCoordinates(0, flip_frame)

with tempfile.TemporaryDirectory(prefix="apscribe-text-mark-") as directory:
    path = Path(directory) / "marks.sla"
    scribus.saveDocAs(str(path))
    scribus.closeDoc()
    assert scribus.openDoc(str(path))
    assert scribus.getMark(0, other)["Text"] == value
    near(scribus.getCharCoordinates(0, frame), after)
    scribus.closeDoc()

    # Turn this generated user mark into a legacy free-text mark to exercise
    # the independent Undo path as well; never modify a user's SLA fixture.
    root = ET.parse(path)
    for mark in root.findall(".//Mark"):
        if mark.get("variableId") == variable:
            mark.attrib.pop("variableId")
    flip_nodes = [node for node in root.iter() if node.get("AutoName") == flip_frame]
    assert len(flip_nodes) == 1
    flip_nodes[0].set("FlippedHorizontal", "1")
    flip_nodes[0].set("FlippedVertical", "1")
    root.write(path, encoding="UTF-8", xml_declaration=True)
    assert scribus.openDoc(str(path))
    near(scribus.getCharCoordinates(0, flip_frame)[1:],
         (550 - (flip_before[1] - 400), 140 - (flip_before[2] - 40) - flip_before[4],
          flip_before[3], flip_before[4]))
    legacy_before = scribus.getMark(0, other)["Text"]
    assert legacy_before == value, (legacy_before, value)
    scribus.setMarkText(0, "Legacy replacement", other)
    assert scribus.getMark(0, variable_frame)["Text"] == "Legacy replacement"
    scribus.setMarkText(0, "Legacy replacement", variable_frame)
    scribus.undo()
    assert scribus.getMark(0, other)["Text"] == value, (scribus.getMark(0, other), value)
    scribus.redo()
    assert scribus.getMark(0, other)["Text"] == "Legacy replacement"
    scribus.saveDocAs(str(path))
    scribus.closeDoc()
    assert scribus.openDoc(str(path))
    assert scribus.getMark(0, other)["Text"] == "Legacy replacement"
    scribus.closeDoc()

print("TEXT_MARK_API_PASSED", flush=True)
