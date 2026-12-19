"""Register traces must describe a complete, unmodified VC5 compile."""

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

    def test_refuses_different_object_before_returning_trace(self):
        with tempfile.TemporaryDirectory() as tmp:
            directory = Path(tmp)
            (directory / "sample.obj").write_bytes(b"built")
            traced = directory / "traced.obj"
            traced.write_bytes(b"changed")
            with patch("gruntz.graph.BASE_DIR", directory), \
                    patch.object(inline_trace, "unit_source", return_value=(Path("s.cpp"), [])), \
                    patch.object(inline_trace, "compile_traced", return_value=SAMPLE), \
                    patch.object(inline_trace, "_comparable", side_effect=lambda obj: obj):
                with self.assertRaisesRegex(SystemExit, "traced object differs"):
                    inline_trace.verified_compile("sample", traced, registers=True)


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
                text = inline_trace.compile_traced(src, flags, traced, registers=True)
                self.assertEqual(os.environ["GRUNTZ_C2_FORCE"], "ignored.rules")
            self.assertEqual(inline_trace._comparable(plain.read_bytes()),
                             inline_trace._comparable(traced.read_bytes()))
            root, = register_trace.parse(text)
            self.assertTrue(root["symbol"].startswith("?sample@"))
            self.assertTrue(root["requests"])


if __name__ == "__main__":
    unittest.main()
