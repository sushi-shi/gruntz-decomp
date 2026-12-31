"""gruntz.verify.thunk_probe - the decorated name cl gives a declaration.

    decorate(unit, current, "int CGrunt::Select(CGrunt* other) const")

The answer comes from the pinned compiler, with the types of the unit's own
headers. The unit's `#include` lines are preprocessed, the declaration is
planted in the text under a placeholder name, and the object's symbol table
is read back:

* a member goes into the body of its class, so its scope, the numbering of
  repeated names and the types it mentions are the class's own;
* a free function goes behind the headers;
* the placeholder is exported (`__declspec(dllexport)`), which makes cl write
  an inline body nobody calls. The attribute is not part of the name.

`current` is the present decorated name; it supplies the access of a member
unless the declaration starts with `public:`, `protected:` or `private:`.
"""

from __future__ import annotations

import re
import tempfile
from pathlib import Path

from gruntz.tool import ToolError

PLACEHOLDER = "GruntzThunkProbe"

_QUALIFIED = re.compile(r"(?P<scope>(?:[A-Za-z_]\w*::)*)(?P<name>~?[A-Za-z_]\w*)\s*\(")
_ACCESS = re.compile(r"\s*(public|protected|private)\s*:\s*")
_INCLUDE = re.compile(r"^[ \t]*#[ \t]*include\b.*$", re.M)


def _match_parenthesis(text: str, at: int) -> int:
    depth = 0
    for index in range(at, len(text)):
        depth += {"(": 1, ")": -1}.get(text[index], 0)
        if depth == 0:
            return index
    raise ToolError(f"unbalanced parentheses in {text!r}")


def parse(declaration: str) -> tuple[list[str], str, str, str]:
    """(enclosing classes, function name, declaration with the placeholder in
    the name's place, access word or '')."""
    text = declaration.strip().rstrip(";").strip()
    access = _ACCESS.match(text)
    if access:
        text = text[access.end():]
    match = _QUALIFIED.search(text)
    if not match:
        raise ToolError(f"no function name in front of a parameter list in "
                        f"{declaration!r}")
    end = _match_parenthesis(text, match.end() - 1)
    scopes = match["scope"].split("::")[:-1]
    planted = text[:match.start()] + "@NAME@" + text[match.end("name"):end + 1] \
        + text[end + 1:]
    return scopes, match["name"], planted, access[1] if access else ""


_NOT_THE_RESULT = re.compile(
    r"\b(?:virtual|static|inline|extern|__inline|__forceinline|__cdecl|__stdcall|"
    r"__fastcall|__thiscall|CALLBACK|WINAPI|PASCAL|AFX_CDECL|afx_msg)\b")


def body(planted: str) -> str:
    """A body cl accepts for the planted declaration's result type."""
    result = " ".join(_NOT_THE_RESULT.sub(" ", planted.split("@NAME@")[0]).split())
    if result in ("", "void"):
        return "{}"
    return f"{{ return *({result.rstrip('& ')}*)0; }}"


def class_body(text: str, scopes: list[str]) -> int:
    """Where the body of the class `scopes` names starts in preprocessed text:
    the offset behind its `{`. ToolError when the headers do not define it."""
    at, end = 0, len(text)
    for name in scopes:
        head = re.compile(rf"\b(?:class|struct)\s+(?:__declspec\([^)]*\)\s*)?"
                          rf"{re.escape(name)}\b\s*(?::[^;{{]*)?\{{")
        match = head.search(text, at, end)
        if not match:
            raise ToolError(f"no definition of {name} in the unit's headers")
        at = match.end()
    return at


def access_of(decorated: str) -> str:
    match = re.search(r"@@([A-Z])", decorated)
    letter = match[1] if match else "Q"
    return "private" if letter in "ABCDEF" else \
        "protected" if letter in "IJKLMN" else "public"


def plant(headers: str, current: str, declaration: str) -> tuple[str, str, bool]:
    """(source text, the function's name, whether it is a constructor)."""
    scopes, name, planted, access = parse(declaration)
    if name.startswith("~"):
        raise ToolError("a destructor's name follows from its class: use "
                        "--candidates with ??1Class@@UAE@XZ (virtual) or "
                        "??1Class@@QAE@XZ")
    constructor = bool(scopes) and name == scopes[-1]
    spelled = planted.replace("@NAME@", name if constructor else PLACEHOLDER)
    probe = f"__declspec(dllexport) {spelled} {body(planted)}"
    if not scopes:
        return f"{headers}\n{probe}\n", name, False
    at = class_body(headers, scopes)
    access = access or access_of(current)
    return (headers[:at] + f"\n{access}: {probe}\n"
            # what follows the brace had the class's default access
            + ("public:\n" if re.search(r"\bstruct\b[^{}]*\{$", headers[:at])
               else "private:\n") + headers[at:], name, constructor)


def find(symbols, name: str, scopes: list[str], constructor: bool,
         known: set[str]) -> str:
    """The probe's decorated name among an object's symbols."""
    if constructor:
        front = "??0" + "@".join(reversed(scopes)) + "@@"
        hits = [s for s in symbols if s.startswith(front) and s not in known]
    else:
        hits = [s for s in symbols if PLACEHOLDER in s]
    hits = sorted(set(hits))
    if len(hits) != 1:
        raise ToolError(f"cl left {len(hits)} symbols for the declaration: "
                        + (", ".join(hits) or "none"))
    return hits[0].replace(PLACEHOLDER, name)


def decorate(unit: str, current: str, declaration: str) -> str:
    """cl's decorated name of `declaration` in the headers of `unit`."""
    from gruntz import manifest
    from gruntz.core.coff import Coff
    from gruntz.core.paths import BUILD, REPO
    from gruntz.tool import cl

    spec = manifest.by_unit().get(unit)
    if spec is None:
        raise ToolError(f"no unit {unit!r} in config/units.toml")
    source = REPO / spec["source"]
    flags = list(manifest.flag_profiles()[spec["flags"]])
    includes = "\n".join(_INCLUDE.findall(source.read_text(errors="replace")))
    scopes, _name, _planted, _access = parse(declaration)
    BUILD.mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(dir=BUILD, prefix="thunk-probe-") as folder:
        work = Path(folder)
        plain, headers = work / "headers.cpp", work / "headers.i"
        plain.write_text(includes + "\n")
        _preprocess(plain, headers, flags, source.parent)
        text = headers.read_text(errors="replace")
        out, name, constructor = plant(text, current, declaration)
        probe, obj = work / "probe.cpp", work / "probe.obj"
        probe.write_text(out)
        cl.compile(probe, obj, flags)
        symbols = {s[0] for s in Coff(obj).symbols}
        known = set()
        if constructor:
            other = work / "plain.obj"
            (work / "plain.cpp").write_text(text)
            cl.compile(work / "plain.cpp", other, flags)
            known = {s[0] for s in Coff(other).symbols}
        return find(symbols, name, scopes, constructor, known)


def _preprocess(source: Path, out: Path, flags: list[str], folder: Path) -> None:
    """`cl /P`: the text of a source behind its preprocessor."""
    from gruntz.tool.cl import repo_include_flags
    from gruntz.tool.wine import era_tool, run, winepath
    keep = [flag for flag in flags if flag.lower() not in ("/c", "-c")]
    output, _rc = run(["wine", str(era_tool("cl.exe")), *repo_include_flags(),
                       f"/I{winepath(folder)}", *keep, "/P", winepath(source)],
                      cwd=out.parent, success=out)
    if not out.is_file():
        raise ToolError("cl /P wrote nothing:\n"
                        + "\n".join(output.strip().splitlines()[-8:]))
