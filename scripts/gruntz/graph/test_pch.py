"""The manifest side of a project's precompiled header (no compiler)."""

import unittest
from unittest import mock

from gruntz.graph import pch


class PrecompiledHeader(unittest.TestCase):
    MANIFEST = {
        "pch": {"game": {"header": "Game/StdAfx.h", "source": "src/Game/StdAfx.cpp"}},
        "unit": [{"unit": "a", "source": "src/Game/A.cpp", "flags": "cpp", "pch": "game"},
                 {"unit": "b", "source": "src/Lib/B.cpp", "flags": "cpp"}],
    }

    def test_one_image_per_project_profile_and_count(self):
        self.assertEqual(pch.image("game", "cpp-rtti"), "build/pch/game.cpp-rtti.pch")
        self.assertEqual(pch.image("game", "cpp-rtti", 105),
                         "build/pch/game.cpp-rtti.105.pch")
        self.assertNotEqual(pch.image("game", "cpp"), pch.image("game", "cpp-rtti"))

    def test_the_table(self):
        self.assertEqual(pch.table(self.MANIFEST)["game"]["header"], "Game/StdAfx.h")
        self.assertEqual(pch.table({"unit": []}), {})

    def test_a_unit_may_precompile_its_own_headers(self):
        pch.check({"pch": {}, "unit": [{"unit": "a", "source": "a.cpp",
                                        "flags": "cpp", "pch": pch.AUTO}]})
        with self.assertRaises(SystemExit):
            pch.check({"pch": {pch.AUTO: {"header": "h", "source": "s"}}, "unit": []})
        with mock.patch("gruntz.tool.wine.winepath", lambda p: f"Z:{p}"):
            self.assertEqual(pch.use_flags(pch.AUTO, "/x/a.pch"), ["/YX", "/FpZ:/x/a.pch"])

    def test_a_unit_naming_an_unknown_header_is_refused(self):
        bad = {"pch": {}, "unit": [{"unit": "a", "source": "a.cpp", "flags": "cpp",
                                    "pch": "game"}]}
        with self.assertRaises(SystemExit):
            pch.check(bad)

    def test_a_row_without_its_keys_is_refused(self):
        with self.assertRaises(SystemExit):
            pch.check({"pch": {"game": {"header": "Game/StdAfx.h"}}, "unit": []})

    def test_the_flags_name_the_header_as_the_sources_spell_it(self):
        with mock.patch("gruntz.tool.wine.winepath", lambda p: f"Z:{p}"):
            use = pch.use_flags("Game/StdAfx.h", "/x/game.cpp.pch")
            made = pch.create_flags("Game/StdAfx.h", "/x/game.cpp.pch")
        self.assertEqual(use, ["/YuGame/StdAfx.h", "/FpZ:/x/game.cpp.pch"])
        self.assertEqual(made, ["/YcGame/StdAfx.h", "/FpZ:/x/game.cpp.pch"])


if __name__ == "__main__":
    unittest.main()
