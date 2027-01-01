"""gruntz.verify.fingerprints - has a function been edited since it was banked?

A function's fingerprint (`src_hash` in config/match_baseline.tsv) is a hash of
its own text, so editing one function does not touch its neighbours'. The rule
is gruntz.verify.fingerprint_text's: layout, comments and the spelling of
identifiers do not count, so a format pass or a rename is no edit.

Where the text is:

  * `RVA(addr, size)` stands in front of it, in the unit's source or in a
    header. Nearly every function;
  * a function without a label (the vendored C) is found by name in clangd's
    symbol tree of the unit's source;
  * a function without a text (`??_G` deleting destructors, implicit members)
    has no fingerprint of its own. It gets the hash of the unit's whole source,
    tagged `cpp:`. Such a fallback is UNKNOWN when it moved and never counts as
    an edit of the function.

`compare` says what two fingerprints mean: same, edited or unknown. A hash
without the rule's tag (`n1:`) was made from the lines of the function as they
are written. It is compared with that hash of today's text, so a ledger row
made by the old rule stays good until the next bank or `--migrate` writes the
new one.

The cache is derived and incremental, in build/gen/.
"""

from __future__ import annotations

import hashlib
import json
import re
import subprocess
from pathlib import Path

from gruntz.core.paths import BUILD, REPO
from gruntz.verify import fingerprint_text

CACHE = BUILD / "gen/func_fingerprints.tsv"
TEXTS = BUILD / "gen/text_fingerprints.json"     # per file, see scan_texts
CDB_DIR = BUILD / "clangd"                       # compile_commands.json home

FALLBACK = "cpp:"  # marks a fingerprint we could NOT resolve per-function
SAME, EDITED, UNKNOWN = "same", "edited", "unknown"


class Fingerprint(str):
    """A current fingerprint, with the spellings other rules give the same
    text in `others`."""
    others: tuple[str, ...] = ()

    def __new__(cls, value: str, others: tuple[str, ...] = ()):
        made = super().__new__(cls, value)
        made.others = tuple(filter(None, others))
        return made


def is_fallback(h: str) -> bool:
    return h.startswith(FALLBACK)


def _rule(h: str) -> str:
    return fingerprint_text.RULE if h.startswith(fingerprint_text.RULE) else ""


def compare(banked: str, current: str) -> str:
    """SAME, EDITED, or UNKNOWN when the two cannot be compared: one is the
    fallback, or no rule that made `banked` can read today's text."""
    others = getattr(current, "others", ())
    if banked == current or banked in others:
        return SAME
    if is_fallback(banked) or is_fallback(current):
        return UNKNOWN
    rules = {_rule(h) for h in (current, *others) if not is_fallback(h)}
    return EDITED if _rule(banked) in rules else UNKNOWN


def real_edit(prev_fp: str, cur_fp: str) -> bool:
    """A genuine source edit, not a fingerprint nobody can compare."""
    return compare(prev_fp, cur_fp) == EDITED


def cpp_hash(source: str) -> str:
    """12-hex sha1 of a unit's whole source file, byte for byte."""
    p = REPO / source
    return hashlib.sha1(p.read_bytes()).hexdigest()[:12] if p.is_file() \
        else "nosrc"


def _sha12(text: str) -> str:
    return hashlib.sha1(text.encode("utf-8", "replace")).hexdigest()[:12]


# --------------------------------------------------------------------------- #
# the texts of the tree                                                       #
# --------------------------------------------------------------------------- #
class Texts:
    """The fingerprints the files themselves give: of a whole file, and of the
    function behind each address label."""

    def __init__(self, files: dict[str, tuple[str, dict[int, str]]]):
        self.files = files
        self.by_rva = {rva: h for _path, (_file, found) in sorted(files.items())
                       for rva, h in found.items()}

    def file(self, source: str) -> str:
        known = self.files.get(source)
        return FALLBACK + (known[0] if known else "nosrc")


def readable(path: str) -> bool:
    return path.endswith((".cpp", ".c", ".h", ".hpp", ".inl"))


def scan_texts() -> Texts:
    """Read src/ and include/, and the units' own sources elsewhere; a file is
    read again only when its bytes changed."""
    try:
        cached = json.loads(TEXTS.read_text())
    except (OSError, ValueError):
        cached = {}
    if cached.get("rule") != fingerprint_text.RULE:
        cached = {"files": {}}
    paths = {str(p.relative_to(REPO)) for root in ("src", "include")
             for p in (REPO / root).rglob("*") if readable(p.name) and p.is_file()}
    paths.update(source for source in unit_sources().values()
                 if source and (REPO / source).is_file())
    files, kept = {}, {}
    for path in sorted(paths):
        data = (REPO / path).read_bytes()
        digest = hashlib.sha1(data).hexdigest()
        entry = cached["files"].get(path)
        if entry is None or entry[0] != digest:
            whole, found = fingerprint_text.read(data.decode("utf-8", "replace"))
            entry = [digest, whole, {f"{rva:#x}": h for rva, h in found.items()}]
        kept[path] = entry
        files[path] = (entry[1], {int(rva, 16): h for rva, h in entry[2].items()})
    if kept != cached["files"]:
        TEXTS.parent.mkdir(parents=True, exist_ok=True)
        TEXTS.write_text(json.dumps({"rule": fingerprint_text.RULE, "files": kept}))
    return Texts(files)


def unit_sources() -> dict[str, str]:
    from gruntz import manifest
    return {u["unit"]: u.get("source", "") for u in manifest.units()}


#: The Model's channel of `RVA_COMPGEN` labels: the source says that cl wrote
#: the function and that it has no text.
GENERATED = "src_compgen"


def unit_functions() -> tuple[dict[str, dict[str, int]], set[int]]:
    """(unit -> {mangled name: rva}, the rvas of GENERATED functions), from the
    Model (the one rva/unit/name join)."""
    from gruntz.model import resolve
    out: dict[str, dict[str, int]] = {}
    generated = set()
    for b in resolve().functions:
        if b.name and b.unit:
            out.setdefault(b.unit, {})[b.name] = b.rva
            if b.channel == GENERATED:
                generated.add(b.rva)
    return out, generated


def units_to_name(umang: dict[str, dict[str, int]], labelled: dict[int, str],
                  generated: set[int]) -> set[str]:
    """Units clangd has to read: those with a function whose text only its name
    finds, and those with a ledger row the old rule made."""
    from gruntz.verify import baseline
    units = {unit for unit, functions in umang.items()
             if any(rva not in labelled and rva not in generated
                    for rva in functions.values())}
    return units | {unit for (unit, _name), row in baseline.load().items()
                    if not is_fallback(row["fp"]) and not _rule(row["fp"])}


# --------------------------------------------------------------------------- #
# cache I/O                                                                   #
# --------------------------------------------------------------------------- #
_COLUMNS = "# [functions]\tunit\tmangled\tsrc_hash\tas_written"


def load_cache() -> tuple[dict[str, dict], dict[tuple[str, str], Fingerprint]]:
    """(units{unit: {cpp_hash, source, named}}, funcs{(unit, mangled):
    Fingerprint}); empty when another version wrote the cache. `named` says
    that clangd has read this state of the unit."""
    units: dict[str, dict] = {}
    funcs: dict[tuple[str, str], Fingerprint] = {}
    if not CACHE.is_file():
        return units, funcs
    lines = CACHE.read_text().splitlines()
    if _COLUMNS not in lines:
        return units, funcs
    section = None
    for line in lines:
        if line.startswith("# [units]"):
            section = "u"
            continue
        if line == _COLUMNS:
            section = "f"
            continue
        if not line or line.startswith("#"):
            continue
        c = line.split("\t")
        if section == "u" and len(c) >= 4:
            units[c[0]] = {"cpp_hash": c[1], "source": c[2], "named": c[3] == "named"}
        elif section == "f" and len(c) >= 4:
            funcs[(c[0], c[1])] = Fingerprint(c[2], (c[3],))
    return units, funcs


def write_cache(units: dict[str, dict],
                funcs: dict[tuple[str, str], Fingerprint]) -> None:
    """`as_written` is the old rule's hash, empty where that rule found none."""
    CACHE.parent.mkdir(parents=True, exist_ok=True)
    out = ["# func source fingerprints - generated by gruntz.verify."
           "fingerprints.\n",
           "# Derived cache (gitignored). Consumed by gruntz.verify.\n",
           "# [units]\tunit\tcpp_hash\tsource\tnamed\n"]
    for u in sorted(units):
        out.append(f"{u}\t{units[u]['cpp_hash']}\t{units[u]['source']}\t"
                   f"{'named' if units[u]['named'] else '-'}\n")
    out.append(_COLUMNS + "\n")
    for k in sorted(funcs):
        others = getattr(funcs[k], "others", ())
        out.append(f"{k[0]}\t{k[1]}\t{funcs[k]}\t{others[0] if others else ''}\n")
    CACHE.write_text("".join(out))


# --------------------------------------------------------------------------- #
# the fingerprinter (what bank/check consume)                                 #
# --------------------------------------------------------------------------- #
def fingerprinter():
    """Return (fp, cpp_of, stale): fp(unit, mangled) -> CURRENT Fingerprint.

    The cache's per-function hash when the cache is fresh for the unit AND has
    the function; otherwise a FALLBACK-tagged hash of the unit's source. `stale`
    collects units whose cache is stale/absent (the dangerous fallback).
    """
    sources = unit_sources()
    cache_units, cache_funcs = load_cache()
    texts = None
    cur_cpp: dict[str, str] = {}

    def cpp_of(unit: str) -> str:
        if unit not in cur_cpp:
            cur_cpp[unit] = cpp_hash(sources.get(unit, ""))
        return cur_cpp[unit]

    stale: set = set()

    def fp(unit: str, mangled: str) -> Fingerprint:
        nonlocal texts
        h = cpp_of(unit)
        as_written = FALLBACK + h
        cu = cache_units.get(unit)
        if cu and cu.get("cpp_hash") == h:
            real = cache_funcs.get((unit, mangled))
            if real is not None:
                return Fingerprint(real, (*real.others, as_written))
        else:
            stale.add(unit)                     # unit's cache stale/absent
        if texts is None:
            texts = scan_texts()
        return Fingerprint(texts.file(sources.get(unit, "")), (as_written,))

    return fp, cpp_of, stale


# --------------------------------------------------------------------------- #
# mangled -> qualified source name bridge                                     #
# --------------------------------------------------------------------------- #
def demangle_map(names: set) -> dict[str, str]:
    """C++ mangled -> 'Class::Method' qualified key, one batched llvm-undname."""
    cpp = sorted(n for n in names if n.startswith("?"))
    if not cpp:
        return {}
    # NOTE the trailing newline: without it llvm-undname drops the final name.
    proc = subprocess.run(["llvm-undname"], input="\n".join(cpp) + "\n",
                          capture_output=True, text=True)
    out: dict[str, str] = {}
    for block in proc.stdout.split("\n\n"):
        lines = block.splitlines()
        if len(lines) >= 2 and lines[0] in names:
            q = _qualified_of(lines[1])
            if q:
                out[lines[0]] = q
    return out


def _qualified_of(demangled: str) -> str | None:
    """'public: int __thiscall CFileIO::Open(char const *,...)' -> 'CFileIO::Open'."""
    # A function-pointer return type wraps the declared name in parentheses:
    #   void (__cdecl * __thiscall C::Get(...))(char *, int)
    # The first `(` therefore belongs to the return type, not the parameter
    # list.  Prefer the qualified identifier which is itself followed by `(`.
    wrapped = re.search(
        r"(?<![\w:])((?:~?[A-Za-z_]\w*::)+~?[A-Za-z_]\w*)\s*\(",
        demangled)
    if wrapped:
        return wrapped.group(1)
    head = demangled.split("(", 1)[0].strip()    # drop the parameter list
    if not head:
        return None
    tok = head.split()[-1]                       # name follows retty/callconv
    if "`" in tok or "'" in tok:                 # compiler-generated -> no source
        return None
    return tok


def _candidates(mangled: str) -> list:
    """Source-name candidates for a C symbol: undo the cdecl/stdcall
    decoration (leading `_`, trailing `@N` stdcall arg-byte count)."""
    cands = []
    for n in (mangled, mangled.split("@", 1)[0]):
        cands += [n, n[1:] if n.startswith("_") else n, n.lstrip("_")]
    return list(dict.fromkeys(cands))


# --------------------------------------------------------------------------- #
# minimal clangd LSP client (documentSymbol only)                             #
# --------------------------------------------------------------------------- #
class Clangd:
    def __init__(self):
        import os
        self.proc = subprocess.Popen(
            ["clangd", "--log=error", "--header-insertion=never",
             "--background-index=false",
             f"--compile-commands-dir={CDB_DIR}"],
            cwd=REPO, stdin=subprocess.PIPE, stdout=subprocess.PIPE,
            stderr=subprocess.DEVNULL)
        self._id = 0
        self._request("initialize", {
            "processId": os.getpid(), "rootUri": REPO.as_uri(),
            "capabilities": {"textDocument": {"documentSymbol": {
                "hierarchicalDocumentSymbolSupport": True}}}})
        self._notify("initialized", {})

    def _send(self, payload: dict) -> None:
        import json
        body = json.dumps({"jsonrpc": "2.0", **payload}).encode()
        self.proc.stdin.write(
            f"Content-Length: {len(body)}\r\n\r\n".encode() + body)
        self.proc.stdin.flush()

    def _recv(self) -> dict:
        import json
        import re
        headers = b""
        while not headers.endswith(b"\r\n\r\n"):
            b1 = self.proc.stdout.read(1)
            if not b1:
                raise RuntimeError("clangd exited unexpectedly (EOF)")
            headers += b1
        length = int(re.search(rb"Content-Length: (\d+)", headers).group(1))
        return json.loads(self.proc.stdout.read(length))

    def _notify(self, method: str, params: dict) -> None:
        self._send({"method": method, "params": params})

    def _request(self, method: str, params: dict, timeout: float = 120.0):
        import time
        self._id += 1
        self._send({"id": self._id, "method": method, "params": params})
        deadline = time.monotonic() + timeout
        while time.monotonic() < deadline:
            msg = self._recv()
            if msg.get("method") == "window/workDoneProgress/create":
                self._send({"id": msg["id"], "result": None})
                continue
            if msg.get("id") == self._id:
                if "error" in msg:
                    raise RuntimeError(
                        f"clangd error: {msg['error'].get('message')}")
                return msg.get("result")
        raise RuntimeError(f"clangd: no reply to {method} within {timeout}s")

    def document_symbols(self, path: Path) -> list:
        self._notify("textDocument/didOpen", {"textDocument": {
            "uri": path.as_uri(), "languageId": "cpp", "version": 1,
            "text": path.read_text(errors="replace")}})
        return self._request("textDocument/documentSymbol", {
            "textDocument": {"uri": path.as_uri()}}) or []

    def close(self) -> None:
        try:
            self._request("shutdown", {}, timeout=5)
            self._notify("exit", {})
        except Exception:  # noqa: BLE001 - best-effort teardown
            pass
        self.proc.terminate()


def body_ranges(symbols: list) -> dict[str, list]:
    """Hierarchical DocumentSymbol[] -> {qualified_name: [(start, end)]}.

    Keep the multi-line range(s) (the definition body); a name with only
    single-line ranges keeps those. Genuine overloads are unioned.
    """
    acc: dict[str, list] = {}

    def walk(syms, prefix):
        for s in syms:
            k = s.get("kind")
            nm = s.get("name", "")
            if k in (6, 9, 12):  # Method / Constructor / Function
                r = s["range"]
                acc.setdefault(prefix + nm, []).append(
                    (r["start"]["line"], r["end"]["line"]))
            child_prefix = prefix + nm + "::" if k in (3, 5, 11, 23) else prefix
            walk(s.get("children") or [], child_prefix)

    walk(symbols, "")
    chosen: dict[str, list] = {}
    for name, ranges in acc.items():
        multi = [r for r in ranges if r[1] > r[0]]
        chosen[name] = sorted(multi or ranges)
    return chosen


def _bodies(lines: list, ranges: list) -> str:
    return "\n--\n".join("\n".join(lines[a:b + 1]) for (a, b) in ranges)


# --------------------------------------------------------------------------- #
# regenerate (incremental)                                                    #
# --------------------------------------------------------------------------- #
def regenerate(force_all: bool = False, verbose: bool = False) -> int:
    sources = unit_sources()
    umang, generated = unit_functions()
    cache_units, cache_funcs = load_cache()
    texts = scan_texts()
    by_name = units_to_name(umang, texts.by_rva, generated)

    cur_cpp: dict[str, str] = {}
    todo: list[str] = []
    for unit, source in sources.items():
        if not source:
            continue
        cur_cpp[unit] = cpp_hash(source)
        cached = cache_units.get(unit, {})
        if unit in by_name and (force_all or not cached.get("named")
                                or cached["cpp_hash"] != cur_cpp[unit]):
            todo.append(unit)

    new_units: dict[str, dict] = {}
    new_funcs: dict[tuple[str, str], Fingerprint] = {}
    for unit, source in sources.items():           # carry unchanged units over
        if unit not in cur_cpp or unit in todo:
            continue
        cached = cache_units.get(unit, {})
        same = cached.get("cpp_hash") == cur_cpp[unit]
        new_units[unit] = {"cpp_hash": cur_cpp[unit], "source": source,
                           "named": same and cached["named"]}
        for k, v in cache_funcs.items():
            if k[0] == unit and same and cached["named"]:
                new_funcs[k] = v

    if todo:
        for unit in todo:
            new_units[unit] = {"cpp_hash": cur_cpp[unit],
                               "source": sources[unit], "named": True}
        allm: set = set()
        for u in todo:
            allm |= umang.get(u, {}).keys()
        if allm:
            m2q = demangle_map(allm)
            lsp = Clangd()
            try:
                for unit in todo:
                    path = (REPO / sources[unit]).resolve()
                    if not path.is_file():
                        continue
                    chosen = body_ranges(lsp.document_symbols(path))
                    lines = path.read_text(errors="replace").splitlines()
                    bodies = {q: _bodies(lines, rs) for q, rs in chosen.items()}
                    n = 0
                    for m in umang.get(unit, {}):
                        q = m2q.get(m) if m.startswith("?") else next(
                            (c for c in _candidates(m) if c in bodies), None)
                        if q and q in bodies:
                            body = bodies[q]
                            new_funcs[(unit, m)] = Fingerprint(
                                fingerprint_text.of_text(body), (_sha12(body),))
                            n += 1
                    if verbose:
                        print(f"  {unit}: {n}/{len(umang.get(unit, {}))} "
                              f"fingerprinted ({len(chosen)} defs in clangd)")
            finally:
                lsp.close()

    # A label says where the text is, whatever the file: it outranks the name.
    for unit, functions in umang.items():
        for m, rva in functions.items():
            if unit in new_units and rva in texts.by_rva:
                found = new_funcs.get((unit, m))
                new_funcs[(unit, m)] = Fingerprint(
                    texts.by_rva[rva], getattr(found, "others", ()))

    write_cache(new_units, new_funcs)
    print(f"func fingerprints: {len(new_funcs)} functions  "
          f"({len(texts.by_rva)} label(s) read, {len(todo)} unit(s) parsed by clangd)")
    return 0


def main(argv=None) -> int:
    import argparse
    ap = argparse.ArgumentParser(
        prog="gruntz verify fingerprints", description=__doc__,
        formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--all", action="store_true",
                    help="let clangd read its units again (ignore the cache)")
    ap.add_argument("-v", "--verbose", action="store_true",
                    help="name each unit as it is re-parsed")
    ap.add_argument("--migrate", action="store_true",
                    help="give every row of config/match_baseline.tsv (and each "
                         "current wall review) the hash of its text by today's "
                         "rule; no score changes. Refuses when a text is missing")
    ap.add_argument("--dry-run", action="store_true",
                    help="with --migrate: report the counts and write nothing")
    a = ap.parse_args(argv)
    if a.dry_run and not a.migrate:
        ap.error("--dry-run goes with --migrate")
    if a.migrate:
        from gruntz.verify import fingerprint_migrate
        return fingerprint_migrate.run(a.dry_run)
    return regenerate(force_all=a.all, verbose=a.verbose)
