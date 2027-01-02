"""Which edits change what the delink takes from an object."""

import os
from pathlib import Path
import tempfile
import unittest

from gruntz.delink import shapes


class Files(unittest.TestCase):
    def test_written_shapes_are_read_again(self):
        with tempfile.TemporaryDirectory() as work:
            path = Path(work) / "shapes.tsv"
            self.assertEqual(shapes.read(path), {})
            path.write_text(shapes.text({"b": "2", "a": "1"}))
            self.assertEqual(shapes.read(path), {"a": "1", "b": "2"})


@unittest.skipUnless(os.environ.get("MSVC_DIR"), "requires the pinned VC5 environment")
class Objects(unittest.TestCase):
    SOURCE = """extern int g, h;
extern float f;
extern void One();
extern void Two();
inline void Call() { One(); }
float Scale(float x) { Call(); g = 1; return x * 0.25f; }
int Plain(int x) { One(); return x + h; }
"""

    def digest(self, **changes) -> str:
        from gruntz.tool import cl
        text = self.SOURCE
        for before, after in changes.values():
            self.assertIn(before, text)
            text = text.replace(before, after)
        with tempfile.TemporaryDirectory() as work:
            source, out = Path(work) / "a.cpp", Path(work) / "a.obj"
            source.write_text(text)
            cl.compile(source, out, ["/nologo", "/c", "/O2", "/MT"])
            return shapes.digest(out.read_bytes())

    def test_what_changes_the_shape(self):
        plain = self.digest()
        self.assertEqual(plain, self.digest())
        # an edit of a function that reads no constant of the pool
        self.assertEqual(plain, self.digest(a=("return x + h;", "Two(); return x - h * 3;")))
        # another constant
        self.assertNotEqual(plain, self.digest(a=("0.25f", "0.5f")))
        # one reference more in the function that reads the constant: retail's can
        # no longer be paired with them
        self.assertNotEqual(plain, self.digest(a=("g = 1;", "g = 1; h = 2;")))


if __name__ == "__main__":
    unittest.main()
