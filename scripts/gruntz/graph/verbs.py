"""gruntz.graph.verbs - the three verbs that drive the graph.

    gruntz build [targets...] [-j N] [--force-delink] [-v]
    gruntz link  [--flat] [--order F] ...           -> `ninja candidate`
    gruntz match <unit|source>... [--scores]        -> the fast loop: compile,
                                                       label, delink, compare
                                                       only those units
    gruntz match <unit> --try FILE                  -> score another source of
                                                       the unit, tree untouched
    gruntz match [--reference R] [--all]            -> build, then the deltas
    gruntz play  [--retail]                         -> build + link, install
                                                       into the game env, run
                                                       scaled (play.sh)

`build` configures if the manifest is missing (after that ninja's generator
edge owns it) and runs the default target. `link` is the same graph with the
opt-in phase-2 target. `match <unit>` is the matching loop: it rebuilds only the
named units (an edited header is not propagated to other TUs), re-delinks only
when their labels changed, and prints which functions are below 100 now, which
moved in this run, and what the banked MAX would do (gruntz.graph.match_report);
everything else keeps its last build until `gruntz build`. Bare `match` builds
the compare target and reports the units whose objects CHANGED. Gates run only
for `gruntz build verify`, when preparing a merge.

"Changed" is decided by CONTENT, not mtime: gruntz.graph.cc writes objects
if-changed with the COFF timestamp stabilised, so a hash census before and
after the build names precisely the units whose codegen moved.
"""

from __future__ import annotations

import hashlib
import re
import subprocess
import sys
from pathlib import Path

from gruntz import graph
from gruntz.core.paths import REPO
from gruntz.core.score import percent


def toolchain_repinned() -> bool:
    """True when $MSVC_DIR/$DXSDK_DIR/the delinker no longer match the manifest.

    The generator edge cannot answer this: ninja reruns it from FILES, and the
    toolchain is environment. So the driver checks it before handing over. A
    re-pin must reconfigure rather than merely rebuild, because whether the
    `rc` edge exists at all is decided at configure time - that is how a
    pre-r3 shell silently produced a candidate with no `.rsrc`.
    """
    from gruntz.graph.emit import toolchain_id
    path = REPO / graph.TOOLCHAIN_ID
    if not path.exists():
        return (REPO / graph.NINJA).exists()
    return path.read_text() != toolchain_id()


#: A tracked input in the emitted manifest: a repo-relative path outside build/.
_TRACKED_INPUT = re.compile(
    r"(?<![^\s|:])(?:src|include|vendor|config|scripts)/[^\s$|:]+")


def missing_inputs() -> list[str]:
    """Tracked files the emitted manifest names that are not there any more.

    The header lists are baked at configure time, so after a header is deleted
    or renamed ninja stops with "missing and no known rule to make it" before
    its own generator edge can write the lists again."""
    try:
        text = (REPO / graph.NINJA).read_text(encoding="utf-8")
    except OSError:
        return []
    return sorted(rel for rel in set(_TRACKED_INPUT.findall(text))
                  if not (REPO / rel).exists())


def configure_if_needed(force: bool = False) -> None:
    """Emit build/build.ninja when it is absent, forced, the toolchain moved, or
    a file it names is gone."""
    repinned = toolchain_repinned()
    gone = [] if force or repinned else missing_inputs()
    if force or repinned or gone or not (REPO / graph.NINJA).exists():
        if repinned and not force:
            print("[configure] the pinned toolchain or delinker moved since this "
                  "manifest was written - reconfiguring", file=sys.stderr)
        elif gone:
            print(f"[configure] {len(gone)} file(s) of the build are gone: "
                  f"{', '.join(gone[:3])}{' ...' if len(gone) > 3 else ''} - "
                  "reconfiguring", file=sys.stderr)
        from gruntz.graph.emit import emit
        n, pruned = emit()
        print(f"[configure] wrote {graph.NINJA} ({n} units"
              + (f", pruned {pruned} orphan artifact(s)" if pruned else "") + ")")
        if gone and (still := missing_inputs()):
            raise SystemExit(f"[configure] config/units.toml names {still[0]}, which does "
                             "not exist: give the unit its source's new path, or drop "
                             "the unit")


def ninja(targets: list[str] = (), *, jobs: int | None = None,
          verbose: bool = False, keep_going: bool = False,
          extra: list[str] = ()) -> int:
    """Run ninja against the emitted manifest from the repo root."""
    argv = ["ninja", "-f", graph.NINJA]
    if jobs:
        argv += ["-j", str(jobs)]
    if verbose:
        argv.append("-v")
    if keep_going:
        argv += ["-k", "0"]
    argv += [*extra, *targets]
    from gruntz.core.usage import run_process
    return run_process(argv, cwd=REPO)


def object_census() -> dict[str, str]:
    """{unit: sha256} over the base objects present right now."""
    base = REPO / graph.BASE_DIR
    if not base.is_dir():
        return {}
    return {p.stem: hashlib.sha256(p.read_bytes()).hexdigest()
            for p in sorted(base.glob("*.obj"))}


def changed_units(before: dict[str, str], after: dict[str, str]) -> list[str]:
    return sorted(u for u in after if before.get(u) != after[u])


# --------------------------------------------------------------------------- #
# gruntz build
# --------------------------------------------------------------------------- #
def build_main(argv: list[str] | None = None) -> int:
    """Configure-if-needed, then ninja's default target."""
    import argparse
    ap = argparse.ArgumentParser(prog="gruntz build", description=build_main.__doc__)
    ap.add_argument("targets", nargs="*", help="ninja targets (default: all)")
    ap.add_argument("-j", "--jobs", type=int)
    ap.add_argument("-v", "--verbose", action="store_true")
    ap.add_argument("--reconfigure", action="store_true",
                    help="re-emit build/build.ninja before building")
    ap.add_argument("--force-delink", action="store_true",
                    help="drop the delink stamp so the delinker re-runs even "
                         "though bindings.tsv did not change")
    ap.add_argument("--moved", action="store_true",
                    help="then list every function whose score differs from the "
                         "banked one, and whether its unit's own source or only "
                         "a header changed (`gruntz verify status --moved`)")
    a = ap.parse_args(argv)
    configure_if_needed(a.reconfigure)
    if a.force_delink:
        (REPO / graph.DELINK_STAMP).unlink(missing_ok=True)
    rc = ninja(a.targets, jobs=a.jobs, verbose=a.verbose)
    if "verify" in a.targets:
        print_stale_rows()
    if not rc and not a.targets:
        print_told_summary()
        from gruntz.verify import moved
        moved.keep()
    if not rc and a.moved:
        from gruntz.verify.verbs import cmd_status
        return cmd_status(["--moved"])
    return rc


def print_stale_rows() -> None:
    """The last words of `gruntz build verify`: rows of the table of told counts
    that do not make their function exact any more. No gate: the check that
    compiles them (`gruntz names-in-front`) takes half a minute of an idle machine."""
    from gruntz import names_in_front
    from gruntz.names_in_front import table
    from gruntz.verify import scores
    if not names_in_front.TABLE.is_file() or not (REPO / graph.REPORT_JSON).exists():
        return
    now = scores.functions(scores.load(REPO / graph.REPORT_JSON))
    stale: dict[str, int] = {}
    for row in table.read(names_in_front.TABLE):
        if now.get((row.unit, row.function), 0.0) < table.EXACT:
            stale[row.unit] = stale.get(row.unit, 0) + 1
    if stale:
        print(f"\n[names-in-front] WARNING, not a gate: {sum(stale.values())} function(s) with a "
              "told count are not exact: " + ", ".join(
                  f"{unit} {count}" for unit, count in sorted(stale.items()))
              + ". `gruntz names-in-front --refresh` finds their counts again")


def print_told_summary() -> None:
    """After a full build: how many functions are exact only because the
    compiler is told a count of names in front (config/exact/)."""
    from gruntz import names_in_front
    from gruntz.verify import scores
    if not names_in_front.TABLE.is_file() or not (REPO / graph.REPORT_JSON).exists():
        return
    for line in names_in_front.summary(
            scores.functions(scores.load(REPO / graph.REPORT_JSON))):
        print(line)


# --------------------------------------------------------------------------- #
# gruntz link
# --------------------------------------------------------------------------- #
def manifest_targets() -> set[str]:
    """Every output the emitted manifest declares an edge for.

    Asked of the MANIFEST, not of `era_rc_available()`: the `.res` edge exists
    only when the toolchain carried rc.exe at CONFIGURE time, and $MSVC_DIR is
    not a declared input, so the emitter's answer and the file on disk can
    disagree. Requesting a target the manifest does not have is a hard
    `ninja: error: unknown target`, which is how `gruntz link --anything`
    (`--help` included) used to die on a pre-r3 toolchain.
    """
    out: set[str] = set()
    try:
        text = (REPO / graph.NINJA).read_text(encoding="utf-8")
    except OSError:
        return out
    for line in text.replace("$\n", " ").splitlines():
        if line.startswith("build "):
            out.update(line[len("build "):].split(":", 1)[0].split())
    return out


def link_main(argv: list[str] | None = None) -> int:
    """Build the opt-in candidate image + .map (`ninja candidate`).

    Bare `gruntz link` goes through the graph, so the objects it links are the
    ones the current sources produce. Any gruntz.graph.link option (--order,
    --flat, --no-incremental, ...) switches to a direct link of whatever
    is in build/objdiff/base, since those are experiments on a fixed object set.
    `--help` is answered by that parser without building anything.
    """
    argv = list(sys.argv[1:] if argv is None else argv)
    from gruntz.graph.link import main as link_direct
    if any(a in ("-h", "--help") for a in argv):
        sys.argv = ["gruntz link", *argv]
        return link_direct()
    configure_if_needed()
    if not argv:
        return ninja(["candidate"])
    targets = ["base"]
    explicit_res = any(a == "--res" or a.startswith("--res=") for a in argv)
    if graph.RESOURCE_RES in manifest_targets():
        targets.append(graph.RESOURCE_RES)
        if not explicit_res:
            argv = ["--res", graph.RESOURCE_RES, *argv]
    elif not explicit_res:
        print(f"[link] this manifest has no {graph.RESOURCE_RES} edge (the "
              "pinned toolchain shipped no rc.exe at configure time), so the "
              "direct link gets NO .rsrc: the .map is still exact, the image "
              "has no dialogs. Re-pin an r3+ toolchain and `gruntz configure`.",
              file=sys.stderr)
    rc = ninja(targets)
    if rc:
        return rc
    sys.argv = ["gruntz link", *argv]
    return link_direct()


# --------------------------------------------------------------------------- #
# gruntz match
# --------------------------------------------------------------------------- #
def _pct(measures: dict, key: str = "fuzzy_match_percent") -> float:
    return float(measures.get(key) or 0.0)


def print_changed(report: dict, units: list[str], *, functions: bool = True,
                  limit: int = 60) -> None:
    """The compare summary restricted to `units`, plus the overall line."""
    by_name = {u["name"]: u for u in report.get("units", [])}
    print(f"\n{'unit':<32} {'fuzzy%':>8} {'fns':>6} {'matched':>8} {'code':>9}")
    print("-" * 68)
    for name in sorted(units, key=lambda n: (_pct(by_name.get(n, {}).get(
            "measures", {})), n)):
        u = by_name.get(name)
        if u is None:
            print(f"{name:<32} {'(not in the report - no pairing)':>35}")
            continue
        m = u["measures"]
        print(f"{name:<32} {percent(_pct(m)):>8} {m.get('total_functions', 0):>6} "
              f"{m.get('matched_functions', 0):>8} {m.get('total_code', 0):>9}")
    if functions:
        rows = [(n, fn) for n in units for fn in by_name.get(n, {}).get("functions", [])
                if _pct(fn) < 100.0]
        if rows:
            print(f"\n--- functions below 100% in the {len(units)} changed unit(s) "
                  f"({len(rows)}) ---")
            print(f"{'unit':<28} {'symbol':<58} {'fuzzy%':>8}")
            for name, fn in sorted(rows, key=lambda r: _pct(r[1]))[:limit]:
                print(f"{name:<28} {fn.get('name', ''):<58} {percent(_pct(fn)):>8}")
            if len(rows) > limit:
                print(f"... and {len(rows) - limit} more")
    m = report.get("measures", {})
    print("-" * 68)
    print(f"overall fuzzy {percent(_pct(m), 5)}%  "
          f"functions {m.get('matched_functions', 0)}/{m.get('total_functions', 0)} "
          f"({percent(_pct(m, 'matched_functions_percent'))}%)  "
          f"code {m.get('matched_code', 0)}/{m.get('total_code', 0)} "
          f"({percent(_pct(m, 'matched_code_percent'))}%)  "
          f"units {m.get('total_units', 0)}")


def resolve_units(specs: list[str]) -> list[str]:
    """Unit stems from stems, source paths or base names (`fader`,
    `src/FaderMgr/Fader.cpp`, `Fader`); gruntz.manifest.find_unit."""
    from argparse import ArgumentTypeError

    from gruntz.manifest import unit_name
    try:
        return list(dict.fromkeys(unit_name(spec) for spec in specs))
    except ArgumentTypeError as error:
        raise SystemExit(f"gruntz: {error}") from None


def previous_report() -> "match_report.Previous":
    """The scores of the last build, read before this run replaces them."""
    from gruntz.graph import match_report
    return match_report.Previous.load(REPO / graph.REPORT_JSON, REPO / graph.BINDINGS)


def match_units(units: list[str], *, jobs: int | None, verbose: bool,
                every: bool = False, record: bool = False) -> int:
    """The fast loop: compile, label, delink, and compare only `units`.

    Every other unit keeps its last-built objects, claims, and scores, even
    when an edited header would change them; `gruntz build` refreshes them.
    No gates. `every` lists the exact functions too; `record` is
    `print_unit_functions`'s.
    """
    import time

    from gruntz.compare import normalize, project
    from gruntz.delink import run as delink
    from gruntz.manifest import units as manifest_units
    from gruntz.model import resolve, serialize
    from gruntz.tool import ToolError, objdiff
    from gruntz.verify import scores

    started = time.monotonic()
    report_path = REPO / graph.REPORT_JSON
    previous = previous_report()

    targets = [f"{graph.BASE_DIR}/{u}.obj" for u in units]
    targets += [f"{graph.CLAIMS_DIR}/{u}.tsv" for u in units]
    rc = ninja(targets, jobs=jobs, verbose=verbose,
               extra=() if verbose else ("--quiet",))
    if rc:
        return rc

    model = resolve()
    serialize(model)
    target_dir = REPO / graph.TARGET_DIR
    missing = [u for u in units if not (target_dir / f"{u}.c.obj").exists()]
    # asked of the last delink that finished, not of whether the labels changed
    # in this run: an earlier run may have changed them and failed
    relabelled = not delink.up_to_date(units)
    if relabelled or missing:
        from contextlib import redirect_stderr, redirect_stdout
        from io import StringIO
        out, err = (sys.stdout, sys.stderr) if verbose else (StringIO(), StringIO())
        try:
            with redirect_stdout(out), redirect_stderr(err):
                delink.run(model, target_dir=target_dir)
        except (ToolError, OSError) as error:
            print(f"[match] DELINK FAILED, no score is new: {error}", file=sys.stderr)
            return 1
        project.project(manifest_units(), target_dir, REPO / graph.COMPARE_DIR)
    normalize.normalize(REPO / graph.BASE_DIR, target_dir,
                        REPO / graph.COMPARE_DIR, units, quiet=not verbose)
    objdiff.report(REPO / graph.COMPARE_DIR, report_path)

    after = scores.functions(scores.load(report_path))
    print_unit_functions(units, after, previous, every=every, record=record)
    print_unit_gates(units)
    print(f"\n[match] {', '.join(units)} in {time.monotonic() - started:.1f}s"
          + (" (labels or constants changed: delinked)" if relabelled else ""))
    return 0


#: A bare `gruntz match` over more changed units than this counts the functions
#: below 100 instead of listing them.
LISTED_UNITS = 8


def print_unit_functions(units: list[str], after: dict, previous, *,
                         every: bool = False, record: bool = False) -> None:
    """Each unit's report (gruntz.graph.match_report). Writes no tracked file
    unless `record` is given, which files the resets in RECOVERY_TODO."""
    from contextlib import redirect_stdout
    from io import StringIO

    from gruntz import names_in_front
    from gruntz.graph import match_report
    from gruntz.verify import baseline
    from gruntz.verify.classify import scored_rvas
    from gruntz.verify.fingerprints import fingerprinter, regenerate
    told = names_in_front.lines(units, after)
    with redirect_stdout(StringIO()):
        regenerate()
    fp, _cpp_of, _stale = fingerprinter()
    bank, rvas = baseline.load(), scored_rvas(after)
    resets = []
    from gruntz.walls import wholediff
    for unit in units:
        rows = match_report.functions(unit, after, previous, bank, rvas, fp)
        table = len(units) <= LISTED_UNITS
        print()
        print("\n".join(match_report.unit_lines(
            unit, rows, told=told.get(unit, []), every=every, table=table,
            apart=wholediff.beside_the_score(unit, match_report.below(
                {f.name: f.now for f in rows})) if table else {})))
        resets += [(f.rva, unit, f.name, f.best, f.now) for f in rows if f.kind == "reset"]
    if resets and record:
        record_resets(resets)
        print(f"\n[match] {len(resets)} reset(s) recorded in "
              f"{RECOVERY_TODO.relative_to(REPO)}")
    elif resets:
        print(f"\n[match] {len(resets)} reset(s); `--record` adds them to "
              f"{RECOVERY_TODO.relative_to(REPO)}")


def print_unit_gates(units: list[str]) -> None:
    """What the per-file gates of the fast tier say about the units' own files.
    Never fails a run: the gates are for a merge."""
    from gruntz.verify import unit_gates
    print()
    for unit in units if len(units) <= LISTED_UNITS else ():
        found = unit_gates.lines(unit)
        print("\n".join([f"{unit}: {found[0].strip()}", *found[1:]]) if found else "",
              end="\n" if found else "")


def built_from_the_tree(unit: str) -> bool:
    """Whether the unit's object is that of the source as it stands. The
    manifest is brought up to date first: a dry run stops at a stale one."""
    def asked(*argv: str) -> str:
        return subprocess.run(["ninja", "-f", graph.NINJA, *argv], cwd=REPO,
                              capture_output=True, text=True).stdout
    asked(graph.NINJA)
    return "no work to do" in asked("-n", f"{graph.BASE_DIR}/{unit}.obj")


def try_sources(units: list[str], trials: list, *, every: bool) -> int:
    """`gruntz match UNIT --try FILE`: score trials of the units beside the
    tree's last scores. Writes nothing outside build/try. A trial that does
    not compile leaves the others standing and makes the exit 1."""
    import time

    from gruntz.graph import match_report, trial
    from gruntz.verify import baseline, scores
    from gruntz.verify.classify import scored_rvas
    from gruntz.walls import wholediff

    def use(made):
        scored = trial.score(made)
        return scored, wholediff.beside_the_score(made.unit, {
            name: scored.get(name, 0.0) for name in wanted | match_report.below(scored).keys()},
            made.pair), made.relabelled()

    started = time.monotonic()
    if trial.missing(trials, "match"):
        return 2
    if not (REPO / graph.REPORT_JSON).is_file():
        print(f"[match] nothing to compare with yet: run `gruntz match {units[0]}` once",
              file=sys.stderr)
        return 2
    held = scores.functions(scores.load(REPO / graph.REPORT_JSON))
    bank, rvas, failed = baseline.load(), scored_rvas(()), 0
    for unit in units:
        tree = {name: pct for (owner, name), pct in held.items() if owner == unit}
        wanted = match_report.below(tree).keys()
        found, wrong = trial.each(unit, trials, "match", use)
        failed += wrong
        if not found:
            continue
        heads = [f"try{number}" if len(trials) > 1 else "try" for number, *_rest in found]
        apart = {head: said for head, (_n, _given, (_s, said, _l)) in zip(heads, found)}
        # the tree's own beside every one a trial has
        apart["tree"] = wholediff.beside_the_score(unit, {
            name: tree.get(name, 0.0) for name in set().union(wanted, *apart.values())})
        print("\n".join(match_report.trial_lines(
            unit, [(head, given, scored) for head, (_n, given, (scored, _c, _l))
                   in zip(heads, found)], tree, bank, rvas, every=every, apart=apart,
            notes={head: lines for head, (_n, _given, (_s, _c, lines)) in zip(heads, found)})))
        if not built_from_the_tree(unit):
            print(f"[match] the tree column is the last build's; {unit} or a header of "
                  f"it has been edited since (`gruntz match {unit}` refreshes it)")
    print(f"[match] tried {len(trials)} trial(s) of {', '.join(units)} in "
          f"{time.monotonic() - started:.1f}s"
          + (f", {failed} without a score" if failed else "")
          + "; the tree and its scores are untouched")
    return 1 if failed else 0


#: Functions whose MAX an edit lowered while their CUR held: a later
#: fuzzy syntactic recovery pass looks for a spelling that regains the peak.
RECOVERY_TODO = REPO / "docs/todos/syntactic-recovery.tsv"


def record_resets(resets: list) -> None:
    """Add or update one row per reset function, keeping the highest lost MAX."""
    header = "rva\tunit\tfunction\tlost_max\tcur\n"
    rows: dict[tuple[str, str], list[str]] = {}
    if RECOVERY_TODO.exists():
        for line in RECOVERY_TODO.read_text().splitlines()[1:]:
            cols = line.split("\t")
            if len(cols) == 5:
                rows[(cols[1], cols[2])] = cols
    for addr, unit, name, lost_max, pct in resets:
        old = rows.get((unit, name))
        peak = max(lost_max, float(old[3])) if old else lost_max
        rows[(unit, name)] = ["" if addr is None else f"0x{addr:06x}", unit,
                              name, f"{peak:.4f}", f"{pct:.4f}"]
    text = header + "".join("\t".join(r) + "\n" for r in sorted(
        rows.values(), key=lambda r: (r[1], r[2])))
    if not RECOVERY_TODO.exists() or RECOVERY_TODO.read_text() != text:
        RECOVERY_TODO.parent.mkdir(parents=True, exist_ok=True)
        RECOVERY_TODO.write_text(text)


def match_main(argv: list[str] | None = None) -> int:
    """Fast loop for named units; with none, build everything and summarise
    the units whose objects changed."""
    import argparse
    ap = argparse.ArgumentParser(prog="gruntz match", description=match_main.__doc__)
    ap.add_argument("units", nargs="*",
                    help="unit stems, source paths or base names: compile, delink and "
                         "compare only these")
    ap.add_argument("-j", "--jobs", type=int)
    ap.add_argument("-v", "--verbose", action="store_true")
    ap.add_argument("--reference", type=Path,
                    help="an earlier report.json to diff per-function scores against")
    ap.add_argument("--all", action="store_true",
                    help="summarise every unit below 100%%, not only the changed ones")
    ap.add_argument("--no-functions", dest="functions", action="store_false",
                    help="unit rows only")
    ap.add_argument("--scores", action="store_true",
                    help="list every function of the unit(s), not only those "
                         "below 100")
    ap.add_argument("--record", action="store_true",
                    help="write the `reset` functions into "
                         "docs/todos/syntactic-recovery.tsv (before a commit; "
                         "without it a run writes no tracked file)")
    from gruntz.graph import trial
    from gruntz.manifest import unit_names
    trial.option(ap, "score a trial against retail beside the tree's scores")
    ap.add_argument("--units", dest="more", metavar="A[,B]", type=unit_names,
                    action="extend", default=[],
                    help="more units, for a header that several include")
    ap.add_argument("-k", "--keep-going", action="store_true",
                    help="build every edge that can still build, then summarise "
                         "anyway. The exit code still reports the failure and "
                         "the summary is flagged as possibly stale - use it "
                         "when one broken edge would otherwise hide 310 units")
    a = trial.parse(ap, argv)

    configure_if_needed()
    units = list(dict.fromkeys([*resolve_units(a.units), *a.more]))
    if a.tries:
        if not units:
            ap.error("--try and --count want the unit")
        if len(units) > 1 and any(one.source for one in a.tries):
            ap.error("FILE is another source of ONE unit; write src/...=FILE, or name "
                     "one unit")
        return try_sources(units, a.tries, every=a.scores)
    if units:
        return match_units(units, jobs=a.jobs, verbose=a.verbose, every=a.scores,
                           record=a.record)

    from gruntz.verify import scores
    before, previous = object_census(), previous_report()
    rc = ninja(["compare"], jobs=a.jobs, verbose=a.verbose,
               keep_going=a.keep_going)
    if rc and not a.keep_going:
        return rc
    after = object_census()
    changed = changed_units(before, after)

    from gruntz.compare.run import print_reference_diff, print_summary
    from gruntz.tool import objdiff
    report_path = REPO / graph.REPORT_JSON
    if not report_path.exists():
        print(f"[match] no report at {graph.REPORT_JSON} - the build produced "
              "none", file=sys.stderr)
        return 1
    report = objdiff.load(report_path)

    if rc:
        print(f"\n[match] BUILD FAILED (ninja rc={rc}) - the summary below is "
              "whatever the last complete report says and may be STALE",
              file=sys.stderr)
    print(f"\n[match] {len(changed)} unit object(s) changed"
          + (f": {', '.join(changed[:12])}" + (" ..." if len(changed) > 12 else "")
             if changed else " (nothing rebuilt)"))
    if a.all or not changed:
        print_summary(report, all_units=False)
    elif a.functions:
        print_unit_functions(changed, scores.functions(scores.load(report_path)),
                             previous, every=a.scores, record=a.record)
    else:
        print_changed(report, changed, functions=False)
    print_told_summary()
    if a.reference is not None:
        try:
            reference = objdiff.load(a.reference)
        except (OSError, ValueError) as e:
            print(f"[match] --reference {a.reference} is not a readable "
                  f"objdiff report: {e}", file=sys.stderr)
            return rc or 2
        print_reference_diff(reference, report)
    return rc


# --------------------------------------------------------------------------- #
# gruntz play
# --------------------------------------------------------------------------- #
GAME_ENV = "build/game-wine"


def play_main(argv: list[str] | None = None) -> int:
    """Build + link, install the candidate into the game env, run it scaled.

    The whole test loop in one verb: compile (`gruntz build`), link the
    candidate (`ninja candidate`), make sure <env>/game/GRUNTZ.EXE is the
    image just linked, then launch through <env>/play.sh - the generated
    gamescope runner (integer-scaled 640x480, pixel-perfect; see
    gruntz.graph.play). play.sh stamps the md5 so the log proves which
    binary ran. `--retail` skips the build and runs the retail control
    instead - the first move when triaging a black screen.
    """
    import argparse
    import shutil
    ap = argparse.ArgumentParser(prog="gruntz play", description=play_main.__doc__)
    ap.add_argument("--retail", action="store_true",
                    help="run GRUNTZ.retail.EXE (no build/link) - the env control")
    a = ap.parse_args(argv)

    env = REPO / GAME_ENV
    game = env / "game"
    if not (env / "prefix3" / "drive_c").is_dir() or not game.is_dir():
        print(f"[play] no game env at {GAME_ENV} - provision it once:\n"
              "[play]   python3 scripts/create-wine-prefix.py <resources-dir>",
              file=sys.stderr)
        return 1

    if not a.retail:
        rc = build_main([])
        if rc:
            return rc
        rc = ninja(["candidate"])
        if rc:
            return rc
        cand = REPO / graph.CANDIDATE_EXE
        exe = game / "GRUNTZ.EXE"
        if exe.exists() and exe.samefile(cand):
            pass  # the env symlinks the candidate; the link already installed it
        else:
            exe.unlink(missing_ok=True)
            shutil.copy2(cand, exe)
            print(f"[play] installed {graph.CANDIDATE_EXE} -> "
                  f"{GAME_ENV}/game/GRUNTZ.EXE")

    from gruntz.graph.play import write_play_sh
    play_sh = write_play_sh(env, REPO)
    run = [str(play_sh)] + (["GRUNTZ.retail.EXE"] if a.retail else [])
    return subprocess.run(run, cwd=REPO).returncode


VERBS = {"build": build_main, "link": link_main, "match": match_main,
         "play": play_main}


def main() -> int:
    argv = sys.argv[1:]
    if not argv or argv[0] not in VERBS:
        print(f"usage: python3 -m gruntz.graph.verbs {{{'|'.join(VERBS)}}} [args]",
              file=sys.stderr)
        return 2
    verb, rest = argv[0], argv[1:]
    if verb == "link":
        return link_main(rest)
    return VERBS[verb](rest)


if __name__ == "__main__":
    raise SystemExit(main())
