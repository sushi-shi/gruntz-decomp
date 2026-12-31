"""The declaration census on a small translation unit."""

import tempfile
import unittest
from pathlib import Path

from gruntz.verify import decl_census

HEADER = (
    "#define DATA(addr) __attribute__((annotate(\"data:\" #addr)))\n"
    "#define DECLARE_THING() static int generated;\n"
    "extern int g_shared;\n"
    "static const int kLimit = 4;\n"
    "struct Base { virtual void Tick(); };\n"
    "class CThing : public Base {\n"
    "public:\n"
    "    int GetCount() { return m_count; }\n"
    "    void SetCount(int n) { m_total = n; }\n"
    "    void Tick();\n"
    "    static int s_live;\n"
    "    DECLARE_THING()\n"
    "    int m_count;\n"
    "    int m_total;\n"
    "};\n"
    "template <class T> struct Pool { static int s_free; };\n"
    "enum Mode { MODE_NONE, MODE_WIDE };\n"
    "enum { ANON_ONE = 1 };\n"
    "typedef int Count;\n")

SOURCE = (
    "#include \"Probe.h\"\n"
    "DATA(0x00001000)\n"
    "int g_shared = %s;\n"
    "int CThing::s_live;\n"
    "template<> int Pool<int>::s_free;\n"
    "static int s_hidden;\n"
    "void CThing::Tick() {\n"
    "    static int s_calls = 0;\n"
    "    extern int g_elsewhere;\n"
    "    int local = g_shared + kLimit + s_calls + g_elsewhere + MODE_WIDE;\n"
    "    m_count = local;\n"
    "}\n")


def scan(value="7"):
    with tempfile.TemporaryDirectory() as temp:
        root = Path(temp).resolve()
        (root / "src").mkdir()
        (root / "include").mkdir()
        (root / "include/Probe.h").write_text(HEADER)
        (root / "src/Probe.cpp").write_text(SOURCE % value)
        entry = {"directory": str(root), "file": "src/Probe.cpp",
                 "arguments": ["clang-cl", "/c", "src/Probe.cpp", "/TP",
                               "-fms-extensions", "/I", str(root / "include")]}
        return decl_census.census(repo=root, entries=[entry])


class CensusTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.census = scan()
        cls.by_name = {}
        for decl in cls.census.decls:
            cls.by_name.setdefault(decl.qualified, []).append(decl)

    def one(self, qualified, **where):
        found = [decl for decl in self.by_name.get(qualified, ())
                 if all(getattr(decl, key) == value for key, value in where.items())]
        self.assertEqual(len(found), 1, (qualified, where, found))
        return found[0]

    def test_parses_clean(self):
        self.assertEqual(self.census.errors, [])
        self.assertEqual(self.census.includers,
                         {"include/Probe.h": {"src/Probe.cpp"}})

    def test_pinned_global_and_its_header_declaration(self):
        definition = self.one("g_shared", definition=True)
        self.assertEqual((definition.file, definition.fact("data"),
                          definition.fact("scope"), definition.fact("linkage")),
                         ("src/Probe.cpp", "0x00001000", "file", "external"))
        declared = self.one("g_shared", definition=False)
        self.assertEqual((declared.file, declared.fact("storage")),
                         ("include/Probe.h", "extern"))
        self.assertEqual(definition.usr, declared.usr)
        self.assertIn(("src/Probe.cpp", SOURCE.index("g_shared + kLimit")
                       + len("7") - len("%s")), self.census.uses[definition.usr])

    def test_definition_text_follows_the_initializer(self):
        before = self.one("g_shared", definition=True).fact("text")
        after = next(decl for decl in scan("8").decls
                     if decl.qualified == "g_shared" and decl.definition).fact("text")
        self.assertNotEqual(before, decl_census.text_digest(""))
        self.assertNotEqual(before, after)

    def test_scopes_of_static_data(self):
        self.assertEqual(self.one("s_hidden").fact("linkage"), "internal")
        local = self.one("CThing::Tick()::s_calls")
        self.assertEqual((local.fact("scope"), local.fact("function")),
                         ("function", "CThing::Tick"))
        block = self.one("g_elsewhere")
        self.assertEqual((block.fact("scope"), block.definition),
                         ("block-extern", False))
        self.assertEqual(self.one("CThing::s_live", definition=True).file,
                         "src/Probe.cpp")
        self.assertEqual(self.one("CThing::s_live", definition=False).file,
                         "include/Probe.h")
        self.assertNotIn("CThing::Tick()::local", self.by_name)

    def test_template_member_spelled_at_file_scope_is_a_definition(self):
        specialization = self.one("Pool::s_free", file="src/Probe.cpp")
        self.assertTrue(specialization.definition)
        self.assertEqual(specialization.fact("owner"), "Pool<int>")
        self.assertFalse(self.one("Pool::s_free", file="include/Probe.h").definition)

    def test_names_and_their_facts(self):
        self.assertEqual(self.one("CThing").fact("polymorphic"), "1")
        self.assertEqual(self.one("CThing").kind, "class")
        self.assertEqual(self.one("Base").kind, "struct")
        self.assertEqual(self.one("CThing::GetCount").fact("returns"), "m_count")
        self.assertEqual(self.one("CThing::SetCount").fact("sets"), "m_total")
        self.assertEqual(self.one("Mode::MODE_WIDE").fact("value"), "1")
        self.assertEqual(self.one("ANON_ONE").kind, "enumerator")
        self.assertEqual(self.one("Count").kind, "typedef")
        self.assertEqual(self.one("DECLARE_THING").fact("function_like"), "1")
        self.assertEqual(self.one("kLimit").fact("const"), "1")
        self.assertEqual({decl.kind for decl in self.by_name["CThing::Tick"]},
                         {"method"})

    def test_macro_body_names_are_written_where_the_macro_is(self):
        generated = self.one("CThing::generated")
        self.assertTrue(generated.spelled)
        self.assertEqual(generated.line, 2)


if __name__ == "__main__":
    unittest.main()
