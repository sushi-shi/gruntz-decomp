"""A unit is found by its own name and by its source's."""

import argparse
import contextlib
import io
import unittest
from unittest import mock

from gruntz import manifest
from gruntz.core.paths import REPO
from gruntz.verify import unit_names

ROWS = [{"unit": "play", "source": "src/Gruntz/Play.cpp"},
        {"unit": "gruntspawnconfig", "source": "src/Gruntz/VoiceMgr.cpp"},
        {"unit": "stdafx", "source": "src/Gruntz/StdAfx.cpp"},
        {"unit": "imagestdafx", "source": "src/Image/StdAfx.cpp"},
        {"unit": "cipp", "source": "src/ZTools/errclass/__cipp.cpp"},
        {"unit": "infback", "source": "vendor/zlib/infback.c"}]


class Find(unittest.TestCase):
    def find(self, name):
        return manifest.find_unit(name, ROWS)

    def test_every_way_to_say_a_source(self):
        for name in ("gruntspawnconfig", "src/Gruntz/VoiceMgr.cpp", "./src/Gruntz/VoiceMgr.cpp",
                     "Gruntz/VoiceMgr.cpp", "VoiceMgr.cpp", "VoiceMgr", "voicemgr",
                     "include/Gruntz/VoiceMgr.h", str(REPO / "src/Gruntz/VoiceMgr.cpp")):
            with self.subTest(name):
                self.assertEqual(self.find(name), "gruntspawnconfig")
        self.assertEqual(self.find("infback.c"), "infback")

    def test_a_unit_s_own_name_goes_first(self):
        self.assertEqual(self.find("stdafx"), "stdafx")
        self.assertEqual(self.find("Image/StdAfx.cpp"), "imagestdafx")

    def test_several_sources_of_one_name_and_none(self):
        with self.assertRaisesRegex(ValueError, r"2 units: stdafx .*, imagestdafx \(src/Image"):
            self.find("StdAfx.cpp")
        with self.assertRaisesRegex(ValueError, r"did you mean: gruntspawnconfig\?"):
            self.find("VoiceMgrr")
        with self.assertRaisesRegex(ValueError, "unknown unit 'Mgr.cpp'"):
            self.find("Mgr.cpp")               # the end of a name is not the name

    def test_as_an_argument(self):
        err = io.StringIO()
        with mock.patch.object(manifest, "units", lambda _path=None: ROWS), \
                contextlib.redirect_stderr(err):
            self.assertEqual(manifest.unit_name(""), "")
            self.assertEqual(manifest.unit_name("Play"), "play")
            self.assertEqual(err.getvalue(), "")
            self.assertEqual(manifest.unit_names("Play,VoiceMgr"), ["play", "gruntspawnconfig"])
            self.assertIn("VoiceMgr is unit gruntspawnconfig (src/Gruntz/VoiceMgr.cpp)",
                          err.getvalue())
            with self.assertRaises(argparse.ArgumentTypeError):
                manifest.unit_name("nobody")


class Names(unittest.TestCase):
    def test_what_is_called_otherwise_and_what_stands_in_the_way(self):
        rows = [*ROWS, {"unit": "old", "source": "src/Gruntz/Play.cpp"}]
        self.assertEqual([(one.unit, one.name, bool(one.obstacle))
                          for one in unit_names.misnamed(rows)],
                         [("gruntspawnconfig", "voicemgr", False),
                          ("imagestdafx", "stdafx", True), ("cipp", "__cipp", False),
                          ("old", "play", True)])


if __name__ == "__main__":
    unittest.main()
