"""The usage report: grouping, one count per event, failures only when failed."""
import json
import tempfile
import unittest
from pathlib import Path

from gruntz import usage


class Report(unittest.TestCase):
    def setUp(self):
        self.root = Path(self.enterContext(tempfile.TemporaryDirectory()))

    def log(self, name, *rows):
        path = self.root / name
        path.write_text("\n".join(
            json.dumps({"event_id": str(n), "time": f"2027-01-01T00:0{n}:00+00:00",
                        "command": command, "duration_seconds": seconds,
                        "outcome": outcome, "is_test": test, "error": "why\nbecause"})
            for n, command, seconds, outcome, test in rows) + "\nnot json\n")
        return path

    def test_a_copied_log_counts_once_and_tests_do_not(self):
        rows = ((1, "gruntz build", 10, "success", False),
                (2, "gruntz build", 30, "error", False),
                (3, "gruntz build", 99, "error", True))
        found = usage.records([self.log("a", *rows), self.log("b", *rows)])
        self.assertEqual([row["event_id"] for row in found], ["1", "2"])
        line = usage.table(found)[1].split()
        self.assertEqual(line, ["build", "2", "1", "30.0", "30.0", "30.0", "40"])

    def test_commands_group_by_what_they_do(self):
        self.assertEqual([usage.verb(c) for c in (
            "gruntz verify names --extend-ledger", "gruntz match grunt", "gruntz match",
            "gruntz build verify", "gruntz build -j4", "gruntz sema rva 0x1234",
            "gruntz land lane/a", "gruntz")],
            ["verify names", "match UNIT", "match", "build verify", "build", "sema rva",
             "land", "(help)"])

    def test_failures_show_where_and_why(self):
        rows = usage.records([self.log("a", (1, "gruntz link", 1, "error", False),
                                       (2, "gruntz link", 1, "difference", False))])
        text = "\n".join(usage.failures(rows, 5))
        self.assertIn("gruntz link", text)
        self.assertEqual(text.count("because"), 1)


if __name__ == "__main__":
    unittest.main()
