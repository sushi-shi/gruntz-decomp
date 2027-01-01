"""gruntz.tool.wine - the shared era-toolchain plumbing.

    gruntz tool wine --init [--force] | --verify | --shutdown

Everything cl/link/rc need to run under wine, in one place: tool lookup,
path translation, the persistent wineserver, prefix initialisation (registry
PATH/INCLUDE/LIB + MSDIS100.DLL for link.exe), and the one hang-proof runner.
Callers above tool/ never see wine.
"""

from __future__ import annotations

import os
import shutil
import signal
import struct
import subprocess
import tempfile
from pathlib import Path

from gruntz.core.paths import dxsdk_dir, msvc_dir
from gruntz.tool import ToolError


def find_ci(d: Path, name: str) -> Path | None:
    """Case-insensitive lookup (the toolchain mixes CL.EXE / cl.exe case)."""
    if not d.is_dir():
        return None
    low = name.lower()
    return next((p for p in d.iterdir() if p.name.lower() == low), None)


def require(prog: str) -> str:
    """`prog`'s path on $PATH, or a ToolError naming the fix.

    Everything under tool/ used to spawn wine/winepath straight from a bare
    name, so a shell outside `nix develop` got a FileNotFoundError traceback
    out of subprocess - including from `gruntz tool wine --verify`, which
    exists precisely to answer "is wine set up?".
    """
    hit = shutil.which(prog)
    if hit is None:
        raise ToolError(f"{prog} not found on PATH - run inside `nix develop`")
    return hit


def toolchain_root() -> Path:
    """$MSVC_DIR as a Path, as a ToolError rather than a RuntimeError.

    gruntz.core.paths raises RuntimeError, which no tool main() catches; the
    layer's own error type is what the drivers report on.
    """
    try:
        return msvc_dir()
    except RuntimeError as e:
        raise ToolError(str(e)) from e


def era_tool(name: str) -> Path:
    """$MSVC_DIR/bin/<name>, or a ToolError naming the fix."""
    root = toolchain_root()
    p = find_ci(root / "bin", name)
    if p is None:
        # rc.exe and the link.exe DLLs are the two things an older pinned
        # toolchain release actually lacks; naming the release is only honest
        # for those.
        hint = (" (rc.exe arrived in toolchain release r3)"
                if name.lower() == "rc.exe" else "")
        raise ToolError(f"{name} not found under {root}/bin - run inside "
                        f"`nix develop`{hint}")
    require("wine")
    return p


def prefix() -> Path:
    return Path(os.environ.get("WINEPREFIX") or Path.home() / ".wine")


#: {(dosdevices, its time stamp): [(a drive's directory, "G:")]}, the longest
#: directory first.
_drives: dict[tuple[Path, int], list[tuple[str, str]]] = {}


def drives() -> list[tuple[str, str]]:
    """The drive letters of the prefix, read from its dosdevices links."""
    links = prefix() / "dosdevices"
    here = links, links.stat().st_mtime_ns if links.is_dir() else 0
    if here not in _drives:
        found = []
        for link in links.iterdir() if links.is_dir() else ():
            if len(link.name) == 2 and link.name[1] == ":" and link.name[0].isalpha():
                target = os.path.realpath(link)
                if os.path.isdir(target):
                    found.append((target.rstrip("/"), link.name.upper()))
        # A directory two letters name takes the earlier one.
        _drives[here] = sorted(found, key=lambda d: (-len(d[0]), d[1]))
    return _drives[here]


def winepath(p: Path | str) -> str:
    """Unix path -> windows path, by the prefix's drive letters.

    The letters are links to directories, so the answer needs no Wine: the
    `winepath` program starts three processes and takes 70 ms to read the same
    links, and one compile asks for nine paths. The deepest drive wins, so
    a prefix that maps a letter to the checkout gives every file in it a path
    that does not say where the checkout is.
    """
    require("wine")
    text = os.path.abspath(p)
    for root, letter in drives():
        if text == root or text.startswith(root + "/"):
            return letter + (text[len(root):].replace("/", "\\") or "\\")
    raise ToolError(f"no drive of the wine prefix {prefix()} holds {text} - the "
                    "prefix may not be initialised; run `gruntz init`")


def ensure_wineserver() -> None:
    """`wineserver -p60`: keep the server 60s past the last client, so parallel
    `wine cl` invocations under ninja skip the cold start, yet it exits on
    its own afterwards (bare `-p` persisted forever and leaked). Idempotent."""
    ws = shutil.which("wineserver")
    if ws:
        subprocess.run([ws, "-p60"], check=False, stdin=subprocess.DEVNULL,
                       stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)


def server_pid() -> int | None:
    """The process that holds the lock of the prefix's server, if one runs."""
    import fcntl
    place, flock = prefix().stat(), "@hhqqi0q"
    lock = Path(f"/tmp/.wine-{os.getuid()}",
                f"server-{place.st_dev:x}-{place.st_ino:x}", "lock")
    try:
        with lock.open("rb+") as held:
            kind, _whence, _start, _length, pid = struct.unpack(flock, fcntl.fcntl(
                held, fcntl.F_GETLK, struct.pack(flock, fcntl.F_WRLCK, 0, 0, 0, 0)))
    except OSError:
        return None
    return pid if kind != fcntl.F_UNLCK else None


def boot() -> None:
    """Have the prefix's session started by a program whose clock runs. The
    first program of a server starts the services, and under `frozen_clock`
    they wait for ever. Costs nothing when this server has done it."""
    ensure_wineserver()
    stamp, server = prefix() / ".booted", server_pid()
    if server and stamp.is_file() and stamp.read_text() == str(server):
        return
    subprocess.run([require("winepath"), "-w", "/"], check=False,
                   stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL,
                   stderr=subprocess.DEVNULL)
    stamp.write_text(str(server_pid()))


def frozen_clock(second: int) -> dict[str, str]:
    """What to add to a process's environment so that its wall clock stands
    still at `second` (UTC); a ToolError when the shell has no libfaketime.

    Only the wall clock: Wine waits on the monotonic one, and the times of
    files stay their own."""
    import datetime
    library = os.environ.get("GRUNTZ_FAKETIME_LIB")
    if not library or not Path(library).is_file():
        raise ToolError("GRUNTZ_FAKETIME_LIB names no libfaketime - run inside "
                        "`nix develop`")
    at = datetime.datetime.fromtimestamp(second, datetime.timezone.utc)
    return {"LD_PRELOAD": library, "TZ": "UTC",
            "FAKETIME": at.strftime("%Y-%m-%d %H:%M:%S"),
            "FAKETIME_DONT_FAKE_MONOTONIC": "1", "NO_FAKE_STAT": "1"}


def shutdown_wineserver() -> None:
    """`wineserver -k`: reap the persistent server (leaked servers slow builds
    and hold deleted files open - kill between long sessions)."""
    ws = shutil.which("wineserver")
    if ws:
        subprocess.run([ws, "-k"], check=False)


def run(argv: list[str], *, cwd: Path | None = None,
        timeout: float | None = None,
        success: Path | None = None) -> tuple[str, int]:
    """Run one wine tool hang-proof; return (combined output, returncode).

    Wine intermittently leaves a finished-but-unreaped grandchild
    (mspdbsrv/conhost/...) holding the inherited stdio, which wedges a capture
    PIPE forever even though the artifact is already written. So: output to a
    temp FILE, the tool in its own process group, a bounded wait; on a stall
    SIGKILL the group and let `success` (the artifact the caller expects)
    decide the verdict.
    """
    os.environ.setdefault("WINEDEBUG", "fixme-all,err-kerberos")
    ensure_wineserver()
    if timeout is None:
        timeout = float(os.environ.get("GRUNTZ_WINE_TIMEOUT", "300"))
    with tempfile.TemporaryFile() as logf:
        try:
            proc = subprocess.Popen(argv, cwd=str(cwd) if cwd else None,
                                    stdin=subprocess.DEVNULL, stdout=logf,
                                    stderr=subprocess.STDOUT,
                                    start_new_session=True)
        except FileNotFoundError as e:
            raise ToolError(f"{argv[0]} not found on PATH - run inside "
                            "`nix develop`") from e
        try:
            proc.wait(timeout=timeout)
            rc = proc.returncode
        except subprocess.TimeoutExpired:
            try:
                os.killpg(os.getpgid(proc.pid), signal.SIGKILL)
            except (ProcessLookupError, PermissionError):
                pass
            proc.wait()
            rc = 0 if success is not None and success.exists() else 1
        logf.seek(0)
        return logf.read().decode("utf-8", "replace"), rc


# --------------------------------------------------------------------------- #
# prefix initialisation
# --------------------------------------------------------------------------- #

_ENV_KEY = (r"HKEY_LOCAL_MACHINE\SYSTEM\CurrentControlSet\Control"
            r"\Session Manager\Environment")
#: Where cl writes the files it hands from pass to pass. Wine's default has
#: the name of the user in it, and its length reaches some objects
#: (docs/vc5/comdat-order.md). Wine takes TMP from the registry only.
TEMP = r"C:\windows\temp"


def _reg(*args: str, capture: bool = False) -> subprocess.CompletedProcess:
    quiet = {} if capture else {"stdout": subprocess.DEVNULL,
                                "stderr": subprocess.DEVNULL}
    return subprocess.run([require("wine"), "reg", *args], check=False,
                          text=True, capture_output=capture, **quiet)


def _wanted_environment() -> dict[str, str]:
    """What the registry has to hold: the toolchain's programs on PATH, its
    headers and libraries in INCLUDE and LIB."""
    msvc = toolchain_root()
    try:
        dx = dxsdk_dir()
    except RuntimeError as e:
        raise ToolError(str(e)) from e
    return {"PATH": winepath(msvc / "bin"),
            "INCLUDE": ";".join([winepath(dx / "Include"), winepath(msvc / "include")]),
            "LIB": ";".join([winepath(dx / "Lib"), winepath(msvc / "lib")])}


def configured() -> bool:
    """Whether the prefix's registry FILE holds the wanted environment.

    Read from system.reg, so a shell that is entered for one command does not
    start Wine five times to hear that nothing has to change.
    """
    try:
        text = (prefix() / "system.reg").read_text(errors="replace")
        user = (prefix() / "user.reg").read_text(errors="replace")
        wanted = _wanted_environment()
    except (OSError, ToolError):
        return False
    if '"TMP"="' + TEMP.replace("\\", "\\\\") + '"' not in user:
        return False
    section = text.partition("Session Manager\\\\Environment]")[2].partition("\n[")[0]
    held = {}
    for line in section.splitlines():
        name, _, value = line.partition("=")
        held[name.strip('"').upper()] = value
    def spelled(name: str) -> str:
        return wanted[name].replace("\\", "\\\\")
    return (spelled("PATH") in held.get("PATH", "")
            and all(held.get(name, "").endswith(f'"{spelled(name)}"')
                    for name in ("INCLUDE", "LIB")))


def ensure_link_deps() -> None:
    """link.exe statically imports MSDIS100.DLL, which itself imports
    MSVCP50.DLL. Toolchain r3+ bundles both beside link.exe (the app dir wins
    the DLL search); a pre-r3 prefix may instead carry the import-free stub
    MSDIS100.DLL in syswow64, which loads without MSVCP50 - accept whichever
    resolves."""
    root = toolchain_root()
    if find_ci(root / "bin", "msdis100.dll") is not None:
        if find_ci(root / "bin", "msvcp50.dll") is None:
            raise ToolError("msdis100.dll present but msvcp50.dll missing "
                            "from the toolchain - re-pin the r3+ release")
        return
    if find_ci(prefix() / "drive_c/windows/syswow64", "msdis100.dll") is not None:
        return
    raise ToolError("msdis100.dll missing (toolchain bin/ and the prefix) - "
                    "re-pin the r3+ toolchain release")


def init_prefix(force: bool = False) -> None:
    """Boot the prefix and set PATH/INCLUDE/LIB in the wine registry so era
    tools find binaries/headers/libs, and TMP. DX6 comes FIRST in INCLUDE/LIB: VC5
    ships DirectX 3-era DDRAW.H/DPLAY.H which would shadow the DX6 SDK's
    (IID_IDirectPlay4A would not resolve)."""
    place = prefix()
    if force or not (place / "drive_c").is_dir():
        place.mkdir(parents=True, exist_ok=True)
        try:
            subprocess.run([require("wineboot"), "--init"], check=True)
        except subprocess.CalledProcessError as e:
            raise ToolError(f"wineboot --init failed (rc={e.returncode}) for "
                            f"prefix {place}") from e
        subprocess.run([require("wineserver"), "--wait"], check=False)
        _drives.clear()

    if not force and configured():
        ensure_link_deps()
        return
    wanted = _wanted_environment()
    vc_bin, include, lib = wanted["PATH"], wanted["INCLUDE"], wanted["LIB"]

    cur = _reg("query", _ENV_KEY, "/v", "PATH", capture=True)
    cur_path = next((line.split()[-1] for line in cur.stdout.splitlines()
                     if "REG_" in line), "")
    if not cur_path:
        _reg("add", _ENV_KEY, "/v", "PATH", "/t", "REG_EXPAND_SZ",
             "/d", f"{vc_bin};%SystemRoot%\\system32;%SystemRoot%", "/f")
    elif vc_bin not in cur_path:
        _reg("add", _ENV_KEY, "/v", "PATH", "/t", "REG_EXPAND_SZ",
             "/d", f"{vc_bin};{cur_path}", "/f")
    _reg("add", _ENV_KEY, "/v", "INCLUDE", "/t", "REG_SZ", "/d", include, "/f")
    _reg("add", _ENV_KEY, "/v", "LIB", "/t", "REG_SZ", "/d", lib, "/f")
    _reg("add", r"HKEY_CURRENT_USER\Environment", "/v", "TMP", "/t", "REG_SZ",
         "/d", TEMP, "/f")
    ensure_link_deps()


def verify_prefix() -> None:
    """Fail unless the registry INCLUDE exists and lists dx before msvc."""
    if configured():
        return
    got = _reg("query", _ENV_KEY, "/v", "INCLUDE", capture=True)
    val = "".join(line for line in got.stdout.splitlines() if "REG_" in line).lower()
    if "include" not in val:
        raise ToolError("wine registry INCLUDE unset - run init_prefix() "
                        "(a cold wineserver can fail the first winepath)")
    if "dx" not in val or val.find("dx") > val.find("msvc"):
        raise ToolError("wine registry INCLUDE does not put dx/Include before "
                        "msvc/include - run init_prefix(force=True)")


def main() -> int:
    import argparse
    import sys
    ap = argparse.ArgumentParser(prog="gruntz tool wine", description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--init", action="store_true", help="initialise the prefix")
    ap.add_argument("--force", action="store_true",
                    help="with --init: re-run wineboot even on a live prefix")
    ap.add_argument("--verify", action="store_true",
                    help="check the registry INCLUDE (dx before msvc)")
    ap.add_argument("--shutdown", action="store_true", help="kill the wineserver")
    a = ap.parse_args()
    if not (a.init or a.verify or a.shutdown):
        # Silently exiting 0 having done nothing read as "the prefix is fine".
        ap.print_help(sys.stderr)
        print("\n[wine] pick an action: --init, --verify or --shutdown",
              file=sys.stderr)
        return 2
    if a.force and not a.init:
        print("[wine] --force only applies to --init", file=sys.stderr)
        return 2
    try:
        if a.init:
            init_prefix(force=a.force)
        if a.verify:
            verify_prefix()
            print("prefix OK")
        if a.shutdown:
            shutdown_wineserver()
    except (ToolError, OSError) as e:
        print(f"[wine] {e}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
