"""The controls of the gates, run side by side."""

import contextlib
import io
import unittest
from unittest import mock

from gruntz.verify import selftest


class Parts(unittest.TestCase):
    def test_a_class_of_controls_is_one_part(self):
        every = selftest.parts([], False)
        self.assertGreater(len(every), 50)
        self.assertEqual(len(set(every)), len(every))
        self.assertTrue(all(name.startswith("gruntz.verify.selftest.") for name in every))

    def test_a_pattern_leaves_out_the_classes_without_such_a_control(self):
        some = selftest.parts(["cast"], False)
        self.assertTrue(0 < len(some) < len(selftest.parts([], False)))
        self.assertEqual(selftest.parts(["no_such_control"], False), [])

    def test_the_tests_of_the_packages_are_parts_too(self):
        added = set(selftest.parts([], True)) - set(selftest.parts([], False))
        self.assertIn("gruntz.verify.test_side_by_side", added)

    def run_with(self, said):
        from concurrent.futures import ThreadPoolExecutor
        out = io.StringIO()
        with mock.patch.object(selftest, "parts", return_value=list(said)), \
                mock.patch.object(selftest, "_part",
                                  lambda task: (task[0], 3, 0.1, said[task[0]])), \
                mock.patch("concurrent.futures.ProcessPoolExecutor", ThreadPoolExecutor), \
                contextlib.redirect_stdout(out):
            return selftest.side_by_side(2, [], False), out.getvalue()

    def test_one_failure_fails_the_run_and_is_shown(self):
        rc, text = self.run_with({"a.One": "", "a.Two": "Traceback"})
        self.assertEqual(rc, 1)
        self.assertIn("FAILED a.Two\nTraceback", text)
        self.assertIn("6 test(s) in 2 part(s)", text)
        rc, text = self.run_with({"a.One": ""})
        self.assertEqual(rc, 0)
        self.assertIn("all passed", text)

    def test_a_class_of_controls_runs_and_a_module_that_is_not_there_fails(self):
        name = next(name for name in selftest.parts([], False) if "Cast" in name)
        done = selftest._part((name, []))
        self.assertEqual((done[0], done[3]), (name, ""))
        self.assertGreater(done[1], 0)
        self.assertIn("no_such_module", selftest._part(("gruntz.verify.no_such_module", []))[3])

    def test_nothing_run_is_no_success(self):
        self.assertEqual(self.run_with({})[0], 1)


if __name__ == "__main__":
    unittest.main()
