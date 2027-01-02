#!/usr/bin/env python3
"""gruntz.walls.inline_trace - record cl 5.0's /Ob inline decisions for a unit.

    gruntz walls inline-trace <unit> [--root TEXT] [--json]
    gruntz walls inline-trace <unit> --try FILE [--root TEXT]
    gruntz walls inline-trace <unit> --order [--root TEXT]

`--try FILE` traces another source of the unit without touching the tree
(gruntz.graph.trial) and, without `--root`, prints the roots that decide
otherwise than the tree's.

`--order` prints the list the back end compiles the functions from instead:
where each body begins in the front end's stream, and whether that is the
unit's stream or the precompiled header's (docs/vc5/comdat-order.md).

Compiles the unit with its manifest profile through a private copy of the
pinned c2.exe (cl's `/B2` back-end override) whose stand-in mspdb50.dll
(`c2shim/c2trace.c`) patches logging hooks into the inline pass when
GRUNTZ_C2_TRACE is set. The hooks re-execute the instructions they
displace, so the traced compile must emit the unit's build object byte for
byte, up to the TimeDateStamp and the per-compile number in anonymous-namespace
names (compared structurally, without file offsets); a trace whose object
differs is refused. So is one that its limits cut off: `--trace-limit` and
`--time-limit` raise them (gruntz.tool.limits).

Per root (every function the pass visits, in compile order) the trace
records its front-end cost `cb` and, per candidate call site in tuple order,
the callee and its cost, the site's depth and depth allowance, the running
budget, the remaining-site count, the running size, the argument-count gate,
whether every gate passed (`admit`) and the nested walk of an expanded body.
`gruntz walls inline-solve` replays and edits these trees.

The overlay lives under build/c2-shim/ and is rebuilt when the shim source
changes. The trace is written to build/inline-trace/<unit>.json and reused
while the build object, the unit's source and the headers are unchanged.
"""

from __future__ import annotations

import argparse
import hashlib
import json
import os
import re
import shutil
import sys
from contextlib import contextmanager
from pathlib import Path

from gruntz.core.paths import BUILD, REPO
from gruntz.manifest import unit_name

SHIM_SOURCE = Path(__file__).resolve().parent / "c2shim"
OVERLAY = BUILD / "c2-shim"
TRACES = BUILD / "inline-trace"
FREE = 40


def _sha(*paths: Path) -> str:
    digest = hashlib.sha256()
    for path in paths:
        digest.update(path.read_bytes())
    return digest.hexdigest()


def _shim_sha() -> str:
    return _sha(SHIM_SOURCE / "c2trace.c", SHIM_SOURCE / "mspdb50.def")


def overlay(told: dict | None = None) -> Path:
    """The traced back end: c2.exe, the real mspdb50 as mspdb50r.dll and the
    stand-in mspdb50.dll, side by side. Returns the c2.exe path; for a unit
    with told counts (gruntz.names_in_front) that of a told copy beside it."""
    from gruntz.names_in_front.compiler import place
    from gruntz.tool import ToolError
    from gruntz.tool.wine import boot, era_tool, run

    OVERLAY.mkdir(parents=True, exist_ok=True)
    for name, target in (("c2.exe", "c2.exe"), ("mspdb50.dll", "mspdb50r.dll")):
        source, copy = era_tool(name), OVERLAY / target
        if not copy.is_file() or copy.read_bytes() != source.read_bytes():
            shutil.copyfile(source, copy)
            copy.chmod(0o644)
    sources = (SHIM_SOURCE / "c2trace.c", SHIM_SOURCE / "mspdb50.def")
    stamp, dll = OVERLAY / "shim.sha256", OVERLAY / "mspdb50.dll"
    want = _shim_sha()
    if dll.is_file() and stamp.is_file() and stamp.read_text().strip() == want:
        return _told_overlay(told) if told else OVERLAY / "c2.exe"
    work = OVERLAY / "shim-build"
    shutil.rmtree(work, ignore_errors=True)
    work.mkdir()
    for source in sources:
        shutil.copyfile(source, work / source.name)
    boot()
    output, _rc = run(["wine", str(era_tool("cl.exe")), "/nologo", "/O1", "/MT", "/LD",
                       "c2trace.c", "/link", "/DEF:mspdb50.def", "/OUT:mspdb50.dll"],
                      cwd=work, success=work / "mspdb50.dll")
    if not (work / "mspdb50.dll").is_file():
        raise ToolError("c2 shim build failed:\n" + output[-2000:])
    place(dll, (work / "mspdb50.dll").read_bytes())        # another tool may be reading it
    stamp.write_text(want + "\n")
    return _told_overlay(told) if told else OVERLAY / "c2.exe"


def _told_overlay(told: dict) -> Path:
    from gruntz.names_in_front import compiler
    from gruntz.tool.wine import era_tool
    copy = compiler.told(era_tool("c2.exe"), OVERLAY / "mspdb50.dll", OVERLAY / "told", told)
    compiler.place(copy.with_name("mspdb50r.dll"), (OVERLAY / "mspdb50r.dll").read_bytes())
    return copy


#: What the shim reads: the log, what goes into it, and files with decisions of
#: the back end that are made otherwise.
RECORDS = ("registers", "colors", "stack", "order", "keys")
SETTINGS = ("GRUNTZ_C2_TRACE", "GRUNTZ_C2_FUNCTION", "GRUNTZ_C2_FORCE", "GRUNTZ_C2_TURN",
            "GRUNTZ_C2_ASSIGN", "GRUNTZ_C2_WEIGH", "GRUNTZ_C2_BLOCK", "GRUNTZ_C2_USE",
            *(f"GRUNTZ_C2_{kind.upper()}" for kind in RECORDS))


def settings_for(**records: bool) -> dict[str, str]:
    """The settings that record these kinds of `RECORDS`."""
    if unknown := records.keys() - set(RECORDS):
        raise ValueError(f"the shim records no {', '.join(sorted(unknown))}")
    return {f"GRUNTZ_C2_{kind.upper()}": "1" for kind, wanted in records.items() if wanted}


@contextmanager
def settings(env: dict[str, str]):
    """The shim's settings for one compile, and no others."""
    previous = {key: os.environ.pop(key, None) for key in SETTINGS}
    os.environ.update(env)
    try:
        yield
    finally:
        for key, value in previous.items():
            if value is None:
                os.environ.pop(key, None)
            else:
                os.environ[key] = value


def decided(place: Path, **decisions: list[tuple]) -> dict[str, str]:
    """The settings that make decisions of one function otherwise, written below
    `place`: `turn`, `assign`, `weigh` and `block` are rows of (which compile of
    it, a number, another), `use` of these and a value's kind and operand, as the
    shim describes them."""
    from gruntz.tool.wine import winepath
    env = {}
    for kind, rows in decisions.items():
        if rows:
            path = place / f"{kind}.decisions"
            path.write_text("".join(
                f"{copy} " + " ".join(f"{number & 0xFFFFFFFF:x}" for number in numbers) + "\n"
                for copy, *numbers in rows))
            env[f"GRUNTZ_C2_{kind.upper()}"] = winepath(path)
    return env


def whole(log: Path) -> str:
    """The text of a trace that the shim has written to its end."""
    if not log.is_file():
        raise ValueError("the traced compiler wrote no log")
    text = log.read_text(encoding="latin1")
    if not text.endswith("end\n"):
        raise ValueError(f"the trace {log.name} is truncated: it has no end record")
    return text


def compile_traced(src: Path, flags: list[str], out: Path,
                   rules: list[str] | None = None, *, told: dict | None = None,
                   function: str | None = None, changed: dict[str, str] | None = None,
                   **records: bool) -> str:
    """Compile `src` through the traced back end, which is told the counts of
    `told`; returns the trace text, with what `records` (of RECORDS) asks for,
    of every function or of `function` alone.

    `rules` (shim rule lines: root, owner, callee, occurrence, E|K) force
    those inline decisions, `changed` (of `decided`) others of `function`. Every
    other trace observes a normal compile."""
    from gruntz.tool import cl, limits
    from gruntz.tool.wine import winepath

    if rules is not None and any(records.values()):
        raise ValueError("allocation tracing requires an unmodified inline pass")
    c2 = overlay(told)
    log = out.with_suffix(".trace")
    if records.get("colors"):
        records["registers"] = True             # they close the record of a function
    env = {"GRUNTZ_C2_TRACE": winepath(log), **settings_for(**records), **(changed or {})}
    if function is not None:
        env["GRUNTZ_C2_FUNCTION"] = function
    if rules is not None:
        rule_file = out.with_suffix(".rules")
        rule_file.write_text("".join(f"{line}\n" for line in rules))
        env["GRUNTZ_C2_FORCE"] = winepath(rule_file)
    with limits.trace(log) as bounded, settings(env):
        cl.compile(src, out, [*flags, f"/B2{winepath(c2)}"], log=bounded)
        return whole(log)


def _fields(words: list[str]) -> dict[str, str]:
    return dict(word.split("=", 1) for word in words)


def parse(text: str) -> dict:
    """Every root of one traced back-end pass, in compile order.

    A site's `expanded` is True when C2 admitted it (every gate passed) and
    walked its body. C2 refuses some admitted sites later, from the call's
    context: `charged` records whether that happened after the site's cost
    was charged to the budget and running size."""
    lines = text.splitlines()
    if lines and lines[0].startswith("refused"):
        raise ValueError("the shim refused to hook: " + lines[0])
    if "begin" not in lines or "end" not in lines:
        raise ValueError("the trace is truncated (no begin/end record)")
    names: dict[str, str] = {}
    roots: list[dict] = []
    root: dict | None = None
    site: dict | None = None
    for line in lines:
        kind, _, rest = line.partition(" ")
        if kind == "sym":
            address, name = rest.split(" ", 1)
            names[address] = name
        elif kind == "main":
            words = rest.split()
            fields = _fields(words[1:])
            cb = int(fields["cb"])
            root = dict(symbol=names[words[0]], cb=cb, key=int(fields.get("key", "0"), 16),
                        initial_budget=min(35000, max(1000, 2 * cb)), sites=[])
            roots.append(root)
            site = None
        elif kind == "site":
            fields = _fields(rest.split())
            if root is None or names.get(fields["root"]) != root["symbol"]:
                raise ValueError("an inline site precedes its root record")
            cb, budget = int(fields["cb"]), int(fields["budget"])
            site = dict(symbol=names[fields["callee"]], owner=names[fields["owner"]],
                        depth=int(fields["depth"]), allow=int(fields["allow"]),
                        budget=budget, remaining=int(fields["remain"]), cb=cb,
                        running=int(fields["running"]), key=int(fields.get("key", "0"), 16),
                        line=int(fields.get("line", 0)),
                        budget_allows=cb <= FREE or budget >= cb,
                        args_match=False, admitted=False, charged=False, expanded=False)
            root["sites"].append(site)
        elif kind == "args":
            if site is None:
                raise ValueError("an argument-count record follows no site")
            fields = _fields(rest.split())
            site["args_match"] = fields["actual"] == fields["formal"]
        elif kind == "force":
            if site is None:
                raise ValueError("a force record follows no site")
            site["forced"] = _fields(rest.split())["action"]
        elif kind == "admit":
            if site is None:
                raise ValueError("an admit record follows no site")
            site["admitted"] = True
        elif kind == "charge":
            if site is None or not site["admitted"]:
                raise ValueError("a charge record follows no admitted site")
            site["charged"] = True
        elif kind == "body":
            if site is None or not site["admitted"]:
                raise ValueError("a body walk follows no admitted site")
            fields = _fields(rest.split())
            site["expanded"] = True
            site["share"] = int(fields["share"])
    return dict(roots=roots)


def places(text: str) -> list[tuple[int, bool, str]]:
    """[(offset of the body, in the precompiled header's stream?, function)]
    of an `order` trace, as the back end's list has them."""
    rows = []
    for line in text.splitlines():
        if line.startswith("place "):
            _kind, at, flags, name = line.split(" ", 3)
            rows.append((int(at), bool(int(flags, 16) & 1), name))
    return sorted(rows, key=lambda row: row[0])


def print_order(unit: str, root: str | None) -> int:
    src, flags = unit_source(unit)
    out = TRACES / f"{unit}.order.obj"
    out.parent.mkdir(parents=True, exist_ok=True)
    print("offset   stream  function")
    for at, header, name in places(compile_traced(src, flags, out, order=True)):
        if not root or root in name:
            print(f"{at:>7,}  {'header' if header else 'unit':<6}  {name}")
    return 0


def unit_source(unit: str) -> tuple[Path, list[str]]:
    """The unit's source and the flags the build compiles it with. What its
    functions are told goes to `compile_traced` apart."""
    from gruntz.graph import pch
    from gruntz.graph.emit import load_units

    _manifest, units = load_units()
    for entry in units:
        if entry["unit"] == unit:
            return REPO / entry["source"], [
                *entry["cflags"], *pch.ensure(unit)]
    raise SystemExit(f"inline-trace: no unit {unit!r} in config/units.toml")


#: cl 5.0 names an anonymous namespace after its file and a number that
#: changes between compiles (`?x@?A0xfadersine.cpp1177419789@@...`); its
#: length varies, so file offsets move with it.
_ANONYMOUS = re.compile(rb"(\.(?:cpp|c))\d+(?=@)")


def _comparable(data: bytes) -> tuple:
    """The object as two compiles of unchanged source agree on it: sections
    (data and relocations) and symbols (resolved names, values, auxiliary
    records), with no file offsets, no TimeDateStamp and anonymous-namespace
    numbers removed."""
    from gruntz.compare.canonicalize import SYMBOL_SIZE, CoffObject

    coff = CoffObject(data)

    def mask(raw: bytes) -> bytes:
        return _ANONYMOUS.sub(rb"\1", raw)
    # An uninitialized section (.bss) has a size and no file data.
    sections = tuple(
        (section.name, section.characteristics, section.raw_size if not section.raw_offset else
         mask(coff.data[section.raw_offset:section.raw_offset + section.raw_size]),
         tuple((r.site, r.symbol_index, r.typ) for r in coff.relocations
               if r.section == section.index))
        for section in coff.sections)
    symbols = tuple(
        (mask(symbol.name.encode("latin-1")), symbol.value, symbol.section, symbol.typ,
         symbol.storage_class,
         coff.data[symbol.offset + SYMBOL_SIZE:symbol.offset + SYMBOL_SIZE * (1 + symbol.aux_count)])
        for symbol in coff.symbols.values())
    return sections, symbols


def object_sha(path: Path) -> str:
    return hashlib.sha256(repr(_comparable(path.read_bytes())).encode()).hexdigest()


def _input_key(src: Path) -> str:
    """What a cached trace was made from. Front-end costs can change while
    the object does not, so the source and the newest header count too."""
    newest = max((p.stat().st_mtime_ns for p in (REPO / "include").rglob("*.h")), default=0)
    return hashlib.sha256(src.read_bytes() + str(newest).encode()).hexdigest()


def verified_compile(unit: str, out: Path, *,
                     registers: bool = False, stack: bool = False,
                     colors: bool = False) -> tuple[str, Path, list[str], Path]:
    """(the trace, the source, its flags, the object it was compared with): the
    traced compile has to make the object of the build, or, where the tree is
    newer than that, what an untraced compile of the tree makes."""
    from gruntz import graph, names_in_front
    from gruntz.names_in_front.compiler import flag
    from gruntz.tool import cl

    src, flags = unit_source(unit)
    expected = REPO / graph.BASE_DIR / f"{unit}.obj"
    command = "stack-trace" if stack else "register-trace" if registers or colors else "inline-trace"
    out.parent.mkdir(parents=True, exist_ok=True)
    told = names_in_front.told(unit)
    text = compile_traced(src, flags, out, registers=registers, stack=stack, colors=colors,
                          told=told)
    made = _comparable(out.read_bytes())
    if expected.is_file() and made == _comparable(expected.read_bytes()):
        return text, src, flags, expected
    plain = out.with_suffix(".plain.obj")
    cl.compile(src, plain, [*flags, *flag(told)])
    if made != _comparable(plain.read_bytes()):
        raise SystemExit(f"{command}: the traced object differs from an untraced compile of "
                         f"{src.name}")
    print(f"[{command}] {unit} or a header of it is newer than the build; this is the tree "
          "as it stands", file=sys.stderr)
    return text, src, flags, plain


def trace_unit(unit: str) -> dict:
    """Trace one unit and cache its verified inline decisions."""
    work = TRACES / unit
    text, src, flags, expected = verified_compile(unit, work / f"{unit}.obj")
    report = parse(text)
    report.update(unit=unit, source=str(src.relative_to(REPO)), flags=flags,
                  shim_sha256=_shim_sha(), input_sha256=_input_key(src),
                  object_sha256=object_sha(expected))
    (TRACES / f"{unit}.json").write_text(json.dumps(report, indent=1) + "\n")
    return report


def load(unit: str, *, refresh: bool = False) -> dict:
    """A unit's trace, re-traced when missing, stale or `refresh`."""
    from gruntz import graph

    path = TRACES / f"{unit}.json"
    expected = REPO / graph.BASE_DIR / f"{unit}.obj"
    if not refresh and path.is_file() and expected.is_file():
        report = json.loads(path.read_text())
        if report.get("shim_sha256") == _shim_sha() \
                and report.get("object_sha256") == object_sha(expected) \
                and report.get("input_sha256") == _input_key(unit_source(unit)[0]):
            return report
    return trace_unit(unit)


def trial_flags(made, *, told: bool = True) -> list[str]:
    """Everything that a source `gruntz.graph.trial` has just built was compiled
    with: the precompiled header and, with `told`, the told back end too."""
    from gruntz.graph import pch
    from gruntz.names_in_front.compiler import flag
    image = [] if made.pch is None else pch.ensure(made.unit) if made.pch[0] == pch.AUTO \
        else pch.use_flags(*made.pch)
    return [*made.flags, *(flag(made.told) if told else []), *image]


def compile_trial(made, **kinds) -> str:
    """The trace text of a trial; `kinds` are those of `compile_traced`. The
    traced compile has to reproduce the trial's own object."""
    from gruntz.tool import ToolError
    out = made.work / "trace" / f"{made.unit}.obj"
    out.parent.mkdir(exist_ok=True)
    text = compile_traced(made.source, trial_flags(made, told=False), out,
                          told=made.told, **kinds)
    if _comparable(out.read_bytes()) != _comparable(made.object.read_bytes()):
        raise ToolError("the traced object differs from the untraced one")
    return text


def trace_trial(made) -> dict:
    """The inline decisions of a trial, under the names of the build."""
    from gruntz.graph.trial_names import translator
    named = translator(made.names)
    report = dict(parse(compile_trial(made)), unit=made.unit)
    for root in report["roots"]:
        root["symbol"] = named(root["symbol"])
        for site in root["sites"]:
            site.update(symbol=named(site["symbol"]), owner=named(site["owner"]))
    return report


def verdict(site: dict) -> str:
    """What C2 did with one site, and why."""
    return ("expands" if site["expanded"] else
            "context refusal, charged" if site["charged"] else
            "context refusal" if site["admitted"] else
            "args differ" if not site["args_match"] else
            "depth" if site["depth"] > site["allow"] else
            "budget" if not site["budget_allows"] else
            "size cap" if site["running"] > 35000 else "refused")


def deciding_otherwise(report: dict, other: dict) -> tuple[list[dict], int]:
    """(the roots of `report` whose sites or decisions are not those of
    `other`, how many more differ only in a cost)."""
    def decisions(root):
        return [(s["symbol"], s["depth"], verdict(s)) for s in root["sites"]]
    theirs = {root["symbol"]: root for root in other["roots"]}
    changed, costs = [], 0
    for root in report["roots"]:
        was = theirs.get(root["symbol"])
        if was is None or decisions(was) != decisions(root):
            changed.append(root)
        elif (was["cb"], [s["cb"] for s in was["sites"]]) != \
                (root["cb"], [s["cb"] for s in root["sites"]]):
            costs += 1
    return changed, costs


def _print(report: dict, needle: str | None) -> None:
    for root in report["roots"]:
        if needle and needle not in root["symbol"]:
            continue
        if not root["sites"] and needle is None:
            continue
        print(f"{root['symbol']}  cb={root['cb']} budget={root['initial_budget']}")
        for index, site in enumerate(root["sites"]):
            print(f"  #{index:<3} {'  ' * (site['depth'] - 1)}{site['symbol']}  "
                  f"cb={site['cb']} budget={site['budget']} remain={site['remaining']} "
                  f"running={site['running']}  {verdict(site)}")


def try_sources(unit: str, files: list, needle: str | None) -> int:
    """Trace alternative sources of `unit`, each against the tree's trace."""
    from gruntz.graph import trial
    if trial.missing(files, "inline-trace"):
        return 2
    tree = None
    if not needle:
        try:
            tree = load(unit)
        except SystemExit as error:
            print(f"{error}\nevery root is listed: there is no trace of the tree "
                  "to compare with", file=sys.stderr)
    found, failed = trial.each(unit, files, "inline-trace",
                               lambda made: (trace_trial(made), made.relabelled()))
    for _number, path, (report, relabelled) in found:
        if tree is None:
            print(f"== {path}")
        else:
            roots, costs = deciding_otherwise(report, tree)
            print(f"== {path}: {len(roots)} root(s) decide otherwise than the "
                  f"tree's, {costs} more differ in a cost only")
            report = dict(report, roots=roots)
        print("".join(f"  {line}\n" for line in relabelled), end="")
        _print(report, needle)
    return 1 if failed else 0


def main(argv=None) -> int:
    ap = argparse.ArgumentParser(prog="gruntz walls inline-trace",
                                 description=__doc__.split("\n\n")[1])
    ap.add_argument("unit", type=unit_name)
    ap.add_argument("--root", help="only roots whose mangled name contains TEXT")
    ap.add_argument("--refresh", action="store_true", help="re-trace even when current")
    ap.add_argument("--json", action="store_true")
    ap.add_argument("--order", action="store_true",
                    help="the list of functions by the place of their bodies, "
                         "which decides their order in the object")
    from gruntz.graph import trial
    from gruntz.tool import limits
    limits.options(ap)
    trial.option(ap, "trace a trial (without --root, the roots that decide "
                     "otherwise than the tree's)")
    args = trial.parse(ap, argv)
    if args.order:
        if args.tries or args.json:
            ap.error("--order prints the tree's unit as text")
        return print_order(args.unit, args.root)
    if args.tries:
        if args.json or args.refresh:
            ap.error("--try prints text and is never cached")
        return try_sources(args.unit, args.tries, args.root)
    report = load(args.unit, refresh=args.refresh)
    if args.json:
        roots = [r for r in report["roots"] if not args.root or args.root in r["symbol"]]
        json.dump(dict(report, roots=roots), sys.stdout, indent=1)
        print()
    else:
        _print(report, args.root)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
