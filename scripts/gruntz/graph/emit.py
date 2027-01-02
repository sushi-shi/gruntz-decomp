"""gruntz.graph.emit - configure: config/units.toml -> build/build.ninja.

    python3 -m gruntz.graph            # (re)write build/build.ninja
    ninja -f build/build.ninja         # run the loop, from the repo root

The rules, in the order the loop runs them. Everything through `verify_fp`
is the DEFAULT target; `verify_check` runs only for the `verify` target
(merge preparation); `rc`/`link` are phase 2, opt-in:

    configure   the generator edge - re-emits this manifest when the unit
                census, the emitter, or ANY file the include scan read changes
    cl          source -> build/objdiff/base/<unit>.obj   (gruntz.graph.cc)
    compdb      units.toml -> build/clangd/compile_commands.json - the clang-cl
                flags extraction and the LSP consumers ride (gruntz.graph.compdb)
    labels      source + headers + base obj -> build/gen/claims/<unit>.tsv
    model       claims x censuses/providers -> build/gen/bindings.tsv
    delink      bindings -> build/objdiff/target-new/<unit>.c.obj
    normalize   base + target objs -> the comparison copies
    project     the delinked directory -> compare-new/objdiff.json
    report      comparison copies + pairing -> compare-new/report.json
    verify_fp   sources x bindings -> the per-function fingerprint cache
    verify_check the MAX gate + the fast+normal tiers -> a stamp; FATAL;
                opt-in (`gruntz build verify`)
    rc / link   PHASE 2, opt-in (`ninja candidate`): base objs + .res ->
                the candidate image + .map for the link-order study

Two edges declare a STAMP rather than their real outputs, because neither set
can be enumerated at configure time: `delink` writes one object per unit that
has a claim (a unit with none writes nothing, so declaring every unit would
leave ninja re-running the whole delink on every build), and `normalize`
writes a variable pair of copies per unit. Both drivers are keyed on content
upstream, so the stamp only moves when something real did.

Restat is on `cl`, `compdb`, `labels`, `model` and `project` - the producers
that write if-changed. That is the whole incrementality story: a pure code
edit re-runs configure (every source is in the include scan's own dep set) +
cl + labels, stops at an unchanged claim fragment, and reaches the report
without re-delinking; a label edit carries on through model, delink and the
pairing. Labels declare the same per-TU header closure as `cl`: extraction
reads inline `RVA` annotations from headers even when MSVC emits no changed
bytes, so the object edge's `restat` cannot be allowed to hide a renamed claim.

`verify_fp` also carries restat, but MEASURED its producer rewrites the cache
unconditionally (identical bytes, fresh mtime), so the restat is inert there
and `verify_check` re-runs after any source edit.

The era toolchain ($MSVC_DIR/$DXSDK_DIR) and the vostok-delinker binary are
environment rather than files under the repo, so they are declared INDIRECTLY:
`toolchain_id()` renders all three into build/gen/toolchain.id (write-if-changed),
and the cl, compdb and delink edges list that file. A re-pin therefore
invalidates exactly the edges it should. This is not cosmetic - before it, a
toolchain swap recompiled only the units that happened to be dirty and left the
rest built by the previous cl, which for a byte-matching project is the worst
possible failure, and a delinker swap gave `ninja: no work to do`.
"""

from __future__ import annotations

import os
import shlex
import sys
from pathlib import Path

from gruntz import graph
from gruntz.core.paths import REPO
from gruntz.graph import ninja_syntax, pch
from gruntz.graph.scan import Scanner
from gruntz.names_in_front import TABLE_REL as NAMES_IN_FRONT
from gruntz.names_in_front import table as names_in_front_table

SCRIPTS = "scripts/gruntz"
MANIFEST = "config/units.toml"
RETAIL_EXE = "build/exe/GRUNTZ.EXE"
COMPDB = "build/clangd/compile_commands.json"
RELOC_REFERENTS = "config/retail/reloc_referents.tsv"
DATA_MANIFEST = "build/gen/delink_data_manifest.tsv"
#: What the delink takes from the base objects (gruntz.delink.shapes).
BASE_SHAPES = "build/gen/base_shapes.tsv"

#: The census + provider tables gruntz.model joins the claims against. Named
#: rather than globbed: reloc_referents.tsv is a DELINKER input and belongs on
#: that edge, and a new table should be a deliberate edit here.
MODEL_TABLES = [
    "config/retail/functions.tsv", "config/retail/data.tsv",
    "config/retail/link_order.tsv", "config/retail/link_bands.tsv",
    "config/retail/functions_static_libs.tsv", "config/retail/functions_zlib.tsv",
    "config/retail/data_zlib.tsv", "config/retail/data_vtables.tsv",
    "config/retail/data_static_libs.tsv", "config/retail/data_compgen.tsv",
]


def _mods(*rel: str) -> list[str]:
    """Repo-relative module paths under scripts/gruntz that exist."""
    out = []
    for r in rel:
        p = f"{SCRIPTS}/{r}"
        if r.endswith("/"):
            out += sorted(str(q.relative_to(REPO))
                          for q in (REPO / p).glob("*.py")) if (REPO / p).is_dir() else []
        elif (REPO / p).exists():
            out.append(p)
    return out


#: Per-edge module deps. Hand-listed rather than "every .py under scripts/":
#: the labels edge is 311 clang passes, and making it depend on the whole
#: toolchain would re-run all of them whenever an unrelated module is touched.
TOOL_MODS = _mods("tool/__init__.py", "tool/wine.py", "core/paths.py")
#: What digests a compile's inputs. A change there changes every digest, so
#: the outputs have to be signed again (from the store, when it has them).
DIGEST_MODS = _mods("graph/inputs.py", "graph/scan.py")
CL_MODS = _mods("graph/cc.py", "tool/cl.py") + DIGEST_MODS + TOOL_MODS
#: What a unit with a row in the names-in-front table is compiled by, beyond
#: CL_MODS: the module that makes the told copy of the back end.
TOLD_MODS = _mods("names_in_front/compiler.py")
#: What a unit that starts from a precompiled header is compiled by.
PCH_MODS = _mods("graph/pch.py")
COMPDB_MODS = _mods("graph/compdb.py", "tool/clang.py", "manifest.py",
                    "core/paths.py")
LABELS_MODS = _mods("retail_labels/", "tool/clang.py", "core/coff.py",
                    "core/pe.py", "core/tsv.py", "manifest.py", "core/paths.py",
                    "core/msvc_names.py") + DIGEST_MODS
MODEL_MODS = _mods("model.py", "retail_labels/", "core/tsv.py", "core/paths.py",
                   "core/msvc_names.py")
DELINK_MODS = _mods("delink/", "tool/delinker.py", "core/pe.py",
                    "core/coff.py", "core/msvc_names.py", "model.py") + TOOL_MODS
SHAPES_MODS = _mods("delink/shapes.py", "exact/copy.py", "names_in_front/objects.py")
NORMALIZE_MODS = _mods("compare/normalize.py", "compare/canonicalize.py",
                       "compare/data_boundaries.py", "compare/function_sizes.py",
                       "delink/eh_band.py", "core/coff.py", "core/msvc_names.py",
                       "core/tsv.py")
PROJECT_MODS = _mods("compare/project.py", "compare/normalize.py", "manifest.py")
REPORT_MODS = _mods("tool/objdiff.py")
LINK_MODS = _mods("graph/link.py", "graph/archives.py", "graph/implib.py",
                  "tool/link.py", "tool/import_library.py", "core/pe.py") + TOOL_MODS
#: The link line: retail's arrival order and the libraries it was pulled from.
LINK_TABLES = ["config/retail/link_order.tsv", "config/link_archives.tsv"]
VERIFY_MODS = _mods("verify/", "model.py", "core/tsv.py", "core/paths.py",
                    "core/msvc_names.py", "core/cxx.py", "walls/pairscan.py")
#: committed inputs of the default-tier verify gates (fast+normal): the MAX
#: ledger and every gate's own baseline/allowlist. Named so a bless re-runs
#: the check edge.
VERIFY_BASELINES = [
    "config/match_baseline.tsv",
    "config/cleanliness/cleanliness-text-baseline.tsv",
    "config/cleanliness/cleanliness-semantic-baseline.tsv",
    "config/cleanliness/tu-order-baseline.tsv",
    "config/cleanliness/data-tu-order-baseline.tsv",
    "config/cleanliness/kept-comdat-exiles.tsv",
    "config/cleanliness/include-order-pinned.tsv",
]
FINGERPRINTS = "build/gen/func_fingerprints.tsv"
VERIFY_STAMP = "build/objdiff/.verify.stamp"
CONFIGURE_MODS = _mods("graph/", "manifest.py", "core/paths.py",
                       "names_in_front/__init__.py", "names_in_front/table.py",
                       "names_in_front/compiler.py")


# --------------------------------------------------------------------------- #
# manifest
# --------------------------------------------------------------------------- #
def load_units() -> tuple[dict, list[dict]]:
    """(manifest, units) with each unit's `cflags` resolved from its profile.

    Every [[unit]] names ONE [flags] profile and the profile is the FULL flag
    set - there is no global default to inherit and no per-TU append, so a
    unit's flag choice stays one explicit, greppable name. A stray `extra` key
    is a hard error rather than a silent bolt-on.
    """
    from gruntz.manifest import load
    data = load()
    pch.check(data)
    profiles = data.get("flags", {})
    if not profiles:
        raise SystemExit(f"{MANIFEST}: [flags] must define at least one profile")
    units = data.get("unit", [])
    if not units:
        raise SystemExit(f"{MANIFEST}: no [[unit]] entries")
    seen: set[str] = set()
    for u in units:
        for key in ("unit", "source", "flags"):
            if key not in u:
                raise SystemExit(f"{MANIFEST}: a [[unit]] is missing '{key}'")
        if u["unit"] in seen:
            raise SystemExit(f"{MANIFEST}: duplicate unit '{u['unit']}'")
        seen.add(u["unit"])
        if u["flags"] not in profiles:
            raise SystemExit(f"{MANIFEST}: unit '{u['unit']}' references unknown "
                             f"flags profile '{u['flags']}' "
                             f"(defined: {sorted(profiles)})")
        if "pch" in u and not str(u["source"]).endswith(".cpp"):
            raise SystemExit(f"{MANIFEST}: unit '{u['unit']}' is not C++ and "
                             "cannot use a precompiled header")
        if "extra" in u:
            raise SystemExit(
                f"{MANIFEST}: unit '{u['unit']}' sets 'extra' - per-TU flag "
                "bolt-ons are not supported. Add (or reuse) a [flags] profile "
                "carrying the FULL set instead.")
        u["cflags"] = list(profiles[u["flags"]])
    return data, units


# --------------------------------------------------------------------------- #
# orphan artifacts
# --------------------------------------------------------------------------- #
#: (directory, "<prefix>{}<suffix>") pairs whose stems must be live units.
#: build/objdiff/target-new and build/delink/named are NOT listed: their
#: producers rmtree them, so they cannot hold an orphan.
_ORPHAN_PATTERNS = [
    (graph.BASE_DIR, "{}.obj"),
    (f"{graph.COMPARE_DIR}/base", "{}.obj"),
    (f"{graph.COMPARE_DIR}/base", "{}.symbols.tsv"),
    (f"{graph.COMPARE_DIR}/target", "{}.c.obj"),
    (f"{graph.COMPARE_DIR}/target", "{}.symbols.tsv"),
    (graph.CLAIMS_DIR, "{}.tsv"),
]


def prune_orphan_artifacts(units: list[dict]) -> int:
    """Delete build artifacts of units no longer in config/units.toml.

    Ninja has no concept of an output whose EDGE disappeared, so dropping a
    unit - a source deleted, a TU folded, a branch switched in a shared
    worktree - leaves its object, claim fragment and comparison copies behind,
    and every downstream reader that GLOBS rather than follows the graph keeps
    consuming them. That is not cosmetic: gruntz.delink.pdb_synth and
    gruntz.delink.data_manifest both read `build/objdiff/base/*.obj`, so a
    stale object re-enrols its vtables and RTTI into the data manifest for a
    unit that has no source in the tree, and `gruntz.delink.run` collects a
    target object for every stem in build/gen/claims. Prune at configure time,
    where the live unit set is known.

    The delink stamp goes with them: the manifests are regenerated in-process
    from whatever objects survive, and without dropping the stamp a prune that
    leaves bindings.tsv unchanged would never re-run the delinker.
    """
    live = {u["unit"] for u in units}
    stems: set[str] = set()
    for rel, pat in _ORPHAN_PATTERNS:
        d = REPO / rel
        if not d.is_dir():
            continue
        head, tail = pat.split("{}")
        for p in d.iterdir():
            if p.is_file() and p.name.startswith(head) and p.name.endswith(tail):
                stem = p.name[len(head):len(p.name) - len(tail)]
                if stem and stem not in live:
                    stems.add(stem)
    if not stems:
        return 0
    n = 0
    for rel, pat in _ORPHAN_PATTERNS:
        for stem in stems:
            p = REPO / rel / pat.format(stem)
            if p.exists():
                p.unlink()
                n += 1
    stamp = REPO / graph.DELINK_STAMP
    if stamp.exists():
        stamp.unlink()
        n += 1
    return n


# --------------------------------------------------------------------------- #
# the graph
# --------------------------------------------------------------------------- #
def era_rc_available() -> bool:
    """True when the pinned toolchain ships RC.EXE (release r3+).

    Probed at CONFIGURE time because the answer decides an edge, not a flag:
    without it the candidate links with no `.rsrc` and every MFC dialog - which
    is created from a DIALOG resource - is missing, so the image is a
    link-ORDER artifact only. The `.map` is what phase 2 is for, and it comes
    out either way, so a toolchain without rc.exe must not block it.

    $MSVC_DIR is environment, not a declared input, so this answer is frozen
    into the manifest until the next `gruntz configure`: re-pinning r3 does
    not grow the edge by itself, and `gruntz link` therefore asks the emitted
    manifest whether the `.res` target exists rather than re-probing.
    """
    try:
        from gruntz.core.paths import msvc_dir
        from gruntz.tool.wine import find_ci
        return find_ci(msvc_dir() / "bin", "rc.exe") is not None
    except (RuntimeError, OSError):
        return True     # cannot probe (no dev shell): assume the full toolchain


def toolchain_id() -> str:
    """The pinned toolchain's identity, as the text that goes in TOOLCHAIN_ID.

    Three values, because three different edges depend on them: $MSVC_DIR and
    $DXSDK_DIR decide what `cl` and the compilation database mean, and the
    vostok-delinker binary decides what the target objects are. All three were
    pure environment, so ninja could not see a re-pin: swapping the delinker
    gave `ninja: no work to do`, and swapping the toolchain recompiled only
    the units that happened to be dirty, mixing two compilers' output in one
    object set.

    Unset/absent values are recorded as `-` rather than skipped: going from
    unset to set is itself a change the edges must see.
    """
    import shutil
    parts = []
    for name in ("MSVC_DIR", "DXSDK_DIR"):
        parts.append(f"{name}={os.environ.get(name) or '-'}")
    delinker = shutil.which("vostok-delinker")
    parts.append("delinker=" + (os.path.realpath(delinker) if delinker else "-"))
    return "\n".join(parts) + "\n"


def write_toolchain_id(out: Path | None = None) -> bool:
    """Write TOOLCHAIN_ID if-changed. True when the content moved.

    If-changed matters: this file is an implicit input of all 300 cl edges, so
    rewriting it unconditionally at every configure would recompile the tree
    whenever anything else re-ran configure.
    """
    path = Path(out) if out is not None else REPO / graph.TOOLCHAIN_ID
    want = toolchain_id()
    if path.exists() and path.read_text() == want:
        return False
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(want)
    return True


def emit_link_phase(w: ninja_syntax.Writer, base_objs: list[str]) -> None:
    """PHASE 2: base objs -> candidate .EXE + .map. Opt-in, never in `all`.

    The deliverable is the `.map`: every function's link-assigned RVA and its
    source object, which cross-referenced with the retail RVAs is what recovers
    the original build order (intra-TU order = source-definition order,
    cross-TU = object link order). A normal build never links, so this stays
    out of the default target and behind `ninja candidate` / `gruntz link`.

    The .rsrc comes from the era RC.EXE (toolchain r3+) over the tracked
    src/Gruntz/Gruntz.rc - the candidate is only runnable with it, since every
    MFC dialog is created from a DIALOG resource.
    """
    w.comment("=== PHASE 2: link -> candidate .EXE + .map (opt-in: `ninja candidate`) ===")
    with_res = era_rc_available()
    if not with_res:
        print("[configure] the pinned toolchain ships no RC.EXE (pre-r3): the "
              "candidate will link WITHOUT a .rsrc and `gruntz rsrc check` "
              "cannot run. Re-pin an r3+ toolchain and reconfigure.",
              file=sys.stderr)
    if with_res:
        w.rule("rc", command="$py -m gruntz.tool.rc --out $out --src $in",
               description="rc $out")
        w.build(graph.RESOURCE_RES, "rc", inputs=graph.RESOURCE_SCRIPT,
                implicit=_mods("tool/rc.py") + TOOL_MODS)
    else:
        w.comment("this toolchain ships no RC.EXE (pre-r3), so the candidate "
                  "links WITHOUT a .rsrc: the .map is still exact, the image "
                  "has no dialogs. Re-pin an r3+ toolchain and reconfigure.")
    res_flag = f" --res {graph.RESOURCE_RES}" if with_res else ""
    w.rule("link",
           command=(f"$py -m gruntz.graph.link --out {graph.CANDIDATE_EXE} "
                    f"--objs-dir {graph.BASE_DIR}{res_flag}"),
           description="link candidate EXE + map")
    w.build([graph.CANDIDATE_EXE, graph.CANDIDATE_MAP], "link",
            inputs=base_objs,
            implicit=([graph.RESOURCE_RES] if with_res else [])
                     + [MANIFEST] + LINK_TABLES + LINK_MODS)
    w.build("candidate", "phony", inputs=[graph.CANDIDATE_EXE, graph.CANDIDATE_MAP])
    w.newline()


def emit(out: Path | None = None) -> tuple[int, int]:
    """Write build/build.ninja. Returns (units, pruned artifacts)."""
    manifest, units = load_units()
    pruned = prune_orphan_artifacts(units)
    out = Path(out) if out is not None else REPO / graph.NINJA
    out.parent.mkdir(parents=True, exist_ok=True)
    # Before the edges that declare it, so the first build after a re-pin sees
    # the new identity rather than racing it.
    write_toolchain_id()
    scan = Scanner()
    global_cflags = next(iter(manifest["flags"].values()))

    # Resolved BEFORE the writer opens, so `scan.scanned()` is complete by the
    # time the generator edge is emitted (ninja does not care about edge order).
    cl_edges = [(f"{graph.BASE_DIR}/{u['unit']}.obj", u["source"],
                 scan.headers(u["source"]), u["cflags"], u["unit"]) for u in units]
    pch_of = {u["unit"]: (u["pch"], u["flags"]) for u in units if "pch" in u}
    pch_rows = pch.table(manifest)
    pch_headers = {name: scan.headers(row["source"]) for name, row in pch_rows.items()}
    base_objs = [e[0] for e in cl_edges]
    told = names_in_front_table.counts(names_in_front_table.read(REPO / NAMES_IN_FRONT))
    headers_by_unit = {e[4]: e[2] for e in cl_edges}

    with out.open("w", encoding="utf-8") as f:
        w = ninja_syntax.Writer(f)
        w.comment("GENERATED by gruntz.graph from config/units.toml - do not edit.")
        w.comment("Regenerate: python3 -m gruntz.graph   "
                  "Run: ninja -f build/build.ninja (from the repo root)")
        w.newline()

        w.variable("ninja_required_version", "1.11")
        # .ninja_log / .ninja_deps live beside the manifest, not at the repo root.
        w.variable("builddir", "build")
        # The interpreter line pins PYTHONPATH to THIS checkout's scripts. A
        # shell entered in one worktree exports another's, and a build that
        # silently ran a sibling tree's modules is the worst kind of wrong.
        w.variable("py", f"PYTHONPATH={REPO / 'scripts'} GRUNTZ_DIR={REPO} python3")
        w.variable("cflags", " ".join(global_cflags))
        w.newline()

        # One wineserver serves every cl of this build; past the pool's depth
        # more compilers make it SLOWER (graph.WINE_POOL_DEPTH).
        w.pool("wine", graph.WINE_POOL_DEPTH)
        w.newline()

        w.comment("=== generator: re-emit this manifest when configure inputs move ===")
        w.rule("configure", command="$py -m gruntz.graph",
               description="configure (regenerate build/build.ninja)",
               generator=True)
        # The `cl` dep lists below are baked HERE from the include graph as it
        # stands, so an edit that CHANGES that graph invalidates them. Without
        # the scanned set on this edge nothing notices: ninja keeps using the
        # stale list, and a later edit to a newly-included header does not
        # rebuild its TU. That is silent, and it is exactly the failure a
        # byte-neutrality claim from a header edit depends on not happening.
        w.build(graph.NINJA, "configure",
                implicit=[MANIFEST, *CONFIGURE_MODS, *sorted(scan.scanned()),
                          *([NAMES_IN_FRONT] if (REPO / NAMES_IN_FRONT).is_file() else [])])
        w.newline()

        w.comment("=== cl: source -> base .obj (cl 5.0 /O2 /MT under wine) ===")
        w.rule("cl",
               command="$py -m gruntz.graph.cc --out $out --src $in "
                       "--unit $unit -- $cflags",
               description="cl $unit", pool="wine", restat=True)
        # What the functions of a unit are told stands ON its command line:
        # when the names-in-front table is written again, ninja reruns exactly
        # the edges whose counts moved. `$telling` is empty without a row.
        w.rule("cl_told",
               command="$py -m gruntz.graph.cc --out $out --src $in "
                       "--unit $unit $telling -- $cflags",
               description="cl $unit (told counts)", pool="wine", restat=True)
        # A unit of a project with a precompiled header starts from the
        # project's image: one per (project, flags profile), each made by one
        # `pch` edge that every such unit depends on.
        w.rule("pch",
               command="$py -m gruntz.graph.cc --out $out --src $in "
                       "--pch-create --pch-header $pch_header -- $cflags",
               description="cl /Yc $pch_header ($out)", pool="wine")
        w.rule("cl_pch",
               command="$py -m gruntz.graph.cc --out $out --src $in "
                       "--unit $unit --pch-header $pch_header --pch-use $pch "
                       "$telling -- $cflags",
               description="cl $unit (/Yu $pch_header)",
               pool="wine", restat=True)
        w.rule("cl_yx",
               command="$py -m gruntz.graph.cc --out $out --src $in "
                       "--unit $unit --pch-auto $telling -- $cflags",
               description="cl $unit (/YX)", pool="wine", restat=True)
        w.newline()
        images: dict[str, tuple] = {}
        for obj, src, headers, cflags, unit in cl_edges:
            variables = {"unit": unit}
            if cflags != global_cflags:
                variables["cflags"] = " ".join(cflags)
            implicit = headers + CL_MODS + [graph.TOOLCHAIN_ID]
            if unit in told:
                variables["telling"] = "--told " + ninja_syntax.escape(
                    shlex.quote(names_in_front_table.told(told[unit])))
                implicit = implicit + TOLD_MODS
            rule = "cl_told" if unit in told else "cl"
            if unit in pch_of and pch_of[unit][0] == pch.AUTO:
                implicit = implicit + PCH_MODS
                rule = "cl_yx"
            elif unit in pch_of:
                project, profile = pch_of[unit]
                image = pch.image(project, profile)
                images[image] = (project, cflags)
                variables.update(pch=image, pch_header=pch_rows[project]["header"])
                implicit = implicit + [image] + PCH_MODS
                rule = "cl_pch"
            w.build(obj, rule, inputs=src,
                    implicit=implicit, variables=variables)
        for image, (project, cflags) in sorted(images.items()):
            row = pch_rows[project]
            w.build(image, "pch", inputs=row["source"],
                    implicit=(pch_headers[project] + CL_MODS + PCH_MODS
                              + [graph.TOOLCHAIN_ID]),
                    variables={"pch_header": row["header"],
                               "cflags": " ".join(cflags)})
        w.newline()

        w.comment("=== compdb: units.toml -> the clang-cl compilation db ===")
        # Written if-changed + restat, so a manifest edit that leaves every
        # surviving entry intact re-runs nothing downstream. Extraction reads
        # per-TU flags from this file and a unit with NO entry silently falls
        # back to bare MS flags - the edge is what keeps that from rotting.
        # A toolchain re-pin is visible here: $MSVC_DIR/$DXSDK_DIR are part
        # of graph.TOOLCHAIN_ID, which this edge declares.
        w.rule("compdb", command="$py -m gruntz.graph.compdb --quiet",
               description="compdb", restat=True)
        w.build(COMPDB, "compdb", inputs=MANIFEST,
                implicit=COMPDB_MODS + [graph.TOOLCHAIN_ID])
        w.newline()

        w.comment("=== labels: source + headers + base obj -> per-unit claim fragment ===")
        # One TU's clang IR pass per edge (the expensive step), so a single
        # edit re-extracts only THAT unit. Fragments are written if-changed and
        # the rule restats, so an unchanged symbol set stops here and never
        # reaches model/delink. The header closure is independently required:
        # a header-only RVA claim can be renamed while cl emits no COMDAT in
        # this TU, leaving the object byte-identical and therefore restatted.
        w.rule("labels", command="$py -m gruntz.retail_labels.source --unit $unit",
               description="labels $unit", restat=True)
        fragments = []
        for u in units:
            frag = f"{graph.CLAIMS_DIR}/{u['unit']}.tsv"
            fragments.append(frag)
            w.build(frag, "labels", inputs=u["source"],
                    implicit=[*headers_by_unit[u["unit"]],
                              f"{graph.BASE_DIR}/{u['unit']}.obj", MANIFEST,
                              COMPDB, *LABELS_MODS],
                    variables={"unit": u["unit"]})
        w.newline()

        w.comment("=== model: claims x censuses/providers -> bindings.tsv ===")
        w.rule("model", command="$py -m gruntz.model", description="model",
               restat=True)
        w.build([graph.BINDINGS, graph.VIOLATIONS], "model", inputs=fragments,
                implicit=MODEL_TABLES + MODEL_MODS)
        w.newline()

        w.comment("=== delink: bindings -> synth pdb -> per-unit target objs ===")
        # Keyed on the bindings CONTENT: the delinker re-resolves the model
        # itself, so bindings.tsv is the fingerprint of everything that decides
        # the delink, and model writes it if-changed. A pure code edit never
        # reaches here. The declared output is a STAMP - units with no claim
        # produce no object, so declaring all of them would leave the edge
        # perpetually unbuilt and re-run the whole delink on every build.
        # gruntz.delink.{pdb_synth,data_manifest} also read the base objects:
        # cl's own strings, vtables and RTTI, and the references that place its
        # FP constants. `shapes` digests just that, if-changed, so a code edit
        # that touches none of it stops there. NOT declared, and known:
        # vostok-delinker itself is environment, not a file.
        w.rule("shapes", command="$py -m gruntz.delink.shapes",
               description="what the delink takes from the base objs", restat=True)
        w.build(BASE_SHAPES, "shapes", inputs=base_objs, implicit=SHAPES_MODS)
        w.rule("delink",
               command=(f"$py -m gruntz.delink.run --target-dir {graph.TARGET_DIR} "
                        f"--delink-dir {graph.DELINK_RAW} && touch $out"),
               description="delink GRUNTZ.EXE -> target objs",
               # the manifest is written if-changed, so it can stay older than
               # what it was made from
               restat=True)
        w.build(graph.DELINK_STAMP, "delink",
                inputs=[graph.BINDINGS, RETAIL_EXE],
                implicit=[RELOC_REFERENTS, BASE_SHAPES, *DELINK_MODS, graph.TOOLCHAIN_ID],
                implicit_outputs=[DATA_MANIFEST])
        w.newline()

        w.comment("=== normalize: base + target -> content-addressed copies ===")
        # objdiff pairs BY NAME, so compiler-private data names ($SG/$T/$S),
        # weak externals and jump-table DIR32 labels are rewritten into
        # disposable side-by-side copies. The real objects are untouched, so
        # the transform is matching-NEUTRAL. One stamped edge drives the set;
        # the driver mtime-skips unchanged objects, so a single recompile
        # re-normalizes exactly one pair.
        w.rule("normalize",
               command=(f"$py -m gruntz.compare.normalize --base-dir {graph.BASE_DIR} "
                        f"--target-dir {graph.TARGET_DIR} --out-dir {graph.COMPARE_DIR} "
                        f"--stamp $out"),
               description="normalize base/target objs")
        w.build(graph.NORMALIZE_STAMP, "normalize",
                inputs=base_objs + [graph.DELINK_STAMP],
                implicit=[MANIFEST, DATA_MANIFEST, *NORMALIZE_MODS])
        w.newline()

        w.comment("=== project: the delinked directory -> objdiff.json ===")
        # AFTER the delink, because the pairing census is a DIRECTORY READ:
        # whether a unit pairs with its real target object or with the empty
        # dummy is read off what the delinker wrote, never predicted. Predicting
        # it is what once left two data-only units on the dummy - a pairing
        # objdiff scores 100.00% on every measure with zero totals.
        w.rule("project",
               command=(f"$py -m gruntz.compare.project --target-dir {graph.TARGET_DIR} "
                        f"--out-dir {graph.COMPARE_DIR}"),
               description="project (pairing -> objdiff.json)", restat=True)
        w.build(graph.OBJDIFF_JSON, "project", inputs=[graph.DELINK_STAMP],
                implicit=[MANIFEST, *PROJECT_MODS])
        w.newline()

        w.comment("=== report: comparison copies + pairing -> report.json ===")
        # In-graph so it regenerates ONLY when an object or the pairing moved,
        # which is what lets `gruntz match` say "nothing rebuilt, nothing to
        # report" instead of re-scoring 311 units for a no-op build.
        w.rule("report",
               command=(f"$py -m gruntz.tool.objdiff --project {graph.COMPARE_DIR} "
                        f"--out $out"),
               description="objdiff report")
        w.build(graph.REPORT_JSON, "report",
                inputs=[graph.NORMALIZE_STAMP, graph.OBJDIFF_JSON],
                implicit=REPORT_MODS)
        w.newline()

        w.comment("=== verify: fingerprints (beside compare) + the tiered "
                  "check (after) ===")
        # The fingerprint cache is BINDINGS x sources x clangd; it needs no
        # report, so ninja may schedule it alongside the compare leg - the
        # ordering that matters is fingerprints-before-CHECK, and the check
        # edge's inputs state it. The cache keeps the MAX gate's edit
        # detection honest (a stale cache degrades TOUCHED/REGRESS).
        w.rule("verify_fp", command="$py -m gruntz.verify fingerprints",
               description="verify fingerprints", restat=True)
        w.build(FINGERPRINTS, "verify_fp",
                inputs=[u["source"] for u in units],
                implicit=[graph.BINDINGS, MANIFEST, COMPDB,
                          "config/match_baseline.tsv", *VERIFY_MODS,
                          # an inline function's text is in a header
                          *sorted({h for headers in headers_by_unit.values()
                                   for h in headers})])
        # The fast+normal tiers, opt-in via the `verify` target: gates run
        # when preparing a merge, never in the matching loop. The full/link
        # tiers stay behind `gruntz verify check --tier full`.
        w.rule("verify_check",
               command="$py -m gruntz.verify check && touch $out",
               description="verify check (MAX gate + fast+normal tiers)")
        w.build(VERIFY_STAMP, "verify_check",
                inputs=[graph.REPORT_JSON, FINGERPRINTS],
                implicit=[MANIFEST, *VERIFY_BASELINES, *VERIFY_MODS])
        w.newline()

        w.comment("=== aliases ===")
        w.build("base", "phony", inputs=base_objs)
        w.build("claims", "phony", inputs=fragments)
        w.build("target", "phony", inputs=[graph.DELINK_STAMP])
        w.build("compare", "phony", inputs=[graph.REPORT_JSON])
        w.build("verify", "phony", inputs=[VERIFY_STAMP])
        w.build("all", "phony",
                inputs=base_objs + [graph.BINDINGS, graph.DELINK_STAMP,
                                    graph.OBJDIFF_JSON, graph.REPORT_JSON,
                                    FINGERPRINTS])
        w.default(["all"])
        w.newline()

        emit_link_phase(w, base_objs)

    return len(units), pruned


def main(argv: list[str] | None = None) -> int:
    import argparse
    ap = argparse.ArgumentParser(
        prog="gruntz configure", description=__doc__,
        formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--out", type=Path, help=f"manifest path (default {graph.NINJA})")
    a = ap.parse_args(argv)
    try:
        n, pruned = emit(a.out)
    except OSError as e:
        print(f"[configure] cannot write {a.out or graph.NINJA}: {e}",
              file=sys.stderr)
        return 1
    if pruned:
        print(f"[configure] pruned {pruned} artifact(s) of unit(s) no longer "
              "in config/units.toml", file=sys.stderr)
    print(f"[configure] wrote {a.out or graph.NINJA} ({n} units)")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
