"""The aligned whole-function listing and its classes of difference."""

import unittest

from gruntz.walls.semdiff import Line
from gruntz.walls.wholediff import (align, counts, instructions, listing, summary,
                                    tally)

ME = "?Fn@C@@QAEHXZ"


def side(*rows):
    """Instructions of four bytes each; a row is `text` or `(text, referent)`."""
    lines = [Line(4 * n, *(row if isinstance(row, tuple) else (row, None)))
             for n, row in enumerate(rows)]
    return instructions(lines, ME)


def marks(ours, retail):
    return "".join(row.mark for row in align(ours, retail))


class Classes(unittest.TestCase):
    def test_the_same_function_has_no_difference(self):
        body = side("push esi", ("call 0x9", "?G@@YAXXZ"), "ret")
        self.assertEqual(summary(align(body, body)), "no difference")

    def test_registers_slots_and_operands(self):
        ours = side("mov eax,DWORD PTR [esi+0x10]", "mov ecx,DWORD PTR [esp+0x8]",
                    "add ecx,0x4", "ret")
        retail = side("mov ecx,DWORD PTR [esi+0x10]", "mov ecx,DWORD PTR [esp+0xc]",
                      "add ecx,0x8", "ret")
        self.assertEqual(marks(ours, retail), "RSV ")

    def test_the_tally_counts_partners_and_the_same(self):
        ours = side("push ebx", "mov eax,esi", "cdq", "nop", "ret")
        retail = side("push ebx", "mov ecx,esi", "ret")
        found = tally(align(ours, retail))
        self.assertEqual(found, (3, 2, 5))
        self.assertEqual(str(found), "3/5 aligned, 2 the same")

    def test_call_targets_and_other_referents(self):
        ours = side(("call 0x9", "?G@@YAXXZ"), ("push 0x0", "??_C@one"), "ret")
        retail = side(("call 0x9", "?H@@YAXXZ"), ("push 0x0", "??_C@two"), "ret")
        self.assertEqual(marks(ours, retail), "CG ")

    def test_a_self_call_has_a_relocation_on_one_side_only(self):
        self.assertEqual(marks(side(("call 0x5", ME), "ret"), side("call 0x0", "ret")), "  ")

    def test_a_switch_table_moves_with_the_size_of_the_function(self):
        self.assertEqual(marks(side(("jmp DWORD PTR [ecx*4+0x40]", ME), "ret"),
                               side(("jmp DWORD PTR [ecx*4+0x80]", ME), "ret")), "  ")

    def test_an_instruction_that_changed_place_is_order_and_counts_once(self):
        ours = side("push ebx", "xor eax,eax", "mov ecx,esi", "mov edx,edi", "ret")
        retail = side("push ebx", "mov ecx,esi", "mov edx,edi", "xor eax,eax", "ret")
        rows = align(ours, retail)
        self.assertEqual("".join(row.mark for row in rows), " O  O ")
        self.assertEqual(rows[1].elsewhere, 12)
        self.assertEqual(rows[4].elsewhere, 4)
        self.assertEqual(counts(rows)["O"], 1)

    def test_one_sided_instructions_keep_each_side_in_its_order(self):
        ours = side("push ebx", "cdq", "ret")
        retail = side("push ebx", "nop", "ret")
        rows = align(ours, retail)
        self.assertEqual(sorted(row.mark for row in rows), [" ", " ", "<", ">"])
        self.assertEqual([row.retail.addr for row in rows if row.retail], [0, 4, 8])
        self.assertEqual([row.ours.addr for row in rows if row.ours], [0, 4, 8])


class Branches(unittest.TestCase):
    def test_a_branch_is_compared_by_where_it_leads(self):
        # retail has one instruction more above the same destination
        ours = side("test eax,eax", "je 0xc", "inc ecx", "ret")
        retail = side("test eax,eax", "je 0x10", "cdq", "inc ecx", "ret")
        self.assertEqual(marks(ours, retail), "  >  ")

    def test_another_destination_or_condition_is_a_difference(self):
        ours = side("test eax,eax", "je 0xc", "inc ecx", "ret")
        self.assertEqual(marks(ours, side("test eax,eax", "je 0x8", "inc ecx", "ret")), " B  ")
        self.assertEqual(marks(ours, side("test eax,eax", "jne 0xc", "inc ecx", "ret")), " B  ")


class Listing(unittest.TestCase):
    def test_context_shows_only_the_surroundings(self):
        ours = side(*["nop"] * 6, "add ecx,0x4", *["nop"] * 6)
        retail = side(*["nop"] * 6, "add ecx,0x8", *["nop"] * 6)
        rows = align(ours, retail)
        self.assertEqual(len(listing(rows)), 13)
        lines = listing(rows, 1)
        self.assertEqual([line[0] for line in lines], [" ", " ", "V", " ", " "])
        self.assertEqual((lines[0].strip(), lines[-1].strip()), ("...", "..."))
        self.assertTrue(lines[1].endswith("="))


if __name__ == "__main__":
    unittest.main()
