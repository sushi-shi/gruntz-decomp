"""The aligned whole-function listing and its classes of difference."""

import unittest
from unittest.mock import patch

from gruntz.walls import semdiff
from gruntz.walls.semdiff import Line
from gruntz.walls.wholediff import (Structure, against, against_lines, align,
                                    beside_the_score, counts, differing, instructions,
                                    listing, structural, structure, summary, tally)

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

    def test_the_second_line_of_a_long_instruction_is_none(self):
        self.assertEqual([x.text for x in side("mov DWORD PTR [esp+0x30],0x1", "00", "ret")],
                         ["mov DWORD PTR [esp+0x30],0x1", "ret"])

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

    def test_beside_the_score_stands_how_many_differ(self):
        ours, retail = ([Line(0, "push ebx", None), Line(4, f"mov eax,DWORD PTR [esp+{at}]", None),
                         Line(8, "ret", None)] for at in ("0x8", "0xc"))
        with patch.object(semdiff, "pair_objects"), \
                patch.object(semdiff, "function_lines", return_value=(ours, retail)):
            self.assertEqual(beside_the_score("u", {ME: 99.9973}), {
                ME: "1 of 3 instruction(s) differ; structure: the same"})
            self.assertEqual(beside_the_score("u", {ME: 1.0}), {
                ME: "3/3 aligned, 2 the same; structure: the same"})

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


class Structures(unittest.TestCase):
    RETAIL = ("test eax,eax", "je 0x14", ("call 0x0", "?G@@YAXXZ"), "mov eax,0x1", "ret",
              "xor eax,eax", "ret")

    def of(self, *ours):
        return structure(align(side(*ours), side(*self.RETAIL)))

    def test_registers_and_slots_do_not_count(self):
        rows = align(side("mov eax,DWORD PTR [esp+0x8]", "push esi", "ret"),
                     side("mov ecx,DWORD PTR [esp+0xc]", "push edi", "ret"))
        self.assertEqual(structure(rows), Structure(0, 0, 0))
        self.assertEqual(str(structure(rows)), "structure: the same")
        self.assertEqual(len(differing(rows)), 2)
        self.assertEqual(differing(structural(rows)), [])

    def test_a_jump_to_another_place(self):
        self.assertEqual(self.of("test eax,eax", "je 0xc", *self.RETAIL[2:]), Structure(0, 1, 0))

    def test_blocks_that_changed_place(self):
        found = self.of("test eax,eax", "jne 0xc", "xor eax,eax", "ret", ("call 0x0", "?G@@YAXXZ"),
                        "mov eax,0x1", "ret")
        self.assertEqual(found.instructions, 3)        # the jump, and the block of two
        self.assertEqual(found.order, 2)               # the jump's condition, one exit

    def test_an_operand_and_a_call_of_another_function_count(self):
        found = self.of(*self.RETAIL[:2], ("call 0x0", "?H@@YAXXZ"), "mov eax,0x2",
                        *self.RETAIL[4:])
        self.assertEqual(found, Structure(2, 0, 1))


class AgainstTheTree(unittest.TestCase):
    RETAIL = ("push ebx", "mov eax,DWORD PTR [esi+0x10]", "add ecx,0x8", "mov edx,edi", "ret")

    def held(self, tree, trial):
        retail = side(*self.RETAIL)
        return against(align(side(*tree), retail), align(side(*trial), retail))

    def test_fixed_added_and_still_different_rows(self):
        tree = ("push ebx", "mov ecx,DWORD PTR [esi+0x10]", "add ecx,0x4", "mov edx,edi", "ret")
        trial = ("push ebx", "mov eax,DWORD PTR [esi+0x10]", "add ecx,0x6", "mov edx,ebx", "ret")
        found = self.held(tree, trial)
        self.assertEqual([row.retail.addr for row in found.fixed], [4])
        self.assertEqual([row.retail.addr for row in found.added], [12])
        self.assertEqual(found.both, 1)
        lines = against_lines(found)
        self.assertIn("fixes 1, adds 1, 1 differ in both", lines[0])
        self.assertEqual([line[0] for line in lines[1:]], [" ", "R", " ", "R"])
        self.assertEqual(len(against_lines(found, rows=False)), 1)

    def test_an_instruction_only_we_have_is_known_by_its_text(self):
        tree = (*self.RETAIL[:2], "cdq", *self.RETAIL[2:])
        trial = (*self.RETAIL[:3], "cdq", "nop", *self.RETAIL[3:])
        found = self.held(tree, trial)
        self.assertEqual((found.fixed, found.both), ([], 1))
        self.assertEqual([row.ours.text for row in found.added], ["nop"])
        found = self.held(tree, self.RETAIL)
        self.assertEqual([row.ours.text for row in found.fixed], ["cdq"])

    def test_a_moved_instruction_is_one_row(self):
        trial = ("push ebx", "add ecx,0x8", "mov eax,DWORD PTR [esi+0x10]", "mov edx,edi", "ret")
        found = self.held(self.RETAIL, trial)
        self.assertEqual([row.mark for row in found.added], ["O"])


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
