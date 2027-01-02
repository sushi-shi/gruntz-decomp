"""The cost of an inline body from the operators the front end writes, and the
budget that a call misses."""

import os
from pathlib import Path
import tempfile
import unittest

from gruntz.walls import inline_cost, inline_solve

TRACE = """begin
file G:\\include\\Foo.h
op 5b 0
op 53 3
op 26 3
op 30 4
function a4 3 get
file G:\\src\\Foo.cpp
op 53 9
op 26 10
op 32 10
op 4b 10
function b7 4 Set
end
"""


def site(symbol, cb, budget, remaining, expanded, depth=1, key=0, owner="root"):
    return dict(symbol=symbol, owner=owner, depth=depth, allow=8, budget=budget,
                remaining=remaining, cb=cb, running=0, args_match=True, admitted=expanded,
                charged=expanded, expanded=expanded, budget_allows=expanded, key=key, line=3)


class Costs(unittest.TestCase):
    def test_the_operators_of_each_function_by_line(self):
        found = inline_cost.parse(TRACE)
        self.assertEqual(sorted(found), [0xA4, 0xB7])
        get, put = found[0xA4], found[0xB7]
        # the first operator stands in front of the function and does not count
        self.assertEqual((get.name, get.total, [(x.line, x.cost) for x in get.lines]),
                         ("get", 3, [(3, 2), (4, 1)]))
        self.assertEqual([(x.file, x.line, x.operators) for x in put.lines],
                         [("G:\\src\\Foo.cpp", 9, (0x53,)),
                          ("G:\\src\\Foo.cpp", 10, (0x26, 0x32, 0x4B))])

    def test_an_incomplete_or_refused_trace_is_an_error(self):
        for text in (TRACE.replace("end\n", ""), "refused c1xx.dll differs at a hook site\n",
                     TRACE.replace("b7 4 Set", "b7 5 Set")):
            with self.subTest(text=text[-30:]), self.assertRaises(ValueError):
                inline_cost.parse(text)

    def test_the_lines_say_the_operators(self):
        lines = inline_cost.cost_lines(inline_cost.parse(TRACE)[0xB7])
        self.assertEqual(lines[2].split()[:2], ["3", "Foo.cpp:10"])
        self.assertEqual(lines[3].split(), ["name", "=", ";"])
        self.assertIn("1 more lines", inline_cost.cost_lines(
            inline_cost.parse(TRACE)[0xB7], limit=1)[-1])


class Misses(unittest.TestCase):
    # a caller of cost 600: 1200 for a body of 900 and one of 301
    ROOT = dict(symbol="root", cb=600, initial_budget=1200, sites=[
        site("big", 900, 1200, 2, True), site("late", 301, 300, 1, False)])

    def model(self):
        return inline_solve.Model.build(self.ROOT)

    def test_which_site_accounts_for_a_call(self):
        self.assertEqual(inline_cost.missing(self.ROOT, ["late"], []), [(1, "E")])
        self.assertEqual(inline_cost.missing(self.ROOT, ["late"], ["big", "late"]), [(0, "K")])
        self.assertEqual(inline_cost.missing(self.ROOT, ["late"], ["late"]), [])

    def test_the_smallest_change_that_turns_it(self):
        self.assertEqual(inline_cost.turn(self.model(), 1, None), inline_cost.Turn(1, 0))
        self.assertEqual(inline_cost.turn(self.model(), 1, "late"), inline_cost.Turn(-1, 0))
        # with 300 more the first is a call, and the second has room
        self.assertEqual(inline_cost.turn(self.model(), 0, "big"), inline_cost.Turn(301, 1))


@unittest.skipUnless(os.environ.get("MSVC_DIR"), "requires the pinned VC5 environment")
class Compiler(unittest.TestCase):
    SOURCE = """struct Node { int x; int Get() { return x; } };
inline void Set(Node* n, int v)
{
    if (v == 0)
        n->x = v;
}
int Fn(Node* n, int v) { Set(n, v); return n->Get(); }
"""

    def test_the_operators_are_the_cost_that_the_back_end_weighs(self):
        from gruntz.tool import cl
        from gruntz.walls import inline_trace
        flags = ["/nologo", "/c", "/O2", "/MT"]
        with tempfile.TemporaryDirectory() as folder:
            source = Path(folder) / "control.cpp"
            source.write_text(self.SOURCE)
            plain, traced = (Path(folder) / f"{name}.obj" for name in ("plain", "traced"))
            cl.compile(source, plain, flags)
            found = inline_cost.compile_costs(source, flags, traced)
            self.assertEqual(inline_trace._comparable(plain.read_bytes()),
                             inline_trace._comparable(traced.read_bytes()))
            root, = inline_trace.parse(inline_trace.compile_traced(source, flags, plain))["roots"]
            self.assertEqual(found[root["key"]].total, root["cb"])
            self.assertEqual([found[x["key"]].total for x in root["sites"]],
                             [x["cb"] for x in root["sites"]])
            self.assertEqual([x["line"] for x in root["sites"]], [1, 1])
            lines = {x.line: [inline_cost.OPERATORS[op] for op in x.operators]
                     for x in found[root["sites"][0]["key"]].lines}
            self.assertEqual(lines[4][-6:], ["name", "load", "constant", "==", "if", "{"])


if __name__ == "__main__":
    unittest.main()
