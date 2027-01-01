"""Results are found by content, a damaged one is a miss, old ones go first."""
import os
import tempfile
import unittest
from pathlib import Path
from unittest import mock

from gruntz.core import slots, store


class Store(unittest.TestCase):
    def setUp(self):
        self.root = Path(self.enterContext(tempfile.TemporaryDirectory()))
        self.enterContext(mock.patch.dict(os.environ, {store.ENV: str(self.root)}))

    def test_what_was_put_is_found_under_its_key_only(self):
        name = store.key("object", ["/O2"], 3)
        self.assertIsNone(store.get("object", name))
        self.assertTrue(store.put("object", name, b"bytes"))
        self.assertEqual(store.get("object", name), b"bytes")
        self.assertIsNone(store.get("fragment", name))
        self.assertIsNone(store.get("object", store.key("object", ["/O2"], 4)))

    def test_the_parts_of_a_key_cannot_run_together(self):
        self.assertNotEqual(store.key("ab", "c"), store.key("a", "bc"))
        self.assertNotEqual(store.key(b"ab", b"c"), store.key(b"a", b"bc"))

    def test_an_entry_cut_short_is_a_miss_and_goes(self):
        name = store.key("x")
        store.put("object", name, b"0123456789")
        path = self.root / "object" / name[:2] / name
        path.write_bytes(path.read_bytes()[:-3])
        self.assertIsNone(store.get("object", name))
        self.assertFalse(path.exists())

    def test_off_and_unwritable_stores_cost_nothing(self):
        with mock.patch.dict(os.environ, {store.ENV: "off"}):
            self.assertFalse(store.put("object", "00ff", b"x"))
            self.assertIsNone(store.get("object", "00ff"))
        blocked = self.root / "file"
        blocked.write_text("")
        with mock.patch.dict(os.environ, {store.ENV: str(blocked)}):
            self.assertFalse(store.put("object", "00ff", b"x"))

    def test_prune_drops_what_was_used_longest_ago(self):
        names = [store.key(n) for n in range(6)]
        for age, name in enumerate(names):
            store.put("object", name, bytes(100))
            path = self.root / "object" / name[:2] / name
            os.utime(path, (1000 + age, 1000 + age))
        store.get("object", names[0])            # used again: now the newest
        dropped, freed = store.prune(limit=400)
        self.assertEqual((dropped, freed), (4, 4 * 132))
        self.assertIsNotNone(store.get("object", names[0]))
        self.assertIsNone(store.get("object", names[1]))
        self.assertEqual(store.prune(limit=400), (0, 0))


class Slots(unittest.TestCase):
    def test_a_slot_is_taken_once_and_entered_again_by_its_holder(self):
        folder = Path(self.enterContext(tempfile.TemporaryDirectory()))
        with mock.patch.dict(os.environ, {slots.ENV: "2"}):
            os.environ.pop(slots.HELD, None)
            self.assertEqual(slots.busy(folder), 0)
            with slots.hold(folder):
                self.assertEqual(slots.busy(folder), 1)
                with slots.hold(folder):
                    self.assertEqual(slots.busy(folder), 1)
            self.assertEqual(slots.busy(folder), 0)

    def test_a_full_house_waits(self):
        import subprocess
        import sys
        import time
        folder = Path(self.enterContext(tempfile.TemporaryDirectory()))
        holder = subprocess.Popen(
            [sys.executable, "-c", "import sys; from pathlib import Path; "
             "from gruntz.core import slots\n"
             "with slots.hold(Path(sys.argv[1])):\n"
             "    print('held', flush=True); sys.stdin.readline()", str(folder)],
            stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True,
            env={**{k: v for k, v in os.environ.items() if k != slots.HELD},
                 slots.ENV: "1"})
        self.addCleanup(lambda: (holder.kill(), holder.wait(), holder.stdin.close(),
                                 holder.stdout.close()))
        self.assertEqual(holder.stdout.readline().strip(), "held")
        with mock.patch.dict(os.environ, {slots.ENV: "1"}):
            os.environ.pop(slots.HELD, None)
            self.assertEqual(slots.busy(folder), 1)
            started = time.monotonic()
            import threading
            threading.Timer(0.3, lambda: (holder.stdin.write("\n"),
                                          holder.stdin.flush())).start()
            with slots.hold(folder):
                self.assertGreater(time.monotonic() - started, 0.25)

    def test_zero_slots_is_no_limit(self):
        folder = Path(self.enterContext(tempfile.TemporaryDirectory()))
        with mock.patch.dict(os.environ, {slots.ENV: "0"}):
            os.environ.pop(slots.HELD, None)
            with slots.hold(folder):
                self.assertEqual(list(folder.iterdir()), [])


if __name__ == "__main__":
    unittest.main()
