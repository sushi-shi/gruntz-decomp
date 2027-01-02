"""When the target objects count as new, and what a failed delink says."""

import contextlib
import io
import tempfile
import unittest
from pathlib import Path
from types import SimpleNamespace
from unittest import mock

from gruntz.delink import run as delink
from gruntz.tool import ToolError

TABLE = ("// a comment\n"
         "function_rva\ttarget_rva\tsite_rva\towner\taddend\toccurrences\tprovenance\n"
         "0x00001000\t0x00002020\t0x00001010\t_s_table$S\t0x20\t1\tloop bound\n"
         "0x00003000\t0x00004fff\t0x00003010\t_s_codes$S\t0xffffffff\t1\tone before\n")


class Labels(unittest.TestCase):
    def setUp(self):
        root = Path(self.enterContext(tempfile.TemporaryDirectory()))
        self.bindings, self.raw = root / "bindings.tsv", root / "named"
        self.aliases, self.target = root / "reloc_referents.tsv", root / "target"
        self.bindings.write_text("one\n")
        self.aliases.write_text(TABLE)
        for name, value in (("BINDINGS", self.bindings), ("RELOC_ALIASES", self.aliases),
                            ("LABELS", root / ".labels"), ("TARGET_DIR", self.target)):
            self.enterContext(mock.patch.object(delink, name, value))
        self.now = {"u": "one"}
        self.enterContext(mock.patch.object(delink.shapes, "TAKEN", root / ".shapes"))
        self.enterContext(mock.patch.object(delink.shapes, "every", lambda: dict(self.now)))
        self.enterContext(mock.patch.object(
            delink.shapes, "shapes", lambda units: {unit: self.now[unit] for unit in units}))
        self.model = SimpleNamespace(
            functions=[], data=[SimpleNamespace(rva=0x2000, name="_s_rows$S"),
                                SimpleNamespace(rva=0x5000, name="_s_codes$S")])

    def run_delink(self, error=None):
        def cut(*_args, **_options):
            if error:
                raise ToolError(error)
            self.raw.mkdir(exist_ok=True)
            (self.raw / "u.c.obj").write_bytes(b"object")
            return ""
        with mock.patch.object(delink.pdb_synth, "synth", lambda _m: {"pdb": "x"}), \
                mock.patch.object(delink.pdb_synth, "retail",
                                  lambda: SimpleNamespace(pe=SimpleNamespace(path="exe"))), \
                mock.patch.object(delink.data_manifest, "generate", lambda _m: None), \
                mock.patch.object(delink, "units", lambda _m: ["u"]), \
                mock.patch("gruntz.tool.delinker.delink", cut), \
                contextlib.redirect_stdout(io.StringIO()):
            delink.run(self.model, target_dir=self.target, delink_dir=self.raw)

    def test_only_a_finished_delink_makes_the_labels_current(self):
        self.assertFalse(delink.up_to_date())
        self.run_delink()
        self.assertTrue(delink.up_to_date())
        self.bindings.write_text("two\n")
        self.assertFalse(delink.up_to_date())
        with self.assertRaises(ToolError):
            self.run_delink("boom")
        self.assertFalse(delink.up_to_date())      # still, with nothing edited
        self.run_delink()
        self.assertTrue(delink.up_to_date())
        self.aliases.write_text(TABLE + "\n")
        self.assertFalse(delink.up_to_date())

    def test_a_constant_that_changed_asks_for_another_delink(self):
        self.run_delink()
        self.assertTrue(delink.up_to_date(["u"]))
        self.now["u"] = "two"
        self.assertFalse(delink.up_to_date(["u"]))
        self.assertTrue(delink.up_to_date())                # no unit asked about
        self.run_delink()
        self.assertTrue(delink.up_to_date(["u"]))

    def test_a_failed_delink_forgets_the_labels_it_had(self):
        self.run_delink()
        with self.assertRaises(ToolError):
            self.run_delink("boom")
        self.assertFalse(delink.up_to_date())

    def test_an_absent_owner_is_one_line_with_its_row_and_new_name(self):
        with self.assertRaises(ToolError) as stop:
            self.run_delink("vostok-delinker failed (rc=1):\n"
                            "Error: relocation alias owner is absent: _s_table$S")
        said = str(stop.exception)
        self.assertNotIn("\n", said)
        self.assertIn("reloc_referents.tsv:3: no label defines _s_table$S", said)
        self.assertIn("0x2000 is called _s_rows$S now", said)

    def test_an_addend_below_the_start(self):
        said = delink.explain("relocation alias owner is absent: _s_codes$S", self.model,
                              self.aliases)
        self.assertIn("0x5000 is called _s_codes$S now", said)
        self.assertIsNone(delink.explain("something else", self.model, self.aliases))


if __name__ == "__main__":
    unittest.main()
