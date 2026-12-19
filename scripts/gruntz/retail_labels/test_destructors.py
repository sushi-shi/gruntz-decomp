"""Clang annotations on MSVC-ABI virtual destructor variants."""
from pathlib import Path
import tempfile
import unittest
from unittest import mock

from gruntz.retail_labels import source
from gruntz.tool import clang


class VirtualDestructors(unittest.TestCase):
    def test_inline_destructor_and_separate_deleting_wrapper(self):
        db = clang.compdb()
        if not db:
            self.skipTest("run gruntz init/build for the pinned SDK compdb")
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            path = root / "Probe.cpp"
            path.write_text('''#include <StdAfx.h>
#include <rva.h>
class CProbe {
public:
    RVA(0x00010000, 0x10)
    virtual ~CProbe() { Cleanup(); }
    void Cleanup();
};
CProbe* MakeProbe() { return new CProbe; }
RVA_COMPGEN(0x00010020, 0x1e, ??_GCProbe@@UAEPAXI@Z)
''')
            with mock.patch.object(source, "REPO", root):
                rows, errors = source.extract_unit(
                    "probe", path.name, {str(path): next(iter(db.values()))})
        self.assertEqual(errors, [])
        self.assertCountEqual([row[:5] for row in rows if row[3] == "func"], [
            ["0x00010000", "0x10", "??1CProbe@@UAE@XZ", "func", "src"],
            ["0x00010020", "0x1e", "??_GCProbe@@UAEPAXI@Z", "func", "src_compgen"],
        ])

    def test_other_class_or_address_is_not_a_pair(self):
        ir = r'''
@.str = constant [12 x i8] c"rva:0x10000\00"
@.str.1 = constant [12 x i8] c"rva:0x20000\00"
@llvm.global.annotations = [{ ptr @"??1CA@@UAE@XZ", ptr @.str, ptr null }, { ptr @"??_GCB@@UAEPAXI@Z", ptr @.str, ptr null }, { ptr @"??_GCA@@UAEPAXI@Z", ptr @.str.1, ptr null }]
'''
        funcs, _ = source.ir_claims(ir)
        self.assertEqual(len(funcs), 3)
