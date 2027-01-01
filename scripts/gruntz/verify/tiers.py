"""gruntz.verify.tiers - the tier registry `gruntz verify check --tier` runs.

  fast    text/ledger checks (board, bans, casts, enum domains, label style,
          include order) - seconds, no build artifacts.
  normal  model/layout joins (unique names, library overlap, tu order, data
          tu order, undefined closure, the wall-review count certifications) -
          needs bindings + base/target objs.
  full    binary-evidence audits (vtable tier, alloc size, assert relocs,
          data relocs, caller-callee, the retail data-access map + the
          claim-side coverage census) - compiles nothing but reads many
          objs / the retail image / clang IR + libclang record layouts.
  link    candidate-EXE audits (sections, image diff, link defects) - needs
          `gruntz link`'s candidate image.

Default = fast+normal (what the graph's check edge runs); full/link opt in.
Every gate returns FINDINGS (a list of strings); a non-empty list fails the
gate, and the runner never writes anything - blessing a baseline is each
module's own manual verb.
"""

from __future__ import annotations

import time


def _board():
    from gruntz.verify import board
    return board.gate()


def _bans():
    from gruntz.verify import bans
    return [f"[{label}] {p}:{ln}: {tok}"
            for label, p, ln, tok in bans.scan()]


def _casts():
    from gruntz.verify import casts
    return casts.gate_findings()


def _compiler_artifacts():
    from gruntz.verify import compiler_artifacts
    return compiler_artifacts.gate_findings()


def _enum_domains():
    from gruntz.verify import enum_domains
    fatal, _warn, _decl = enum_domains.audit()
    return fatal


def _label_style():
    from gruntz.verify import label_style
    return label_style.violations()


def _include_order():
    from gruntz.verify import include_order
    dupes, preludes, unordered, _manual, _changed = include_order.audit()
    out = []
    for rel, d in sorted(dupes.items()):
        out.append(f"duplicate include(s) in {rel}: {', '.join(d)}")
    for rel, w in sorted(preludes.items()):
        out.append(f"header missing prelude {rel}: {', '.join(w)}")
    for rel in unordered:
        out.append(f"include block out of canonical order: {rel}")
    for edge in include_order.layering_violations():
        out.append(f"library header includes a consumer: {edge}")
    return out


def _unique_names():
    from gruntz.verify import stale_names, unique_names
    bad, _n = unique_names.findings()
    return bad + stale_names.findings()


def _library_overlap():
    from gruntz.verify import library_overlap
    bad, _n = library_overlap.findings()
    return bad


def _library_labels():
    from gruntz.verify import library_labels
    return library_labels.gate_findings()


def _tu_order():
    from gruntz.verify import tu_order
    findings, _summary = tu_order.gate_findings()
    return findings


def _data_tu_order():
    from gruntz.verify import data_tu_order
    return data_tu_order.gate_findings()


def _undefined_closure():
    from gruntz.verify import undefined_closure
    return undefined_closure.gate_findings()


def _dead_code():
    from gruntz.verify import dead_code
    return dead_code.gate_findings()


def _review_claims():
    from gruntz.walls import recheck
    return recheck.gate_findings()


def _vtables():
    from gruntz.verify import vtables
    return vtables.gate_findings()


def _alloc_size():
    from gruntz.verify import alloc_size
    return alloc_size.gate_findings()


def _assert_relocs():
    from gruntz.verify import assert_relocs
    return assert_relocs.gate_findings()


def _data_relocs():
    from gruntz.verify import data_relocs
    return data_relocs.gate_findings()


def _caller_callee():
    from gruntz.verify import caller_callee
    return caller_callee.gate_findings()


def _data_access():
    from gruntz.verify import data_access
    return data_access.gate_findings()


def _data_coverage():
    from gruntz.verify import data_coverage
    return data_coverage.gate_findings()


def _eh_data():
    from gruntz.verify import eh_data
    return eh_data.gate_findings()


def _link_tier():
    from gruntz.verify import link_tier
    return link_tier.gate_findings()


TIERS: dict[str, list[tuple[str, object]]] = {
    "fast": [
        ("board", _board),
        ("vtable-bans", _bans),
        ("casts", _casts),
        ("compiler-artifacts", _compiler_artifacts),
        ("enum-domains", _enum_domains),
        ("label-style", _label_style),
        ("include-order", _include_order),
    ],
    "normal": [
        ("unique-names", _unique_names),
        ("library-overlap", _library_overlap),
        ("library-labels", _library_labels),
        ("tu-order", _tu_order),
        ("data-tu-order", _data_tu_order),
        ("dead-code", _dead_code),
        ("undefined-closure", _undefined_closure),
        ("review-claims", _review_claims),
        # The data-VALUE gates run by default: a wrong datum leaves the code
        # byte-identical, so nothing else on the default path can see it.
        # ~10s total; the slow full-tier gates stay opt-in.
        ("data-relocs", _data_relocs),
        ("data-access", _data_access),
        ("data-coverage", _data_coverage),
        # Exception tables are data that no score covers, either.
        ("eh-data", _eh_data),
    ],
    "full": [
        ("vtables", _vtables),
        ("alloc-size", _alloc_size),
        ("assert-relocs", _assert_relocs),
        ("caller-callee", _caller_callee),
    ],
    "link": [
        ("link-tier", _link_tier),
    ],
}

DEFAULT = ("fast", "normal")


def parse_tiers(spec: str | None):
    if not spec:
        return list(DEFAULT)
    if spec == "none":
        return []
    names = [t.strip() for t in spec.split(",") if t.strip()]
    for t in names:
        if t not in TIERS:
            raise SystemExit(f"unknown tier {t!r} (pick from "
                             f"{', '.join(TIERS)}, or 'none')")
    return names


def _rerun_command(name: str) -> str:
    """`gruntz verify <gate>` - the spelling that actually reaches the module.

    Never derive it from the tier label: the `vtable-bans` row runs
    gruntz.verify.BANS, so `python3 -m gruntz.verify.vtable_bans` (the old
    mechanical name.replace) names a module that does not exist.
    """
    from gruntz.verify import _ALIASES, _GATES
    verb = _ALIASES.get(name, name)
    if verb in _GATES:
        return f"gruntz verify {verb}"
    for gate, module in _GATES.items():
        if module.rsplit(".", 1)[-1] == verb.replace("-", "_"):
            return f"gruntz verify {gate}"
    return f"gruntz verify check --tier {name}"


#: Gates that read one analysis: the first one pays for it and the others
#: find it in the process, so they run one after the other in one worker.
TOGETHER = (("data-access", "data-coverage"),)
#: How many gates `gruntz verify check` and a landing ask at once.
JOBS = 6


def _ask(name: str, fn) -> tuple[list[str], float]:
    """One gate's findings and its seconds. Whatever goes wrong in a gate is
    a finding of that gate."""
    t0 = time.monotonic()
    try:
        findings = fn()
    # SystemExit is a BaseException: a gate that reports a missing
    # input by raising it (`no report.json - run gruntz compare`)
    # would otherwise abort the whole tier run, and every gate after
    # it would be silently skipped with no verdict at all.
    except SystemExit as exc:  # noqa: BLE001
        findings = [f"gate could not run: {exc} "
                    f"(re-run `{_rerun_command(name)}`)"]
    except Exception as exc:  # noqa: BLE001 - a broken gate is a failure
        findings = [f"gate crashed: {type(exc).__name__}: {exc} - a "
                    f"broken gate is a FAILURE, never a pass; re-run "
                    f"`{_rerun_command(name)}` for the traceback. A "
                    f"message naming a build/gen artifact means the "
                    f"tree is mid-build or that file is truncated: "
                    f"rebuild with `gruntz build`."]
    return [str(finding) for finding in findings], time.monotonic() - t0


def _ask_group(names: tuple[tuple[str, str], ...]) -> list:
    return [_ask(name, dict(TIERS[tier])[name]) for tier, name in names]


def _groups(rows: list[tuple[str, str]]) -> list[tuple[tuple[str, str], ...]]:
    """The gates to ask, each with the ones it has to run beside."""
    out, taken = [], set()
    for tier, name in rows:
        if (tier, name) in taken:
            continue
        partners = next((g for g in TOGETHER if name in g), (name,))
        group = tuple(row for row in rows if row[1] in partners)
        taken.update(group)
        out.append(group)
    return out


def verdicts(rows: list[tuple[str, str]], jobs: int = 1) -> dict:
    """{(tier, gate): (findings, seconds)}.

    The gates only read, so with `jobs` they run beside each other, each in a fork of this
    process: what the caller has loaded already (the Model, the report) is
    there without being read again. A worker that dies is a failure of every
    gate that had not answered.
    """
    groups = _groups(rows)
    if jobs < 2 or len(groups) < 2:
        return {row: answer for group in groups
                for row, answer in zip(group, _ask_group(group))}
    from concurrent.futures import ProcessPoolExecutor
    from concurrent.futures.process import BrokenProcessPool
    from multiprocessing import get_context
    out = {}
    with ProcessPoolExecutor(min(jobs, len(groups)),
                             mp_context=get_context("fork")) as pool:
        asked = [(group, pool.submit(_ask_group, group)) for group in groups]
        for group, future in asked:
            try:
                answers = future.result()
            except BrokenProcessPool as exc:
                answers = [([f"gate crashed: its process died ({exc}); re-run "
                             f"`{_rerun_command(name)}`"], 0.0) for _t, name in group]
            out.update(zip(group, answers))
    return out


def run(tier_names, *, max_findings: int = 12, jobs: int = 1) -> int:
    """Run every gate in the named tiers; print a verdict per gate, in the
    tiers' order. Returns the number of FAILING gates."""
    failed = 0
    rows = [(tier, name) for tier in tier_names
            for name, fn in TIERS[tier] if fn is not None]
    answers = verdicts(rows, jobs)
    for tier in tier_names:
        for name, fn in TIERS[tier]:
            if fn is None:
                print(f"[verify {tier}] {name}: DEFERRED (not ported - an "
                      f"honestly absent gate, never a fake green; see "
                      f"docs/gruntz-old-triage.md)")
                continue
            findings, dt = answers[tier, name]
            if findings:
                failed += 1
                print(f"[verify {tier}] {name}: FAIL "
                      f"({len(findings)} finding(s), {dt:.1f}s)")
                for f in findings[:max_findings]:
                    print(f"    {f.splitlines()[0][:200]}")
                if len(findings) > max_findings:
                    print(f"    ... {len(findings) - max_findings} more "
                          f"({_rerun_command(name)})")
            else:
                print(f"[verify {tier}] {name}: OK ({dt:.1f}s)")
    return failed
