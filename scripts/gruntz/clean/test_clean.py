"""Controls for lexical cleanup, reproducible inputs, safe output replacement,
the link line the project gets, and its comparison with the candidate."""

from contextlib import redirect_stdout
import datetime
import importlib
import io
import json
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import unittest
from unittest import mock

from gruntz.clean import (MARKER, NAMES_IN_FRONT, candidate, extract, generate, objects, snapshot,
                          validate_output, write_output)
from gruntz.clean.lexer import clean_source, tokens

REPO = Path(__file__).resolve().parents[3]


class SourceCleanup(unittest.TestCase):
    def test_literals_and_token_boundaries(self):
        source = '''#include <rva.h>
RVA(0x123, 4) int/**/value = DATA_COMPGEN(0x234, call(1, (2 + 3)));
const char *text = "RVA(1, 2) // not a comment";
void f() OVERRIDE;
// removed
'''
        cleaned = clean_source(source)
        self.assertIn('#include <ProjectInts.h>', cleaned)
        self.assertIn('int value = call(1, (2 + 3));', cleaned)
        self.assertIn('"RVA(1, 2) // not a comment"', cleaned)
        self.assertNotIn('OVERRIDE', cleaned)
        self.assertNotIn('// removed', cleaned)

    def test_compiler_generated_names_and_message_maps(self):
        cleaned = clean_source('''RVA_COMPGEN(1, 2, ??1?$CLTList@UWwdRegion@@@@QAE@XZ)
RVA_DYNINIT(1, 2, owner)
DATA_MESSAGE_MAP(1, 2) BEGIN_MESSAGE_MAP(CThing, CWnd)
DATA(3) int thing;
''')
        self.assertIn('BEGIN_MESSAGE_MAP(CThing, CWnd)', cleaned)
        self.assertIn('int thing;', cleaned)
        self.assertFalse(any(kind == 'word' and word.startswith(('RVA', 'DATA'))
                             for kind, word in tokens(cleaned)))

    def test_line_splicing_and_license(self):
        source = '// hidden \\\nalso hidden\nint value; /\\\n* comment */\n/* Copyright owner */\n'
        cleaned = clean_source(source)
        self.assertNotIn('hidden', cleaned)
        self.assertNotIn('comment', cleaned)
        self.assertIn('/* Copyright owner */', cleaned)

    def test_malformed_or_unknown_annotations_fail(self):
        for source in ('RVA(1)', 'DATA(1, 2)', 'DATA_COMPGEN(1, call(2)',
                       'RVA_FUTURE(1)', 'GRUNTZ_EMIT_META', '/* unterminated', '"unterminated',
                       '#if defined(__clang__) && X\n#endif', '#ifdef X\n', '#endif\n',
                       '#ifdef X\n#elif defined(__clang__)\n#endif'):
            with self.subTest(source=source), self.assertRaises(ValueError):
                clean_source(source)

    def test_what_stood_alone_leaves_no_line(self):
        self.assertEqual(clean_source('''#include <StdAfx.h>

// The owner.
// @early-stop
RVA(0x1000, 0x10)
b32 CThing::Is() const { // why
    // Retail has the test here.

    DATA(0x2000)
    static i32 s_count; /* a count */
    return Ask(/* who */ m_owner, DATA_COMPGEN(0x3000, 0.5f)) /* else */ != false;
    // behind it
}

RVA_COMPGEN(0x1010, 0x1, ??1CThing@@UAE@XZ)
RVA_DYNINIT(0x1020, 0x2, s_thing)

DATA(0x4000) CThing s_thing;
struct CPart : CThing {
public:
    // --- the vtable

    void Draw(i32 x) OVERRIDE;
    void Draw(i32 x, i32 y)
        OVERRIDE;
    b32 Is() const OVERRIDE { return true; }
};
'''), '''#include <StdAfx.h>

b32 CThing::Is() const {
    static i32 s_count;
    return Ask(m_owner, 0.5f) != false;
}

CThing s_thing;
struct CPart : CThing {
public:
    void Draw(i32 x);
    void Draw(i32 x, i32 y);
    b32 Is() const { return true; }
};
''')

    def test_a_macro_keeps_its_lines(self):
        macro = ('#define DRAW(x)        \\\n    do {               \\\n        Draw(x);       \\\n'
                 '    } while (0)\n')
        self.assertEqual(clean_source(macro), macro)
        self.assertEqual(clean_source(macro.replace('        Draw', '        // Why.    \\\n'
                                                    '        Draw', 1).replace('// Why.', '/* Why. */')),
                         macro)
        self.assertEqual(clean_source('#define A \\\n    1 \\\n    /* last */\nint a;\n'),
                         '#define A \\\n    1\nint a;\n')

    def test_what_only_clang_reads_goes(self):
        self.assertEqual(clean_source('''#ifdef __clang__
#if X
#define MFC_MESSAGE_MAP_CLASS(theClass) typedef theClass MapClass;
#endif
#else
#define MFC_MESSAGE_MAP_CLASS(theClass)
#endif
class CDialog1 : CDialog {
    void OnOk();

    MFC_MESSAGE_MAP_CLASS(CDialog1)
    DECLARE_MESSAGE_MAP()
};
#if !defined(__clang__)
#if X
int a;
#else
int b;
#endif
#endif
'''), '''class CDialog1 : CDialog {
    void OnOk();

    DECLARE_MESSAGE_MAP()
};
#if X
int a;
#else
int b;
#endif
''')


class OutputSafety(unittest.TestCase):
    def test_protected_paths_and_unmarked_directories(self):
        with tempfile.TemporaryDirectory() as directory:
            repo = Path(directory) / 'repo'
            repo.mkdir()
            for path in (repo, repo.parent, repo / 'src', repo / 'build'):
                with self.subTest(path=path), self.assertRaises(ValueError):
                    validate_output(repo, path)
            existing = repo / 'build/existing'
            existing.mkdir(parents=True)
            (existing / 'mine').write_text('keep')
            with self.assertRaises(ValueError):
                write_output(repo, existing, {'new': b'new'}, 'commit')
            self.assertEqual((existing / 'mine').read_text(), 'keep')

    def test_replacement_git_and_symlink_guards(self):
        with tempfile.TemporaryDirectory() as directory:
            repo = Path(directory) / 'repo'
            repo.mkdir()
            output = repo / 'build/source'
            write_output(repo, output, {'old': b'old'}, 'first')
            write_output(repo, output, {'new': b'new'}, 'second')
            self.assertFalse((output / 'old').exists())
            self.assertEqual(json.loads((output / MARKER).read_text())['commit'], 'second')
            symlink = repo / 'build/link'
            symlink.symlink_to(output, target_is_directory=True)
            with self.assertRaises(ValueError):
                validate_output(repo, symlink / 'nested')
            (output / 'nested').mkdir()
            (output / 'nested/.git').write_text('gitdir: elsewhere')
            with self.assertRaises(ValueError):
                validate_output(repo, output)


class SnapshotInputs(unittest.TestCase):
    def test_committed_snapshot_and_tracked_only_preview(self):
        with tempfile.TemporaryDirectory() as directory:
            repo = Path(directory)
            def git(*args):
                return subprocess.check_output(['git', '-C', str(repo), *args], stderr=subprocess.DEVNULL)
            git('init')
            git('config', 'user.name', 'Export Test')
            git('config', 'user.email', 'test@example.invalid')
            (repo / 'tracked').write_text('committed')
            git('add', 'tracked')
            git('commit', '-m', 'input')
            (repo / 'tracked').write_text('working')
            (repo / 'untracked').write_text('excluded')
            (repo / 'staged').write_text('included')
            git('add', 'staged')
            _, committed = snapshot(repo, 'HEAD')
            _, working = snapshot(repo, 'HEAD', True)
            self.assertEqual(committed, {'tracked': b'committed'})
            self.assertEqual(working, {'tracked': b'working', 'staged': b'included'})

    def test_real_export_is_deterministic_and_standalone(self):
        _, files = snapshot(REPO, 'HEAD', True)
        first = generate(files)
        self.assertEqual(first, generate(files))
        for name in ('include/rva.h', 'config/match_baseline.tsv', 'scripts/gruntz/cli.py',
                     'AGENTS.md', 'src/Gruntz/res/GRUNTZ.EXE'):
            self.assertNotIn(name, first)
        for name in ('src/Gruntz/Gruntz.rc', 'src/Gruntz/res/gruntz.ico',
                     'scripts/gruntzbuild/tool/import_library.py', 'nix/toolchain.nix',
                     'nix/runtime.nix', 'play.py', 'scripts/gruntzbuild/play.py',
                     'scripts/gruntzbuild/linker.py', 'scripts/gruntzbuild/pch.py',
                     'include/ProjectInts.h', 'src/Gruntz/StdAfx.cpp',
                     'vendor/sfman-1.01/SFMAN.H'):
            self.assertIn(name, first)
        self.assertEqual(set(json.loads(first['flake.lock'])['nodes']), {'root', 'nixpkgs'})
        for name, data in first.items():
            if name.startswith(('src/', 'include/')) and Path(name).suffix in ('.h', '.cpp', '.c'):
                self.assertFalse(any(kind == 'word' and (word in ('RVA', 'DATA', 'OVERRIDE')
                                      or word.startswith(('RVA_', 'DATA_')))
                                     for kind, word in tokens(data.decode())), name)
            if name.startswith('vendor/'):
                self.assertEqual(data, files[name], name)
        units = json.loads(first['build.json'])['units']
        self.assertTrue(units)
        self.assertTrue(all(unit['source'] in first for unit in units))
        self.assertFalse(any('/test' in name or name.startswith(('config/', 'docs/')) for name in first))


class LinkLine(unittest.TestCase):
    """What the project links by, from the real tree."""

    @classmethod
    def setUpClass(cls):
        _, cls.files = snapshot(REPO, 'HEAD', True)
        cls.output = generate(cls.files)
        cls.project = json.loads(cls.output['build.json'])

    def test_every_object_has_one_place(self):
        plan, prelude = self.project['link'], [row['object'] for row in
                                               self.project['pch'].values()]
        placed = [*plan['objects'], *(member for library in plan['libraries']
                                      for member in library.get('members', ()))]
        self.assertEqual(sorted(placed),
                         sorted([*(unit['name'] for unit in self.project['units']), *prelude]))
        self.assertTrue(set(prelude) <= set(plan['objects']))
        names = [library['name'] for library in plan['libraries']]
        self.assertEqual(len(names), len(set(names)))
        self.assertLess(names.index('kernel32.lib'), names.index('nafxcw.lib'))
        self.assertTrue(any('members' in library for library in plan['libraries']))
        self.assertNotIn('0x', json.dumps(plan))

    def test_the_link_second_is_retails(self):
        at = datetime.datetime.fromtimestamp(self.project['link']['time'], datetime.timezone.utc)
        self.assertEqual(at.isoformat(), '1998-12-05T00:26:55+00:00')

    def test_units_keep_their_precompiled_header(self):
        by_name = {unit['name']: unit for unit in self.project['units']}
        self.assertEqual(by_name['gruntzmapmgr']['pch'], 'gruntz')
        self.assertNotIn('pch', by_name['adler32'])
        self.assertTrue(any(unit.get('pch') == 'auto' for unit in by_name.values()))

    def test_a_told_unit_brings_the_compiler_that_counts(self):
        shipped = 'scripts/gruntzbuild/names_in_front.py'
        header, body = self.files[NAMES_IN_FRONT].decode().split('unit\t', 1)
        columns = 'unit\t' + body.splitlines()[0]
        bare = {**self.files, NAMES_IN_FRONT: f'{header}{columns}\n'.encode()}
        self.assertNotIn(shipped, generate(bare))
        row = 'gruntzmapmgr\t7\t3 to 11\t?f@@YAXXZ\n'
        output = generate({**bare, NAMES_IN_FRONT: bare[NAMES_IN_FRONT] + row.encode()})
        self.assertIn(b'def flag(more: int)', output[shipped])
        self.assertEqual({unit['name']: unit['names_in_front'] for unit in
                          json.loads(output['build.json'])['units'] if 'names_in_front' in unit},
                         {'gruntzmapmgr': 7})

    def test_a_changed_rva_header_is_not_exported_over(self):
        for change in ({'include/rva.h': b'#include <Ints.h>\n'}, {'include/ProjectInts.h': b''}):
            with self.assertRaisesRegex(ValueError, 'ProjectInts.h'):
                generate({**self.files, **change})

    def test_extracted_modules_hold_what_they_use(self):
        text = ('import os, sys\nfrom a import b, c\n\nX = 1\nY = 2\n\n\ndef f():\n'
                '    return b(X, os)\n\n\ndef g():\n    return c\n')
        made = extract(text, ('f', 'X'), 'Words.')
        self.assertEqual(made, '"""Words."""\n\nfrom __future__ import annotations\n\n'
                               'import os\nfrom a import b\n\nX = 1\n\n\ndef f():\n'
                               '    return b(X, os)\n')
        with self.assertRaisesRegex(ValueError, 'no definition of h'):
            extract(text, ('f', 'h'), 'Words.')
        for name, data in self.output.items():
            if name.endswith('.py'):
                compile(data, name, 'exec')
                self.assertNotIn(b'from gruntz.', data, name)

    def test_the_build_places_every_unit(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            for name, data in self.output.items():
                if name == 'build.py' or name.startswith('scripts/'):
                    path = root / name
                    path.parent.mkdir(parents=True, exist_ok=True)
                    path.write_bytes(data)
            with mock.patch.object(sys, 'path', [str(root), *sys.path]), \
                    mock.patch.dict(sys.modules):
                build = importlib.import_module('build')
                made = {name: root / f'{name}.obj' for name in ('first', 'second', 'new', 'inside')}
                for path in made.values():
                    path.touch()
                project = {'units': [{'name': name} for name in made], 'link': {
                    'objects': ['second', 'first'],
                    'libraries': [{'name': 'kernel32.lib'},
                                  {'name': 'Own.lib', 'members': ['inside']}]}}
                with mock.patch.object(build, 'winepath', lambda path: Path(path).name), \
                        mock.patch.object(build, 'build_archive',
                                          lambda name, members, where: where / name), \
                        redirect_stdout(io.StringIO()) as said:
                    line = build.link_line(project, made, root / 'Gruntz.res', root)
                    self.assertEqual(line, ['kernel32.lib', '"Own.lib"', '"second.obj"',
                                            '"first.obj"', '"new.obj"', '"Gruntz.res"'])
                    self.assertIn('new', said.getvalue())
                    made['inside'].unlink()
                    with self.assertRaisesRegex(build.ToolError, 'not there: inside'):
                        build.link_line(project, made, root / 'Gruntz.res', root)


def coff(functions, path='C:\\a\\x.cpp1234'):
    """An object with one COMDAT for each (symbol, selection, code, symbol it calls)."""
    strings, symbols, bodies, headers, count = b'', b'', b'', b'', len(functions)
    start, table = 20 + 40 * count, []

    def symbol(name, value, section, storage, aux=b''):
        nonlocal strings, symbols
        table.append(name)
        table.extend([None] * (len(aux) // 18))
        symbols += struct.pack('<IIIhHBB', 0, 4 + len(strings), value, section, 0x20, storage,
                               len(aux) // 18) + aux
        strings += name.encode() + b'\0'

    symbol('.file', 0, -2, 103, path.encode().ljust(18, b'\0')[:18])
    for at, (name, selection, code, _target) in enumerate(functions, 1):
        aux = struct.pack('<IHHIHBxxx', len(code), 1, 0, 0, 0, selection)
        symbols += struct.pack('<8sIhHBB', b'.text', 0, at, 0, 3, 1) + aux
        table.extend([None, None])
        symbol(name.replace('%', f'?%{path}@'), 0, at, 2)
    for target in dict.fromkeys(row[3] for row in functions):
        if target not in table:
            symbol(target, 0, 0, 2)
    for name, selection, code, target in functions:
        place = start + len(bodies)
        bodies += code + struct.pack('<IIH', 1, table.index(target), 20)
        headers += struct.pack('<8sIIIIIIHHI', b'.text', 0, 0, len(code), place,
                               place + len(code), 0, 1, 0, 0x60501020)
    header = struct.pack('<HHIIIHH', 0x14C, count, 0, start + len(bodies), len(symbols) // 18, 0, 0)
    return header + headers + bodies + symbols + struct.pack('<I', 4 + len(strings)) + strings


class Candidate(unittest.TestCase):
    OWN = [('?a@@YAXXZ', 1, b'\xe8\0\0\0\0\xc3', '_puts'),
           ('?b@@YAXXZ', 1, b'\xe8\0\0\0\0\x90', '?i@C@@QAEXXZ')]
    INLINE = [('?i@C@@QAEXXZ', 2, b'\xe8\0\0\0\0\xcc', '_puts'),
              ('?j@%@QAEXXZ', 2, b'\xe8\0\0\0\0\xcb', '?a@@YAXXZ')]

    def test_only_the_order_of_shared_comdats_is_free(self):
        plain = coff(self.OWN + self.INLINE)
        moved = coff(self.INLINE[::-1] + self.OWN, 'G:\\elsewhere\\x.cpp98765')
        self.assertEqual(objects.difference(plain, moved), '')
        self.assertNotEqual(objects.emission(plain), objects.emission(moved))
        self.assertEqual(objects.emission(plain), objects.emission(
            coff(self.OWN + self.INLINE, 'G:\\elsewhere\\x.cpp98765')))
        self.assertIn('another order', objects.difference(
            plain, coff(self.OWN[::-1] + self.INLINE)))

    def test_bytes_referents_and_sections_count(self):
        plain = coff(self.OWN + self.INLINE)
        name, selection, code, target = self.INLINE[0]
        for other in ((name, selection, code[:-1] + b'\x90', target),
                      (name, selection, code, '_gets'), ('?k@C@@QAEXXZ', selection, code, target),
                      (name, 1, code, target)):
            with self.subTest(other=other):
                self.assertNotEqual(objects.difference(
                    plain, coff([*self.OWN, other, self.INLINE[1]])), '')
        self.assertIn('1 missing', objects.difference(coff(self.OWN + self.INLINE[:1]), plain))

    def test_an_image_difference_names_its_place(self):
        image = bytearray(0x400)
        struct.pack_into('<I', image, 0x3C, 0x80)
        struct.pack_into('<H', image, 0x86, 1)
        struct.pack_into('<H', image, 0x94, 0xE0)
        struct.pack_into('<8sIIII', image, 0x178, b'.text', 0x100, 0x1000, 0x200, 0x200)
        other = bytearray(image)
        other[0x210] = 7
        self.assertEqual(candidate.difference(bytes(image), bytes(image)), '')
        said = candidate.difference(bytes(other), bytes(image))
        self.assertIn('1 byte(s) differ', said)
        self.assertIn('.text RVA 0x1010', said)
        self.assertIn('the candidate has 1,024', candidate.difference(b'MZ', bytes(image)))

    def test_the_check_wants_the_objects_and_the_link(self):
        with tempfile.TemporaryDirectory() as directory:
            project, repo = Path(directory) / 'project', Path(directory) / 'repo'
            (project / 'nix').mkdir(parents=True)
            for name in ('flake.nix', 'flake.lock', 'nix/toolchain.nix'):
                (project / name).write_text('')
            (project / 'build.json').write_text('{"units": [{"name": "x"}]}')
            plain, moved = coff(self.OWN + self.INLINE), coff(self.INLINE + self.OWN)
            for path, data in ((repo / candidate.OBJECTS / 'x.obj', plain),
                               (project / candidate.PROJECT_OBJECTS / 'x.obj', moved),
                               (repo / candidate.CANDIDATE, b'image'),
                               (project / candidate.LINKED, b'image'),
                               (project / candidate.IMAGE, b'imaGe')):
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_bytes(data)
            ran = []

            def run(argv, where, environment):
                ran.append((argv, where))
                return 0

            problem, report = candidate.check(project, repo, run)
            self.assertEqual(problem, '')
            self.assertIn('1 unit(s) in another order: x', report)
            self.assertEqual([where for _argv, where in ran], [repo, project])
            self.assertEqual(ran[1][0][-2:], ('--objects', str(repo / candidate.OBJECTS)))
            self.assertFalse(any(argv[2] == 'path:.' for argv, _where in ran))
            (project / candidate.IMAGE).write_bytes(b'image')
            self.assertIn('the candidate byte for byte', candidate.check(project, repo, run)[1])
            (project / candidate.LINKED).write_bytes(b'IMAGE')
            self.assertIn('to another image', candidate.check(project, repo, run)[0])
            (project / candidate.PROJECT_OBJECTS / 'x.obj').write_bytes(coff(self.OWN))
            self.assertIn('1 of 1 object(s)', candidate.check(project, repo, run)[0])
            self.assertIn('failed', candidate.check(project, repo, lambda *_: 1)[0])


if __name__ == '__main__':
    unittest.main()
