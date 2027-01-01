"""The token view of C++ text."""

import unittest

from gruntz.core.cxx import tokens


class Tokens(unittest.TestCase):
    def test_spacing_comments_and_line_breaks_do_not_count(self):
        self.assertEqual(tokens("int f(int a,\n      int b) { // why\n    return a+b; /* x\n y */ }"),
                         tokens("int f(int a, int b) {\n  return a + b;\n}\n"))

    def test_what_a_compiler_tells_apart_stays_apart(self):
        for one, other in (("a + +b", "a ++b"), ("X<Y<int> >", "X<Y<int>>"),
                           ('f("a  b")', 'f("a b")'), ("int a", "inta"),
                           ("x = '\\'' ;", "x = '\"' ;"), ("a - 1", "a - 2")):
            self.assertNotEqual(tokens(one), tokens(other), (one, other))

    def test_a_comment_marker_in_a_literal_is_text(self):
        self.assertEqual(tokens('p("http://x"); g();'),
                         ["p", "(", '"http://x"', ")", ";", "g", "(", ")", ";"])

    def test_a_directive_ends_at_its_line(self):
        self.assertNotEqual(tokens("#define A 1\nf();"), tokens("#define A 1 f();"))
        self.assertEqual(tokens("#define A \\\n  1\nf();"), tokens("  #define  A 1 // one\nf();"))

    def test_fragments(self):
        self.assertEqual(tokens('x = "open\ny'), ["x", "=", '"open', "y"])
        self.assertEqual(tokens("a /* open"), ["a"])
        self.assertEqual(tokens("1.5e-3f 0x1F .5"), ["1.5e-3f", "0x1F", ".5"])


if __name__ == "__main__":
    unittest.main()
