"""Register traces must describe a complete, unmodified VC5 compile."""

import contextlib
import io
import os
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

from gruntz.walls import inline_trace, register_trace

SAMPLE = """begin
sym 00ebb580 ?root@@YAHH@Z
main 00ebb580 cb=27 handle=af flags=2a
regs ?root@@YAHH@Z
request 00c11000 183 1 122 -16 1
bind 00c11000 2 3
request 00c11050 182 1 121 0 3
bind 00c11050 7 3
regs ?empty@@YAHH@Z
end
"""


GLOBAL = """begin
value 1 7 4 901 _target\t
value 1 8 3 902 ?\t
priority 1 aa 4 4 3 5 7,0,4 8,0,2
priority 1 bb 3 3 6 6 7,16,-1
color 01 0 7 13 9 4 c02 4 6 7\t_target
near 7 8
color 01 7 7 13 9 4 c02 4,25 7,-2\t_target
color 02 0 8 8 3 -1 2c02\t?
split 8
value 2 9 3 902 ?\t
priority 2 aa 3 3 3 5 9,0,2
color 02 0 9 6 2 2 6c02 2 3\t?
near 9
color 02 2 9 6 2 2 6c02 2,0 3,30\t?
regs ?first@@YAHH@Z
regs ?second@@YAHH@Z
end
"""


class Colors(unittest.TestCase):
    def test_names_next_function_and_replays_block_terms(self):
        first, second = register_trace.parse(GLOBAL, colors=True)
        a, b, c = first["colors"]
        self.assertEqual(second["colors"], [])
        self.assertEqual((a["name"], a["label"], a["priority"], a["chosen"]),
                         ("_target", "target", 13, "esi"))
        self.assertEqual(a["candidates"], ["ebx", "ebp", "esi"])
        self.assertEqual(a["costs"], {"ebx": 25, "esi": -2})
        self.assertEqual(a["blocks"], [
            dict(block=1, factor=4, refs=4), dict(block=2, factor=3, refs=-1)
        ])
        self.assertIsNone(b["chosen"])
        self.assertIsNone(b["costs"])
        self.assertIsNone(c["name"])
        self.assertEqual(c["blocks"], [dict(block=1, factor=3, refs=2)])

    def test_rounds_neighbours_and_the_priority_of_the_whole_range(self):
        first, _ = register_trace.parse(GLOBAL, colors=True)
        a, b, c = first["colors"]
        self.assertEqual([x["round"] for x in (a, b, c)], [1, 1, 2])
        self.assertEqual(a["near"], [8])
        self.assertEqual(b["taken"], {"esi": "target"})
        self.assertEqual(c["taken"], {})                         # a new round
        self.assertEqual([(r["round"], r["split"], r["spilled"]) for r in first["rounds"]],
                         [(1, {8: "t902"}, {}), (2, {}, {})])
        # the piece of t902 weighs 6, all of it weighed 8
        self.assertEqual((c["label"], c["priority"], c["whole"]), ("t902", 6, 8))
        self.assertEqual((a["whole"], b["whole"]), (13, 8))

    def test_one_function_of_a_trace(self):
        found = register_trace.function_report(GLOBAL)
        self.assertEqual([x["group"] for x in found["colors"]], [7, 8, 9])
        self.assertEqual(register_trace.function_report("begin\nend\n")["colors"], [])

    def test_the_printed_allocation(self):
        first, _ = register_trace.parse(GLOBAL, colors=True)
        out = io.StringIO()
        with contextlib.redirect_stdout(out):
            register_trace._print_colors(first, True)
        text = out.getvalue()
        self.assertIn("priority 6 of 8", text)
        self.assertIn("taken before: esi by target", text)
        self.assertIn("round 1, split: t902 (8)", text)
        self.assertIn("b1=3-5:3 b2=6:3", text)

    def test_what_a_value_without_a_name_is_called(self):
        self.assertEqual(register_trace._label(13, 5, "?", "$10"), "0x10")
        self.assertEqual(register_trace._label(13, 5, "?", "&?g_x@@3HA#9"), "g_x")
        self.assertEqual(register_trace._label(3, 5, "?", ""), "t5")
        self.assertEqual(register_trace._label(4, 5, "_this", ""), "this")

    def test_omits_terms_from_an_earlier_split_range(self):
        split = GLOBAL.replace("priority 2 aa 3 3 3 5 9,0,2\n", "")
        first, _ = register_trace.parse(split, colors=True)
        self.assertIsNone(first["colors"][-1]["blocks"])

    def test_rejects_bad_group_or_missing_pass(self):
        for text in (GLOBAL.replace("color 01 7", "color 02 7"),
                     GLOBAL.replace("color 01 7", "color 01 6"),
                     GLOBAL.replace("4,25 7,-2", "1,25 7,-2"),
                     GLOBAL.replace("7,16,-1", "7,15,-1"),
                     GLOBAL.replace("end\n", "priority 3 ab 4 1 0 0 1,0,2\nend\n")):
            with self.subTest(text=text), self.assertRaises(ValueError):
                register_trace.parse(text, colors=True)

    def test_rejects_forced_inline_decisions(self):
        with self.assertRaisesRegex(ValueError, "unmodified inline pass"):
            inline_trace.compile_traced(Path("sample.cpp"), [], Path("sample.obj"),
                                        rules=[], colors=True)


class Requests(unittest.TestCase):
    def test_pairs_by_group_within_function(self):
        first, second = register_trace.parse(SAMPLE)
        self.assertEqual(first["symbol"], "?root@@YAHH@Z")
        a, b = first["requests"]
        self.assertEqual(a["group"], 183)
        self.assertEqual((a["before"], a["chosen"], a["after"]), ("eax", "ecx", "edx"))
        self.assertEqual(register_trace._operand(a), "memory -0x10")
        self.assertEqual(register_trace._operand(b), "symbol")
        self.assertIsNone(b["displacement"])
        self.assertEqual((b["before"], b["chosen"], b["after"]), ("edx", "esi", "edx"))
        self.assertEqual(second, dict(symbol="?empty@@YAHH@Z", requests=[]))

    def test_rejects_lost_or_mispaired_records(self):
        for text in (SAMPLE.rsplit("end", 1)[0], "begin\nend\n",
                     SAMPLE.replace("bind 00c11000", "bind 00c11050"),
                     SAMPLE.replace("bind 00c11000 2 3\n", ""),
                     SAMPLE.replace("bind 00c11050 7 3\n", ""),
                     SAMPLE.replace("regs ?root@@YAHH@Z\n", ""),
                     SAMPLE.replace("bind 00c11000 2", "bind 00c11000 9")):
            with self.subTest(text=text), self.assertRaises(ValueError):
                register_trace.parse(text)

    def verified(self, traced: bytes, built: bytes, untraced: bytes):
        """What `verified_compile` answers for these three objects."""
        with tempfile.TemporaryDirectory() as tmp:
            directory = Path(tmp)
            (directory / "sample.obj").write_bytes(built)
            out = directory / "traced.obj"
            out.write_bytes(traced)
            with patch("gruntz.graph.BASE_DIR", directory), \
                    patch.object(inline_trace, "unit_source", return_value=(Path("s.cpp"), [])), \
                    patch.object(inline_trace, "compile_traced", return_value=SAMPLE), \
                    patch("gruntz.tool.cl.compile",
                          lambda _src, place, _flags: place.write_bytes(untraced)), \
                    patch.object(inline_trace, "_comparable", side_effect=lambda obj: obj), \
                    contextlib.redirect_stderr(io.StringIO()) as said:
                _text, _src, _flags, against = inline_trace.verified_compile(
                    "sample", out, registers=True)
                return against.name, said.getvalue()

    def test_refuses_different_object_before_returning_trace(self):
        with self.assertRaisesRegex(SystemExit, "traced object differs"):
            self.verified(b"changed", b"built", b"plain")

    def test_a_tree_newer_than_the_build_is_compared_with_an_untraced_compile(self):
        self.assertEqual(self.verified(b"new", b"new", b"unused"), ("sample.obj", ""))
        name, said = self.verified(b"new", b"old", b"new")
        self.assertEqual(name, "traced.plain.obj")
        self.assertIn("newer than the build", said)


@unittest.skipUnless(os.environ.get("MSVC_DIR"), "requires the pinned VC5 environment")
class Selector(unittest.TestCase):
    def test_trace_matches_plain_compilation(self):
        from gruntz.tool import cl
        with tempfile.TemporaryDirectory() as tmp:
            directory = Path(tmp)
            src = directory / "sample.cpp"
            src.write_text("""
struct Node { int x, y, z; };
extern Node *root;
extern int emit(int, int, int);
int sample(Node *v) {
    return emit(root->x, v->y, v->z) + emit(v->x, root->y, root->z);
}
""")
            flags = ["/nologo", "/c", "/O2", "/MT"]
            plain, traced = directory / "plain.obj", directory / "traced.obj"
            cl.compile(src, plain, flags)
            with patch.dict(os.environ, {"GRUNTZ_C2_FORCE": "ignored.rules"}):
                text = inline_trace.compile_traced(src, flags, traced, colors=True)
                self.assertEqual(os.environ["GRUNTZ_C2_FORCE"], "ignored.rules")
            self.assertEqual(inline_trace._comparable(plain.read_bytes()),
                             inline_trace._comparable(traced.read_bytes()))
            root, = register_trace.parse(text, colors=True)
            self.assertTrue(root["symbol"].startswith("?sample@"))
            self.assertTrue(root["requests"])
            self.assertTrue(any(g["chosen"] for g in root["colors"]))
            self.assertTrue(any(g["label"] == "v" for g in root["colors"]))
            for group in root["colors"]:
                if group["chosen"]:
                    self.assertIn(group["chosen"], group["costs"])
                if group["blocks"] is not None:
                    self.assertEqual(group["priority"], sum(
                        row["factor"] * row["refs"] for row in group["blocks"]
                    ))


if __name__ == "__main__":
    unittest.main()
