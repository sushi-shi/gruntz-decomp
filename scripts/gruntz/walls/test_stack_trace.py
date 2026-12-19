"""Verify the stack observer on synthetic records and an ordinary VC5 object."""

import os
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

from gruntz.walls import inline_trace, stack_trace


SAMPLE = """begin
main 10000 cb=20
stack 5 2 1 ?sample@@YAXH@Z
slot 0 4 0 0 1 | 1 2
slot 1 8 6 2 3 | 0 1 2 3
home 0 5 4 8 1 2 _arg
home 1 3 4 8 2 ff ?
home 2 4 4 -8 3 8 _size
home 3 4 8 -8 3 9 _cell
home 4 5 4 0 1 5 _value
stack-end
end
"""


class StackRecords(unittest.TestCase):
    def test_group_by_observed_assignment(self):
        root, = stack_trace.parse(SAMPLE)
        self.assertEqual(root["symbol"], "?sample@@YAXH@Z")
        arg, slot = root["slots"]
        self.assertEqual(arg["members"], [0, 1])
        self.assertTrue(arg["fixed"])
        self.assertEqual(slot, dict(offset=-8, size=8, refs=6, fixed=False,
                                    members=[2, 3], blocked=[0, 1, 2, 3]))
        self.assertEqual([v["slot"] for v in root["values"]], [0, 0, 1, 1, None])
        self.assertEqual(root["values"][1]["handle"], 255)
        self.assertIsNone(root["values"][1]["name"])
        self.assertIsNone(root["values"][4]["offset"])

    def test_incomplete_or_contradictory_observations(self):
        for old, new in (("begin", ""), ("stack-end", ""), ("5 2 1", "5 3 1"),
                         ("slot 0", "slot 1"), ("home 3", "home 1"),
                         ("2 3 |", "2 4 |"), ("2 3 |", "2 2 3 |"),
                         ("2 3 |", "2 |"), ("| 1 2", "| 1 5"),
                         ("8 -8 3", "8 -12 3")):
            with self.subTest(old=old, new=new), self.assertRaises(ValueError):
                stack_trace.parse(SAMPLE.replace(old, new))

    def test_reject_inline_overrides(self):
        with self.assertRaisesRegex(ValueError, "unmodified"):
            inline_trace.compile_traced(Path("a.cpp"), [], Path("a.obj"), rules=[], stack=True)


@unittest.skipUnless(os.environ.get("MSVC_DIR"), "requires the pinned VC5 environment")
class StackCompiler(unittest.TestCase):
    def test_observe_local_without_changing_the_object(self):
        from gruntz.tool import cl
        with tempfile.TemporaryDirectory() as work:
            directory = Path(work)
            src = directory / "sample.cpp"
            src.write_text("""
struct Cell { int x, y; };
extern void visit(Cell*);
int sample(int x, int y) {
    Cell point = {x, y};
    visit(&point);
    return point.x;
}
""")
            flags = ["/nologo", "/c", "/O2", "/MT"]
            plain, traced = directory / "plain.obj", directory / "traced.obj"
            cl.compile(src, plain, flags)
            with patch.dict(os.environ, {"GRUNTZ_C2_FORCE": "ignored.rules"}):
                text = inline_trace.compile_traced(src, flags, traced, stack=True)
                self.assertEqual(os.environ["GRUNTZ_C2_FORCE"], "ignored.rules")
            self.assertEqual(inline_trace._comparable(plain.read_bytes()),
                             inline_trace._comparable(traced.read_bytes()))
            root, = stack_trace.parse(text)
            self.assertTrue(root["symbol"].startswith("?sample@"))
            point, = [v for v in root["values"] if v["name"] == "_point"]
            self.assertEqual(point["size"], 8)
            self.assertEqual(root["slots"][point["slot"]]["offset"], point["offset"])
