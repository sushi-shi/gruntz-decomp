"""gruntz.sibling.verbs - the verbs' reports."""

from __future__ import annotations

import sys
from collections import Counter

from gruntz.core.paths import BUILD, retail_exe
from gruntz.core.score import percent
from gruntz.sibling import builds as cfg
from gruntz.sibling import functions as fns
from gruntz.sibling import listing, search, shape, tables
from gruntz.sibling.codes import Codes
from gruntz.sibling.image import ImageError, Program
from gruntz.sibling.mask import MIN_COMPARE, find_all, matches_at
from gruntz.tool import ToolError

BASE_OBJS = BUILD / "objdiff/base"
RETAIL = "retail"


class Unavailable(Exception):
    """A prerequisite is missing; the message says which."""


def _err(*lines: str) -> None:
    for line in lines:
        print(f"[sibling] {line}", file=sys.stderr)


def _reference() -> Program:
    try:
        return Program(retail_exe())
    except ImageError as e:
        raise Unavailable(f"retail image unreadable: {e}") from e


def _configured(args):
    """(builds, {key: path}); problems are printed, never raised."""
    try:
        builds, search = cfg.load(), cfg.roots(args.root)
    except cfg.ConfigError as e:
        raise Unavailable(str(e)) from e
    found, problems = cfg.find(builds, search,
                               rescan=getattr(args, "rescan", False))
    _err(*problems)
    return builds, found


def _tables(args, only: str | None = None):
    """(ref, functions, builds found, {key: rows})."""
    builds, found = _configured(args)
    if only is not None:
        if only not in {b.key for b in builds}:
            raise Unavailable(f"no build {only!r} in {cfg.CONFIG_FILE.name} "
                              f"(have: {', '.join(b.key for b in builds)})")
        if only not in found:
            raise Unavailable(f"build {only!r} was not found under the root")
    have = [b for b in builds if b.key in found
            and (only is None or b.key == only)]
    missing = [b.key for b in builds if b.key not in found]
    if missing and only is None:
        _err(f"not found, left out: {', '.join(missing)}")
    if not have:
        raise Unavailable("no configured build is available")
    ref = _reference()
    functions = fns.load()
    rows = tables.load_tables(
        ref, functions, [(b.key, found[b.key], b.family, b.sha256) for b in have],
        jobs=args.jobs, refresh=getattr(args, "refresh", False))
    return ref, functions, have, rows


# -- status -------------------------------------------------------------------

def status(args) -> int:
    builds, found = _configured(args)
    search = cfg.roots(args.root)
    for root in search:
        print(f"root: {root}")
    width = max(len(b.key) for b in builds)
    for b in builds:
        if b.key in found:
            where = found[b.key]
            for root in search:
                if where.is_relative_to(root):
                    where = where.relative_to(root)
            state = f"found    {where}"
        else:
            state = f"MISSING  {b.file}, {b.size} bytes, sha256 {b.sha256[:16]}..."
        print(f"{b.key:<{width}}  {b.family:<8}  {b.linked}  {state}")
    print(f"{len(found)} of {len(builds)} builds found")
    if len(found) < len(builds) and search and not args.rescan:
        print("a root is walked once; after adding files run "
              "`gruntz sibling status --rescan`")
    return 0 if len(found) == len(builds) else 1


# -- find ---------------------------------------------------------------------

def _numbers(row: dict) -> list[shape.Number]:
    return [shape.Number(kind, left, right, False)
            for kind, left, right, n in row["nums"] for _ in range(n)]


def _measure(row: dict) -> str:
    """How far a counterpart is from retail, in numbers."""
    parts = []
    if row["s"] != shape.SAME_SHAPE:
        parts.append(f"{row['differ']} of {max(row['na'], row['nb'])} "
                     f"instructions differ")
    numbers = sum(n for *_x, n in row["nums"])
    parts.append(f"{numbers} number{'' if numbers == 1 else 's'} differ"
                 f"{'s' if numbers == 1 else ''}")
    return ", ".join(parts)


def _describe(row: dict) -> str:
    s = row["s"]
    at = f"0x{row['a']:x}" if "a" in row else "-"
    if s == tables.SAME:
        extra = f"  ({row['n']} copies)" if row["n"] > 1 else ""
        return f"{s:<10} {at}{extra}"
    if s in tables.SECOND:
        return (f"{s:<10} {at}  size {row['size']}, {row['nb']} instructions; "
                f"{_measure(row)}; {row['words']}  [{row['conf']}: "
                f"{row['how']}]")
    if s == tables.SHORT and "a" in row:
        return f"{s:<10} {at}  (not compared; bytes agree at the expected place)"
    return f"{s:<10} {at}"


def _never_searched(instructions: int) -> str:
    """What to say of a function that is too short to be looked for."""
    if instructions >= search.MIN_INSTRUCTIONS:
        return ""
    return (f"  {instructions} instructions: a function of fewer than {search.MIN_INSTRUCTIONS} is "
            "only looked for by its exact bytes, never by shape or content, so a build may "
            "hold another version of it that is not listed")


def find(args) -> int:
    ref, functions, have, rows = _tables(args)
    try:
        fn = fns.resolve(args.function, functions, ref.image_base)
    except LookupError as e:
        raise Unavailable(str(e)) from e
    pattern = tables.retail_pattern(ref, fn)
    best = "-" if fn.best is None else percent(fn.best)
    print(f"0x{fn.rva:x}  {fn.unit or '-'}  {fn.name or '-'}")
    compared = f"{pattern.fixed} bytes compared" if pattern.comparable else \
        f"too short to compare ({pattern.fixed} fixed bytes)"
    print(f"  size {fn.size}, {compared}, MAX {best}")
    width = max(len(b.key) for b in have)
    differs = False
    for b in have:
        row = rows[b.key][fn.rva]
        differs |= row["s"] in tables.DIFFERENT
        print(f"  {b.key:<{width}}  {b.family:<8}  {b.linked}  {_describe(row)}")
        if row["s"] in tables.SECOND and row["nums"]:
            print(f"  {'':<{width}}  {shape.summary(_numbers(row))}")
    if note := _never_searched(len(Codes(ref, {fn.rva: fn.size}, [fn.rva]).insns(fn.rva))):
        print(note)
    return 1 if differs else 0


# -- census -------------------------------------------------------------------

FAMILIES = ("gruntz", "claw", "medieval")
CENSUS_HEADER = ["rva", "size", "unit", "function", "max", "compared",
                 "same", *FAMILIES, "reading"]


def _cell(key: str, row: dict) -> str:
    """One build's version in a table: status, build, distance."""
    if row["s"] in tables.SECOND:
        return f"{row['s']} {key}: {_measure(row)}" \
               + ("" if row["conf"] == "sure" else " (likely)")
    return f"{row['s']} {key}" if row["s"] == tables.SAME else ""


def census(args) -> int:
    ref, functions, have, rows = _tables(args)
    out = []
    for fn in functions:
        if args.unmatched and (fn.best is None or fn.best >= 100.0):
            continue
        mine = {b.key: rows[b.key][fn.rva] for b in have}
        short = all(r["s"] == tables.SHORT for r in mine.values())
        best = {}
        for b in have:
            row = mine[b.key]
            if b.family not in best or tables.worth(row) \
                    < tables.worth(mine[best[b.family]]):
                best[b.family] = b.key
        top = min(best.values(), key=lambda key: tables.worth(mine[key]))
        out.append([
            f"0x{fn.rva:x}", str(fn.size), fn.unit, fn.name,
            "" if fn.best is None else f"{fn.best:.2f}",
            "short" if short else str(tables.retail_pattern(ref, fn).fixed),
            ",".join(k for k, r in mine.items() if r["s"] == tables.SAME),
            *(_cell(best[f], mine[best[f]]) if f in best else ""
              for f in FAMILIES),
            mine[top]["words"] if mine[top]["s"] in tables.SECOND else ""])
    if args.tsv:
        from gruntz.core.tsv import write
        banner = ["# gruntz sibling census"
                  + (" --unmatched" if args.unmatched else "")
                  + ": per retail function, the builds holding it unchanged "
                    "and per family the version that says most about the "
                    "source: another compiled version before the same "
                    "instructions around another layout, and that before "
                    "unchanged bytes. The reading is that of the best one."]
        write(args.tsv, banner, CENSUS_HEADER, out)
    else:
        print("\t".join(CENSUS_HEADER))
        for line in out:
            print("\t".join(line))
    report = sys.stderr if not args.tsv else sys.stdout
    listed = {int(line[0], 16) for line in out}
    compared = sum(1 for line in out if line[5] != "short")
    print(f"{len(out)} functions listed, {compared} long enough to compare "
          f"({MIN_COMPARE}+ fixed bytes)", file=report)
    width = max(len(b.key) for b in have)
    columns = (tables.SAME, *tables.SECOND, tables.UNPLACED)
    print(f"{'build':<{width}}  {'family':<8}  {'linked':<10}  "
          + "  ".join(f"{c:>10}" for c in columns), file=report)
    for b in have:
        count = Counter(row["s"] for rva, row in rows[b.key].items()
                        if rva in listed)
        cells = [str(count[c]) if b.family == "gruntz" or c != tables.UNPLACED
                 else "-" for c in columns]
        print(f"{b.key:<{width}}  {b.family:<8}  {b.linked:<10}  "
              + "  ".join(f"{c:>10}" for c in cells), file=report)
    below = {f.rva for f in functions
             if f.best is not None and f.best < 100.0} & listed
    for what, families in (("another Gruntz build", ("gruntz",)),
                           ("another game", ("claw", "medieval"))):
        tabs = [rows[b.key] for b in have if b.family in families]
        second = {rva for t in tabs for rva in listed
                  if tables.second_version(t[rva])}
        held = {rva for t in tabs for rva in listed
                if t[rva]["s"] in (tables.SAME, *tables.SECOND)}
        print(f"{what}: {len(held & below)} functions below MAX 100 are "
              f"there, {len(second & below)} of them as a second compiled "
              f"version ({len(held)} and {len(second)} of all listed)",
              file=report)
    if args.tsv:
        print(f"table written to {args.tsv}")
    return 0


# -- diff ---------------------------------------------------------------------

def diff(args) -> int:
    ref, functions, have, rows = _tables(args, only=args.build)
    build, table = have[0], rows[args.build]
    try:
        fn = fns.resolve(args.function, functions, ref.image_base)
    except LookupError as e:
        raise Unavailable(str(e)) from e
    _builds, found = _configured(args)
    sib = Program(found[build.key])
    row = table[fn.rva]
    if args.at is not None:
        try:
            start = int(args.at, 16)
        except ValueError as e:
            raise Unavailable(f"--at {args.at!r} is not a hex address") from e
        if start >= sib.image_base:
            start -= sib.image_base
    elif "a" in row:
        start = row["a"]
    else:
        print(f"0x{fn.rva:x} {fn.name}: {row['s']} in {build.key}; no "
              f"counterpart is known (name one with --at ADDRESS)")
        return 1
    if row["s"] == tables.SAME and args.at is None:
        print(f"0x{fn.rva:x} {fn.name}: unchanged in {build.key} at "
              f"0x{start:x} (link-filled fields masked)")
        return 0

    placed = {r["a"]: rva for rva, r in table.items()
              if "a" in r and not r.get("ambiguous")}
    mapped = set(placed.values())

    def ours(target: int) -> str:
        rva = ref.through_thunk(target - ref.image_base)
        return f"fn 0x{rva:x}" if rva in mapped else "?"

    def theirs(target: int) -> str:
        rva = placed.get(sib.through_thunk(target - sib.image_base))
        return f"fn 0x{rva:x}" if rva is not None else "?"

    left, _size = Codes(ref, {fn.rva: fn.size}, []).code(fn.rva)
    known = sorted(a for a, rva in placed.items()
                   if table[rva]["s"] == tables.SAME)
    extent = {start: row["size"]} if row.get("a") == start and "size" in row \
        else {}
    right, size = Codes(sib, extent, known).code(start)
    verdict = shape.compare(left, right)
    print(f"retail 0x{fn.rva:x} ({fn.size} bytes, {verdict.left} instructions)"
          f"  vs  {build.key} 0x{start:x} ({size} bytes, {verdict.right} "
          f"instructions)")
    print(f"{fn.unit or '-'}  {fn.name or '-'}")
    print(f"{verdict.cls}: {verdict.differ} instructions and "
          f"{len(verdict.numbers)} numbers differ: {verdict.words}")
    if verdict.numbers:
        print(f"numbers: {shape.summary(verdict.numbers, 24)}")
    where = shape.regions(left, right, shape.matching(left, right))
    if where:
        print(f"differs at, in retail ({len(where)} place"
              f"{'' if len(where) == 1 else 's'}; instructions here/there): "
              + ", ".join(_place(r, ref.image_base) for r in where))
    print()
    rows = listing.side_by_side(_lines(ref, left, fn.size, ours),
                                _lines(sib, right, size, theirs), args.width)
    for line in listing.around(rows, args.width, args.context):
        print(line)
    return 1


def _place(region: shape.Region, base: int) -> str:
    lo, hi = region.lo - base, region.hi - base
    where = f"0x{lo:x}" if lo == hi else f"0x{lo:x}-0x{hi:x}"
    return f"{where} ({region.left}/{region.right})"


def _lines(prog: Program, code: list[shape.Insn], size: int,
           callee) -> list[listing.Line]:
    if not code:
        return []
    lo = code[0].at
    return listing.lines(code, prog.body(lo - prog.image_base,
                                         code[-1].end - lo),
                         lo + size, prog.absolute_range, callee)


# -- ours ----------------------------------------------------------------------

def _distance(verdict: shape.Verdict) -> tuple:
    """Sorts versions by how far the code of ours is from them."""
    return (verdict.differ, verdict.kind != "layout", len(verdict.numbers))


def _far(verdict: shape.Verdict) -> str:
    numbers = len(verdict.numbers)
    return f"{verdict.differ} instructions, {numbers} numbers"


def reproduced(verdict: shape.Verdict, layout: set) -> bool:
    """Our code is that version: every instruction is equal, and each number
    that differs does so as the layout of the other game makes it."""
    return verdict.cls == shape.SAME_SHAPE and all(
        (n.kind, n.left, n.right) in layout for n in verdict.numbers)


def ours(args) -> int:
    from gruntz.sibling.objects import object_codes

    ref, functions, have, rows = _tables(args)
    if args.functions:
        try:
            wanted = [fns.resolve(token, functions, ref.image_base)
                      for token in args.functions]
        except LookupError as e:
            raise Unavailable(str(e)) from e
    else:
        wanted = [f for f in functions if f.best is not None and f.best < 100.0]
    _builds, found = _configured(args)
    programs: dict[str, Program] = {}
    layouts: dict[str, set] = {}
    compiled: dict[str, dict] = {}
    retail = Codes(ref, {f.rva: f.size for f in functions}, [])
    told = near = 0
    for fn in wanted:
        if fn.unit not in compiled:
            path = BASE_OBJS / f"{fn.unit}.obj"
            compiled[fn.unit] = object_codes(path) if path.is_file() else {}
        mine = compiled[fn.unit].get(fn.name)
        if not mine:
            _err(f"no compiled {fn.name} in {fn.unit}")
            continue
        to_retail = shape.compare(mine, retail.insns(fn.rva))
        versions: dict[tuple, tuple] = {}
        for b in have:
            row = rows[b.key][fn.rva]
            if not tables.second_version(row):
                continue
            if b.key not in programs:
                programs[b.key] = Program(found[b.key])
                layouts[b.key] = set() if b.family == "gruntz" \
                    else tables.layout_pairs(rows[b.key])
            code = Codes(programs[b.key], {row["a"]: row["size"]},
                         []).insns(row["a"])
            key = tuple((x.token, x.compared) for x in code)
            versions.setdefault(key, ([], code))[0].append(b.key)
        scored = []
        for keys, code in versions.values():
            verdict = shape.compare(mine, code)
            scored.append((verdict, keys,
                           reproduced(verdict, layouts[keys[0]])))
        scored.sort(key=lambda v: (not v[2], _distance(v[0])))
        better = [v for v in scored
                  if v[2] or v[0].differ < to_retail.differ]
        if reproduced(to_retail, set()):
            better = []
        if not better and not args.functions:
            continue
        told += any(same for _verdict, _keys, same in better)
        near += bool(better)
        best = "-" if fn.best is None else percent(fn.best)
        print(f"0x{fn.rva:x}  {fn.unit}  {fn.name}  MAX {best}")
        print(f"    retail: {_far(to_retail)} differ")
        for verdict, keys, same in (scored if args.functions else better):
            mark = "  <- reproduced" if same else ""
            print(f"    {', '.join(keys)}: {_far(verdict)} differ{mark}")
    print(f"{len(wanted)} functions asked: our code is nearer to another "
          f"build's version than to retail's in {near}, and is that version in "
          f"{told}")
    return 0


# -- check --------------------------------------------------------------------

def check(args) -> int:
    from gruntz.sibling.objects import object_functions
    from gruntz.verify.baseline import load as load_baseline

    path = BASE_OBJS / f"{args.unit}.obj"
    if not path.is_file():
        raise Unavailable(f"no compiled object {path} (run `gruntz match "
                          f"{args.unit}` first)")
    try:
        ours = object_functions(path)
    except (ValueError, OSError) as e:
        raise Unavailable(f"{path}: {e}") from e
    if args.function:
        ours = [f for f in ours if args.function in f.name]
        if not ours:
            raise Unavailable(f"{path.name} defines no function matching "
                              f"{args.function!r}")
    builds, found = _configured(args)
    programs = [(RETAIL, _reference())]
    for b in builds:
        if b.key in found:
            try:
                programs.append((b.key, Program(found[b.key])))
            except ImageError as e:
                _err(str(e))
    baseline = load_baseline()
    by_name = {name: f for (_unit, name), f in baseline.items()}
    print(f"{path.name}: {len(ours)} functions against "
          f"{len(programs)} builds ({', '.join(k for k, _p in programs)})")
    print("rva\tmax\tbytes\tcompared\tbuilds\tfunction")
    elsewhere = 0
    for fn in ours:
        entry = baseline.get((args.unit, fn.name)) or by_name.get(fn.name)
        rva = f"0x{entry['addr']:x}" if entry and entry["addr"] is not None else "-"
        best = percent(entry['best']) if entry else "-"
        if fn.pattern.fixed < args.min_bytes:
            where = "short"
        else:
            hits = []
            own = entry["addr"] if entry else None
            for key, prog in programs:
                if key == RETAIL and own is not None and matches_at(
                        prog.text, own - prog.text_rva, fn.pattern):
                    hits.append((key, own))
                elif at := find_all(prog.text, fn.pattern, 1):
                    # retail holds these bytes, but not where this function is
                    hits.append((f"{key}-elsewhere" if key == RETAIL else key,
                                 prog.text_rva + at[0]))
            where = (" ".join(f"{k}@0x{a:x}" if args.function else k
                              for k, a in hits) or "none")
            if hits and entry and entry["best"] < 100.0 \
                    and not any(k.startswith(RETAIL) for k, _a in hits):
                where += "  <- another build's version"
                elsewhere += 1
        print(f"{rva}\t{best}\t{fn.pattern.size}\t{fn.pattern.fixed}\t{where}"
              f"\t{fn.name}")
    if elsewhere:
        print(f"{elsewhere} function(s) below MAX 100 reproduce a sibling "
              f"build's bytes but not retail's")
    return 0


def run(verb: str, args) -> int:
    handler = {"status": status, "find": find, "census": census,
               "diff": diff, "ours": ours, "check": check}[verb]
    try:
        return handler(args)
    except (Unavailable, ImageError, ToolError) as e:
        _err(str(e))
        return 2
