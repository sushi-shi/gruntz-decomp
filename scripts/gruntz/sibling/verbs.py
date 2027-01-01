"""gruntz.sibling.verbs - the five verbs' reports."""

from __future__ import annotations

import sys

from gruntz.core.paths import BUILD, retail_exe
from gruntz.sibling import builds as cfg
from gruntz.sibling import functions as fns
from gruntz.sibling import listing, tables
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

def _describe(row: dict) -> str:
    s = row["s"]
    at = f"0x{row['a']:x}" if "a" in row else "-"
    if s == tables.SAME:
        extra = f"  ({row['n']} copies)" if row["n"] > 1 else ""
        return f"{s:<9} {at}{extra}"
    if s in (listing.SAME_MIX, listing.CHANGED):
        return (f"{s:<9} {at}  size {row['size']}, {row['nb']} instructions, "
                f"{row['differ']} differ, placed by {row['how']}")
    if s == tables.SHORT and "a" in row:
        return f"{s:<9} {at}  (not compared; bytes agree at the expected place)"
    return f"{s:<9} {at}"


def find(args) -> int:
    ref, functions, have, rows = _tables(args)
    try:
        fn = fns.resolve(args.function, functions, ref.image_base)
    except LookupError as e:
        raise Unavailable(str(e)) from e
    pattern = tables.retail_pattern(ref, fn)
    best = "-" if fn.best is None else f"{fn.best:.2f}"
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
    return 1 if differs else 0


# -- census -------------------------------------------------------------------

CENSUS_HEADER = ["rva", "size", "unit", "function", "max", "compared",
                 "same", "differs"]


def census(args) -> int:
    ref, functions, have, rows = _tables(args)
    out = []
    for fn in functions:
        if args.unmatched and (fn.best is None or fn.best >= 100.0):
            continue
        mine = {b.key: rows[b.key][fn.rva] for b in have}
        short = all(r["s"] == tables.SHORT for r in mine.values())
        out.append([
            f"0x{fn.rva:x}", str(fn.size), fn.unit, fn.name,
            "" if fn.best is None else f"{fn.best:.2f}",
            "short" if short else str(tables.retail_pattern(ref, fn).fixed),
            ",".join(k for k, r in mine.items() if r["s"] == tables.SAME),
            ",".join(f"{k}:{r['s']}" for k, r in mine.items()
                     if r["s"] in tables.DIFFERENT)])
    if args.tsv:
        from gruntz.core.tsv import write
        banner = ["# gruntz sibling census"
                  + (" --unmatched" if args.unmatched else "")
                  + ": per retail function, the builds holding it unchanged "
                    "and the Gruntz builds holding another version."]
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
    print(f"{'build':<{width}}  {'family':<8}  {'linked':<10}  {'same':>5}  "
          f"{'same-mix':>8}  {'changed':>7}  {'unplaced':>8}", file=report)
    below = {f.rva for f in functions
             if f.best is not None and f.best < 100.0}
    second: set[int] = set()
    for b in have:
        count = dict.fromkeys((tables.SAME, *tables.DIFFERENT), 0)
        for rva, row in rows[b.key].items():
            if rva in listed and row["s"] in count:
                count[row["s"]] += 1
                if row["s"] in (listing.SAME_MIX, listing.CHANGED):
                    second.add(rva)
        gruntz = b.family == "gruntz"
        cells = [f"{count[s]:>{w}}" if gruntz else f"{'-':>{w}}"
                 for s, w in ((listing.SAME_MIX, 8), (listing.CHANGED, 7),
                              (tables.UNPLACED, 8))]
        print(f"{b.key:<{width}}  {b.family:<8}  {b.linked:<10}  "
              f"{count[tables.SAME]:>5}  " + "  ".join(cells), file=report)
    print(f"{len(second & below)} functions below MAX 100 have a located "
          f"second version in a Gruntz build ({len(second)} functions in all)",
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

    left, _size = tables.Listings(ref, {fn.rva: fn.size}, []).code(fn.rva, ours)
    right, size = tables.Listings(
        sib, {}, sorted(a for a, rva in placed.items()
                        if table[rva]["s"] == tables.SAME)).code(start, theirs)
    verdict = listing.compare(left, right)
    print(f"retail 0x{fn.rva:x} ({fn.size} bytes, {verdict.left} instructions)"
          f"  vs  {build.key} 0x{start:x} ({size} bytes, {verdict.right} "
          f"instructions)")
    print(f"{fn.unit or '-'}  {fn.name or '-'}")
    print(f"{verdict.cls}: {verdict.differ} instructions differ")
    print()
    for line in listing.side_by_side(left, right, args.width):
        print(line)
    return 1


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
        best = f"{entry['best']:.2f}" if entry else "-"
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
               "diff": diff, "check": check}[verb]
    try:
        return handler(args)
    except (Unavailable, ImageError, ToolError) as e:
        _err(str(e))
        return 2
