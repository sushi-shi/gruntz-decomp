"""gruntz ripple - carry a change outward through the repository's branches.

    gruntz ripple [status] [--fetch] [--json]
    gruntz ripple export [--fetch] [--scratch DIR] [--push --yes-push]
    gruntz ripple merge ROLE [--fetch] [--scratch DIR] [--push --yes-push]

config/branches.toml names four roles and the branch that does each today:

    decomp --export--> source --merge--> engine --merge--> new-world

* export (decomp -> source): `gruntz clean` generates the source project from
  the decomp commit; its output becomes one more commit of the source branch,
  recording the decomp commit in `.gruntz-source-export` and as
  `Decomp-Commit:`. A fresh clone of that commit has to pass the edge's checks,
  or the branch is put back.
* merge (source -> engine -> new-world): the role's branch merges its
  upstream's tip in a checkout under the scratch directory and runs its checks.

`status` prints one line per role and one per edge. Exit 0 when every edge
between established roles is level, 1 when one is behind, 2 on an error. A
role marked `planned` is reported and never counted or acted on.

`export` and `merge` work under build/ripple/ (`--scratch DIR` moves that) and
exit 1 when they stop at a conflict or a failed check, 2 when they refuse.
Nothing is pushed unless `--push` and `--yes-push` are both given and
config/branches.toml lists the role's `remote_branch`; a push is a plain
fast-forward, never forced, and only after the checks passed in the same run.
"""
from __future__ import annotations

import argparse
import datetime
import json
import os
from dataclasses import dataclass, field
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import tomllib

CONFIG = "config/branches.toml"
KINDS = ("export", "merge")
MARKER = ".gruntz-source-export"
GENERATOR = "gruntz clean"
TRAILER = "Decomp-Commit"
SCRATCH = "build/ripple"
# Variables a check keeps. The rest (this shell's toolchain, Wine prefix and
# GRUNTZ_DIR) would make it test this checkout's environment, not the clone's.
CHECK_ENV = ("HOME", "USER", "LOGNAME", "LANG", "LC_ALL", "TERM", "TZ", "NIX_PATH",
             "NIX_REMOTE", "NIX_SSL_CERT_FILE", "SSL_CERT_FILE", "XDG_RUNTIME_DIR",
             "XDG_CACHE_HOME")


class RippleError(Exception):
    """A refusal or failure that stops the command before it acts (exit 2)."""


# ------------------------------------------------------------------ the graph

@dataclass(frozen=True)
class Check:
    name: str
    run: tuple[str, ...] = ()
    output: str | None = None
    generated: bool = False


@dataclass(frozen=True)
class Role:
    key: str
    branch: str
    remote_branch: str | None = None    # None: not on the remote, never pushed
    planned: bool = False
    owns: str = ""
    upstream: str | None = None
    edge: str | None = None
    checks: tuple[Check, ...] = ()
    today: str | None = None


@dataclass(frozen=True)
class Edge:
    up: Role
    down: Role

    @property
    def kind(self) -> str:
        return self.down.edge

    @property
    def checks(self) -> tuple[Check, ...]:
        return self.down.checks

    @property
    def planned(self) -> bool:
        return self.up.planned or self.down.planned

    @property
    def name(self) -> str:
        return f"{self.up.key} -> {self.down.key}"


@dataclass(frozen=True)
class Graph:
    remote: str
    roles: dict

    @property
    def edges(self) -> tuple[Edge, ...]:
        return tuple(Edge(self.roles[role.upstream], role) for role in self.roles.values()
                     if role.upstream)

    def edge_into(self, name: str) -> Edge:
        for edge in self.edges:
            if name in (edge.down.key, edge.down.branch):
                return edge
        if name in self.roles:
            raise RippleError(f"{name} has no upstream in {CONFIG}; nothing is carried to it")
        raise RippleError(f"no role {name!r} in {CONFIG} (roles: {', '.join(self.roles)})")

    def export_edge(self) -> Edge:
        edges = [edge for edge in self.edges if edge.kind == "export"]
        if len(edges) != 1:
            raise RippleError(f"{CONFIG} has {len(edges)} export edges; expected one")
        return edges[0]


def _checks(key: str, kind: str | None, entries) -> tuple[Check, ...]:
    checks = []
    for entry in entries:
        name = entry.get("name")
        run, generated = tuple(entry.get("run", ())), bool(entry.get("generated", False))
        if not name or bool(run) == generated:
            raise RippleError(f"{CONFIG}: a check of {key} needs a `name` and either `run` or "
                              "`generated = true`")
        if generated and (kind != "export" or "output" in entry):
            raise RippleError(f"{CONFIG}: check {name!r}: `generated` belongs to the export "
                              "edge and has no `output`")
        checks.append(Check(name, run, entry.get("output"), generated))
    return tuple(checks)


def load(text: str) -> Graph:
    try:
        data = tomllib.loads(text)
    except tomllib.TOMLDecodeError as exc:
        raise RippleError(f"{CONFIG}: {exc}") from exc
    roles = {}
    for key, entry in data.get("role", {}).items():
        if not entry.get("branch"):
            raise RippleError(f"{CONFIG}: role {key} needs `branch`")
        planned = bool(entry.get("planned", False))
        if planned and "remote_branch" in entry:
            raise RippleError(f"{CONFIG}: role {key} is planned, so it has no `remote_branch`")
        upstream, kind = entry.get("upstream"), entry.get("edge")
        if (upstream is None) != (kind is None):
            raise RippleError(f"{CONFIG}: role {key}: `upstream` and `edge` go together")
        if kind is not None and kind not in KINDS:
            raise RippleError(f"{CONFIG}: role {key} has edge {kind!r}; one of "
                              f"{', '.join(KINDS)}")
        if upstream is None and "check" in entry:
            raise RippleError(f"{CONFIG}: role {key} has checks but no edge")
        roles[key] = Role(key, entry["branch"], entry.get("remote_branch"), planned,
                          entry.get("owns", ""), upstream, kind,
                          _checks(key, kind, entry.get("check", [])), entry.get("today"))
    for role in roles.values():
        if role.upstream is not None and role.upstream not in roles:
            raise RippleError(f"{CONFIG}: role {role.key} names an unknown upstream "
                              f"{role.upstream!r}")
        seen, at = {role.key}, role
        while at.upstream is not None:
            at = roles[at.upstream]
            if at.key in seen:
                raise RippleError(f"{CONFIG}: the upstreams of {role.key} form a cycle")
            seen.add(at.key)
    branches = [role.branch for role in roles.values()]
    if len(set(branches)) != len(branches):
        raise RippleError(f"{CONFIG}: two roles share a branch")
    return Graph(data.get("remote", "origin"), roles)


def load_file(root: Path) -> Graph:
    path = root / CONFIG
    if not path.is_file():
        raise RippleError(f"{path} is missing")
    return load(path.read_text())


# ------------------------------------------------------------------ git

class Git:
    def __init__(self, root: Path):
        self.root = Path(root)

    def run(self, *argv: str, cwd: Path | None = None, check: bool = True,
            env: dict | None = None) -> subprocess.CompletedProcess:
        done = subprocess.run(("git", *argv), cwd=cwd or self.root, text=True,
                              capture_output=True,
                              env=None if env is None else {**os.environ, **env})
        if check and done.returncode:
            raise RippleError(f"git {' '.join(argv)} failed: "
                              f"{(done.stderr or done.stdout).strip()}")
        return done

    def out(self, *argv: str, cwd: Path | None = None, env: dict | None = None) -> str:
        return self.run(*argv, cwd=cwd, env=env).stdout.strip()

    def commit(self, ref: str) -> str | None:
        done = self.run("rev-parse", "--verify", "-q", f"{ref}^{{commit}}", check=False)
        return done.stdout.strip() or None

    def is_ancestor(self, ancestor: str, descendant: str) -> bool:
        return self.run("merge-base", "--is-ancestor", ancestor, descendant,
                        check=False).returncode == 0

    def merge_base(self, a: str, b: str) -> str | None:
        return self.run("merge-base", a, b, check=False).stdout.strip() or None

    def count(self, *revs: str) -> int:
        return int(self.out("rev-list", "--count", *revs))

    def current_branch(self) -> str | None:
        return self.run("symbolic-ref", "-q", "--short", "HEAD", check=False).stdout.strip() or None

    def dirty(self, cwd: Path | None = None) -> bool:
        return bool(self.out("status", "--porcelain", cwd=cwd))

    def checked_out(self, branch: str) -> Path | None:
        current = None
        for line in self.out("worktree", "list", "--porcelain").splitlines():
            if line.startswith("worktree "):
                current = Path(line.split(" ", 1)[1])
            elif line == f"branch refs/heads/{branch}":
                return current
        return None

    def git_dir(self, common: bool = False) -> Path:
        return Path(self.out("rev-parse", "--path-format=absolute",
                             "--git-common-dir" if common else "--absolute-git-dir"))


def short(commit: str | None) -> str:
    return commit[:9] if commit else "-"


def local_ref(role: Role) -> str:
    return f"refs/heads/{role.branch}"


def remote_ref(graph: Graph, role: Role) -> str:
    return f"refs/remotes/{graph.remote}/{role.remote_branch or role.branch}"


def fetch(git: Git, graph: Graph, roles) -> None:
    """Update the remote-tracking refs of the roles' branches the remote has."""
    names = sorted({role.remote_branch or role.branch for role in roles})
    listed = git.run("ls-remote", "--heads", graph.remote, *names, check=False)
    if listed.returncode:
        raise RippleError(f"git ls-remote {graph.remote} failed: {listed.stderr.strip()}")
    present = {line.split("\t", 1)[1].removeprefix("refs/heads/")
               for line in listed.stdout.splitlines() if "\t" in line}
    spec = [f"+refs/heads/{name}:refs/remotes/{graph.remote}/{name}" for name in names
            if name in present]
    if spec:
        git.run("fetch", "-q", graph.remote, *spec)


@dataclass(frozen=True)
class Tip:
    """A role's local and remote-tracking commits."""
    role: Role
    remote_name: str             # "<remote>/<branch>"
    local: str | None
    remote: str | None
    ahead: int = 0               # local commits the remote lacks
    behind: int = 0              # remote commits the local lacks
    today: str | None = None     # the commit of the role's `today` branch

    @property
    def commit(self) -> str | None:
        """The newer side when one contains the other; local when they diverged."""
        if self.local is None or self.remote is None:
            return self.local or self.remote
        return self.remote if self.ahead == 0 else self.local

    def relation(self) -> str:
        role, name = self.role, self.remote_name
        if self.local is None and self.remote is None:
            text = "does not exist" if role.planned else "MISSING: neither local nor " + name
            if role.today:
                text += (f" (today: {role.today} {short(self.today)})" if self.today
                         else f" (today: {role.today}, which does not exist here)")
            return f"planned; {text}" if role.planned else text
        if self.local is None:
            text = f"{name} only"
        elif self.remote is None:
            text = "local only"
        elif self.ahead == self.behind == 0:
            text = f"level with {name}"
        elif self.behind == 0:
            text = f"local {self.ahead} ahead of {name} (not pushed)"
        elif self.ahead == 0:
            text = f"local {self.behind} behind {name}"
        else:
            text = f"local and {name} diverged ({self.ahead} ahead, {self.behind} behind)"
        if self.remote is not None and role.remote_branch is None:
            text += f"; {CONFIG} lists no remote_branch for it"
        return f"planned; {text}" if role.planned else text


def tip(git: Git, graph: Graph, role: Role) -> Tip:
    name = f"{graph.remote}/{role.remote_branch or role.branch}"
    local, remote = git.commit(local_ref(role)), git.commit(remote_ref(graph, role))
    today = None
    if role.today:
        today = (git.commit(f"refs/heads/{role.today}")
                 or git.commit(f"refs/remotes/{graph.remote}/{role.today}"))
    if local and remote and local != remote:
        return Tip(role, name, local, remote, git.count(local, f"^{remote}"),
                   git.count(remote, f"^{local}"), today)
    return Tip(role, name, local, remote, today=today)


# ------------------------------------------------------------------ status

@dataclass
class EdgeStatus:
    edge: Edge
    state: str                   # level, behind, missing, planned
    summary: str
    data: dict = field(default_factory=dict)


def recorded_commit(git: Git, commit: str) -> str | None:
    """The decomp commit the generated tree at `commit` records, if it is one."""
    done = git.run("show", f"{commit}:{MARKER}", check=False)
    if done.returncode:
        return None
    try:
        data = json.loads(done.stdout)
    except json.JSONDecodeError:
        return None
    if not isinstance(data, dict) or data.get("generator") != GENERATOR or data.get("working_tree"):
        return None
    return data.get("commit") or None


def export_status(git: Git, edge: Edge, up: str, down: str) -> EdgeStatus:
    recorded = recorded_commit(git, down)
    data = {"source": down, "records": recorded, "decomp": up}
    name = f"{edge.down.key} {short(down)}"
    if recorded is None:
        return EdgeStatus(edge, "behind", f"{name} has no {MARKER} marker, so it records no "
                                          f"{edge.up.key} commit", data)
    if recorded == up:
        return EdgeStatus(edge, "level", f"{name} records {edge.up.key} {short(up)}, the tip",
                          data)
    if git.commit(recorded) and git.is_ancestor(recorded, up):
        data["behind"] = git.count(up, f"^{recorded}")
        return EdgeStatus(edge, "behind", f"{name} records {edge.up.key} {short(recorded)}; "
                                          f"{edge.up.key} {short(up)} has {data['behind']} "
                                          "commit(s) since", data)
    return EdgeStatus(edge, "behind", f"{name} records {short(recorded)}, which is not on "
                                      f"{edge.up.branch}", data)


def merge_status(git: Git, edge: Edge, up: str, down: str) -> EdgeStatus:
    data = {"upstream": up, "downstream": down}
    if git.is_ancestor(up, down):
        return EdgeStatus(edge, "level", f"{edge.down.key} {short(down)} contains "
                                         f"{edge.up.key} {short(up)}", data)
    data["missing"] = git.count(up, f"^{down}")
    if git.merge_base(up, down) is None:
        data["unrelated"] = True
        return EdgeStatus(edge, "behind", f"{edge.down.key} {short(down)} shares no history "
                                          f"with {edge.up.key}", data)
    return EdgeStatus(edge, "behind", f"{edge.down.key} {short(down)} lacks {edge.up.key} "
                                      f"{short(up)}: {data['missing']} {edge.up.key} commit(s) "
                                      "not merged", data)


STATUS = {"export": export_status, "merge": merge_status}


def collect(git: Git, graph: Graph) -> tuple[list, list]:
    tips = {key: tip(git, graph, role) for key, role in graph.roles.items()}
    edges = []
    for edge in graph.edges:
        up, down = tips[edge.up.key].commit, tips[edge.down.key].commit
        if up is None or down is None:
            absent = edge.up if up is None else edge.down
            result = EdgeStatus(edge, "missing", f"{absent.branch} does not exist yet")
        else:
            result = STATUS[edge.kind](git, edge, up, down)
        if edge.planned:
            result.state = "planned"
        edges.append(result)
    return list(tips.values()), edges


def render(tips: list, edges: list) -> list[str]:
    lines = ["roles"]
    key_width = max(len(t.role.key) for t in tips)
    width = max(len(t.role.branch) for t in tips)
    for t in tips:
        lines.append(f"  {t.role.key:<{key_width}}  {t.role.branch:<{width}}  "
                     f"{short(t.commit):<9}  {t.relation()}")
    lines += ["", "edges"]
    edge_width = max((len(s.edge.name) for s in edges), default=0)
    for result in edges:
        state = result.state.upper() if result.state in ("behind", "missing") else result.state
        lines.append(f"  {result.edge.name:<{edge_width}}  {result.edge.kind:<6}  {state:<7}  "
                     f"{result.summary}")
    return lines


def status_exit(edges: list) -> int:
    return 1 if any(s.state in ("behind", "missing") for s in edges) else 0


def status(git: Git, graph: Graph, *, fetch_first: bool, as_json: bool, out=print) -> int:
    if fetch_first:
        fetch(git, graph, graph.roles.values())
    tips, edges = collect(git, graph)
    rc = status_exit(edges)
    if as_json:
        out(json.dumps({
            "level": rc == 0,
            "roles": [{"role": t.role.key, "branch": t.role.branch,
                       "remote_branch": t.role.remote_branch, "planned": t.role.planned,
                       "owns": t.role.owns, "local": t.local, "remote": t.remote,
                       "ahead": t.ahead, "behind": t.behind, "relation": t.relation()}
                      for t in tips],
            "edges": [{"from": s.edge.up.key, "to": s.edge.down.key, "kind": s.edge.kind,
                       "state": s.state, "summary": s.summary, **s.data} for s in edges],
        }, indent=2))
    else:
        for line in render(tips, edges):
            out(line)
    return rc


# ------------------------------------------------------------------ checks

@dataclass(frozen=True)
class Generated:
    """One run of the exporter: its directory and the files it wrote."""
    tree: Path
    files: frozenset


@dataclass(frozen=True)
class CheckResult:
    check: Check
    state: str                  # passed, failed
    detail: str = ""


def check_environment() -> dict:
    env = {key: os.environ[key] for key in CHECK_ENV if key in os.environ}
    env["PATH"] = os.pathsep.join(entry for entry in os.environ.get("PATH", "").split(os.pathsep)
                                  if entry and not entry.startswith("/nix/store/"))
    return env


def check_generated(git: Git, tree: Path, generated: Generated) -> str:
    """Why the checkout `tree` is not the exporter's output, or ''."""
    tracked = {name for name in git.out("ls-files", "-z", cwd=tree).split("\0") if name}
    extra, lost = sorted(tracked - generated.files), sorted(generated.files - tracked)
    if extra:
        return f"{len(extra)} file(s) the exporter did not write: {', '.join(extra[:5])}"
    if lost:
        return f"{len(lost)} generated file(s) are not in the checkout: {', '.join(lost[:5])}"
    changed = sorted(name for name in tracked
                     if (tree / name).read_bytes() != (generated.tree / name).read_bytes())
    if changed:
        return f"{len(changed)} file(s) differ from the exporter's: {', '.join(changed[:5])}"
    return ""


def run_check(check: Check, tree: Path, log, generated: Generated | None = None) -> CheckResult:
    """Run one check in `tree` as a fresh shell would, streaming its output."""
    if check.generated:
        if generated is None:
            return CheckResult(check, "failed", "no exporter output to compare with")
        problem = check_generated(Git(tree), tree, generated)
        return CheckResult(check, "failed" if problem else "passed",
                           problem or f"{len(generated.files)} files")
    log(f"$ {' '.join(check.run)}  (in {tree})")
    with subprocess.Popen(check.run, cwd=tree, env=check_environment(), text=True,
                          errors="replace", stdout=subprocess.PIPE,
                          stderr=subprocess.STDOUT) as process:
        for line in process.stdout:
            log.raw(line)
        rc = process.wait()
    if rc:
        return CheckResult(check, "failed", f"exited {rc}")
    if check.output and not (tree / check.output).is_file():
        return CheckResult(check, "failed", f"wrote no {check.output}")
    return CheckResult(check, "passed", check.output or "")


def run_checks(edge: Edge, tree: Path, log, runner, generated: Generated | None = None) -> bool:
    if not edge.checks:
        log(f"{CONFIG} lists no check for {edge.name}")
    passed = True
    for check in edge.checks:
        result = runner(check, tree, log, generated)
        log(f"check {check.name}: {result.state}"
            + (f" ({result.detail})" if result.detail else ""))
        passed = passed and result.state == "passed"
    return passed


# ------------------------------------------------------------------ reporting

def _say(line: str) -> None:
    print(line, flush=True)     # before any child's output


class Log:
    """Lines to the terminal and, once a run has a log file, to it."""

    def __init__(self, out=_say):
        self.out, self.stream = out, None

    def to(self, path: Path) -> None:
        self.close()
        path.parent.mkdir(parents=True, exist_ok=True)
        self.stream = path.open("a", buffering=1)

    def __call__(self, message: str) -> None:
        self.out(f"[ripple] {message}")
        if self.stream:
            self.stream.write(f"{datetime.datetime.now():%H:%M:%S} [ripple] {message}\n")

    def raw(self, line: str) -> None:
        sys.stdout.write(line)
        sys.stdout.flush()
        if self.stream:
            self.stream.write(line)

    def close(self) -> None:
        if self.stream:
            self.stream.close()
            self.stream = None


def _stamp() -> str:
    return datetime.datetime.now().strftime("%Y%m%d-%H%M%S")


def _fresh(scratch: Path, name: str) -> Path:
    """A path under `scratch` that neither a run nor its log uses yet."""
    stamp, count = _stamp(), 1
    path = scratch / f"{name}-{stamp}"
    while path.exists() or path.with_name(path.name + ".log").exists():
        count += 1
        path = scratch / f"{name}-{stamp}-{count}"
    return path


# ------------------------------------------------------------------ pushing

def require_push_allowed(graph: Graph, role: Role, push: bool, yes_push: bool) -> None:
    """Refuse a push the configuration or the command line does not allow."""
    if not push:
        if yes_push:
            raise RippleError("--yes-push only confirms --push; give both or neither")
        return
    if role.remote_branch is None:
        raise RippleError(f"refusing to push {role.key}: {CONFIG} lists no remote_branch for "
                          f"it, so {role.branch} is not on {graph.remote}. Creating a remote "
                          "branch is the owner's step")
    if not yes_push:
        raise RippleError(f"refusing to push {role.branch} to {graph.remote} without "
                          "--yes-push")


def require_published(git: Git, graph: Graph, role: Role, commit: str) -> None:
    remote = git.commit(remote_ref(graph, role))
    if role.remote_branch is None or remote is None or not git.is_ancestor(commit, remote):
        raise RippleError(f"refusing to push: {role.branch} {short(commit)} is not on "
                          f"{graph.remote} yet. Push {role.branch} first (one edge at a time)")


def push_fast_forward(git: Git, graph: Graph, role: Role, log) -> None:
    """Push the role's local branch to its remote branch, only as a fast-forward."""
    fetch(git, graph, [role])
    local, remote = git.commit(local_ref(role)), git.commit(remote_ref(graph, role))
    if local is None:
        raise RippleError(f"no local {role.branch} to push")
    if remote == local:
        log(f"{graph.remote}/{role.remote_branch} is already {short(local)}")
        return
    if remote and not git.is_ancestor(remote, local):
        raise RippleError(f"refusing to push {role.branch}: {graph.remote}'s {short(remote)} "
                          f"is not an ancestor of {short(local)} (not a fast-forward)")
    git.run("push", "-q", graph.remote, f"{local_ref(role)}:refs/heads/{role.remote_branch}")
    log(f"pushed {role.branch} {short(remote)}..{short(local)} to "
        f"{graph.remote}/{role.remote_branch}")


# ------------------------------------------------------------------ export

def generate_tree(root: Path, commit: str, out: Path) -> Generated:
    """Run the exporter (`gruntz clean`) on `commit` into `out`."""
    from gruntz import clean
    try:
        commit, inputs = clean.snapshot(root, commit)
        files = clean.generate(inputs)
        clean.write_output(root, out, files, commit)
    except (OSError, ValueError, KeyError, subprocess.CalledProcessError) as error:
        raise RippleError(f"gruntz clean: {error}") from error
    return Generated(out, frozenset(files) | {clean.MARKER})


def commit_generated(git: Git, generated: Generated, parent: str | None, message: str) -> str:
    """A commit whose tree is exactly the generated files, on top of `parent`.
    Returns `parent` when its tree is already that one."""
    with tempfile.TemporaryDirectory(prefix="gruntz-ripple-") as temp:
        env = {"GIT_DIR": str(git.git_dir()), "GIT_WORK_TREE": str(generated.tree),
               "GIT_INDEX_FILE": str(Path(temp) / "index")}
        # --force: the user's own ignore rules must not drop a generated file.
        git.run("-c", "core.autocrlf=false", "add", "--all", "--force", ".",
                cwd=generated.tree, env=env)
        staged = {name for name in git.out("ls-files", "-z", cwd=generated.tree,
                                           env=env).split("\0") if name}
        if staged != generated.files:
            odd = sorted(staged ^ generated.files)
            raise RippleError(f"{generated.tree} is not what the exporter listed: "
                              f"{', '.join(odd[:5])}")
        tree = git.out("write-tree", cwd=generated.tree, env=env)
    if parent and git.out("rev-parse", f"{parent}^{{tree}}") == tree:
        return parent
    return git.out("commit-tree", tree, *(("-p", parent) if parent else ()), "-m", message)


def catch_up(git: Git, graph: Graph, role: Role, log) -> str | None:
    """The local branch of `role`, first moved to the remote's when it is missing
    or behind, so a generated commit always lands on the published ones."""
    holder = git.checked_out(role.branch)
    if holder is not None:
        raise RippleError(f"{role.branch} is checked out at {holder}; it only takes generated "
                          "commits, so switch that checkout to another branch first")
    local = git.commit(local_ref(role))
    remote = git.commit(remote_ref(graph, role)) if role.remote_branch else None
    if remote is None or local == remote or (local and git.is_ancestor(remote, local)):
        return local
    if local and not git.is_ancestor(local, remote):
        raise RippleError(f"local {role.branch} {short(local)} and {graph.remote}'s "
                          f"{short(remote)} diverged; the export would not be a fast-forward")
    git.run("update-ref", local_ref(role), remote, local or "")
    log(f"local {role.branch} is {graph.remote}'s {short(remote)} (was {short(local)})")
    return remote


def put_back(git: Git, role: Role, original: str | None, log) -> None:
    now = git.commit(local_ref(role))
    if now == original:
        return
    if original:
        git.run("update-ref", local_ref(role), original, now or "")
    else:
        git.run("update-ref", "-d", local_ref(role), now)
    log(f"put {role.branch} back at {short(original)}"
        + ("" if original else " (it did not exist)"))


def export(root: Path, graph: Graph, *, push: bool = False, yes_push: bool = False,
           fetch_first: bool = False, scratch: Path | None = None, log,
           generate=generate_tree, runner=run_check) -> int:
    edge = graph.export_edge()
    up, down = edge.up, edge.down
    git = Git(root)
    require_push_allowed(graph, down, push, yes_push)
    current = git.current_branch()
    if current != up.branch:
        raise RippleError(f"export runs in a checkout of {up.branch} (the {up.key} role); this "
                          f"one is on {current or 'a detached HEAD'}")
    if git.dirty():
        raise RippleError("refusing to export from a dirty checkout: commit or remove the "
                          "changes and untracked files first")
    head = git.commit("HEAD")
    if push or fetch_first:
        fetch(git, graph, [up, down])
    if push:
        require_published(git, graph, up, head)
    original = git.commit(local_ref(down))
    before = catch_up(git, graph, down, log)
    run_dir = _fresh(scratch or root / SCRATCH, "export")
    log_file = run_dir.with_name(run_dir.name + ".log")
    log.to(log_file)
    try:
        log(f"generating {run_dir / 'tree'} from {up.key} {short(head)} (gruntz clean)")
        generated = generate(root, head, run_dir / "tree")
        after = commit_generated(git, generated, before, (
            f"source: export of {up.key} {short(head)}\n\n"
            f"Generated by `gruntz ripple export` from {up.branch}. Do not edit this branch "
            f"by hand.\n\n{TRAILER}: {head}"))
        git.run("update-ref", local_ref(down), after, before or "")
        if recorded_commit(git, after) != head:
            raise RippleError(f"{down.branch} {short(after)} does not record {short(head)}")
        log(f"{down.branch} is {short(after)}"
            + (" (unchanged)" if after == before else
               f" (on top of {short(before)})" if before else " (a new branch without parents)"))
        clone = run_dir / "clone"
        git.run("clone", "-q", "--depth", "1", "--single-branch", "--branch", down.branch,
                f"file://{git.git_dir(common=True)}", str(clone))
        passed = run_checks(edge, clone, log, runner, generated)
    except BaseException:
        put_back(git, down, original, log)
        raise
    if not passed:
        put_back(git, down, original, log)
        log(f"FAILED: the export of {up.key} {short(head)} did not pass its checks; the "
            f"rejected commit {short(after)} is checked out in {clone}, log {log_file}")
        return 1
    shutil.rmtree(run_dir)
    log(f"{down.branch} {short(after)} passed its checks (export of {up.key} {short(head)})")
    if push:
        push_fast_forward(git, graph, down, log)
    else:
        log("local only; nothing was pushed")
    return 0


# ------------------------------------------------------------------ merge

def operation_in_progress(git: Git, tree: Path) -> str | None:
    for name, what in (("MERGE_HEAD", "a merge"), ("CHERRY_PICK_HEAD", "a cherry-pick"),
                       ("rebase-merge", "a rebase"), ("rebase-apply", "a rebase or am")):
        if Path(git.out("rev-parse", "--path-format=absolute", "--git-path", name,
                        cwd=tree)).exists():
            return what
    return None


def downstream_checkout(git: Git, graph: Graph, role: Role, upstream: str, path: Path,
                        log) -> Path:
    """`path`, a worktree with the role's local branch checked out and not behind
    the remote: created (and the local branch from the remote's when missing),
    or reused when an earlier run left it there clean. Every refusal comes
    before the worktree is made."""
    holder = git.checked_out(role.branch)
    if holder is not None and holder.resolve() != path.resolve():
        raise RippleError(f"{role.branch} is checked out at {holder}; switch that checkout to "
                          "another branch first")
    local = git.commit(local_ref(role))
    remote = git.commit(remote_ref(graph, role)) if role.remote_branch else None
    if local is None and remote is None:
        raise RippleError(f"{role.branch} exists neither locally nor on {graph.remote}")
    behind = bool(local and remote) and not git.is_ancestor(remote, local)
    if behind and not git.is_ancestor(local, remote):
        raise RippleError(f"local {role.branch} {short(local)} and {graph.remote}'s "
                          f"{short(remote)} diverged; reconcile them first")
    if upstream and git.merge_base(upstream, local or remote) is None:
        raise RippleError(f"{role.branch} {short(local or remote)} shares no history with its "
                          "upstream; it has to be started from the upstream's branch once, by "
                          "hand, before it can merge it")
    if holder is not None:
        busy = operation_in_progress(git, path)
        if busy:
            raise RippleError(f"{path} is in the middle of {busy}: finish or abort it there, "
                              "then run this again")
        if git.dirty(path):
            raise RippleError(f"{path} has uncommitted changes: commit or discard them there")
        log(f"reusing {path}")
    else:
        if path.exists():
            raise RippleError(f"{path} exists but is not a worktree of {role.branch}; remove it")
        path.parent.mkdir(parents=True, exist_ok=True)
        if local is None:
            git.run("worktree", "add", "-q", "-b", role.branch, str(path), remote)
            log(f"created local {role.branch} from {graph.remote} at {short(remote)}")
        else:
            git.run("worktree", "add", "-q", str(path), role.branch)
        log(f"checked out {role.branch} in {path}")
    if behind:
        git.run("merge", "-q", "--ff-only", remote, cwd=path)
        log(f"fast-forwarded local {role.branch} to {graph.remote}'s {short(remote)}")
    return path


def conflicted(git: Git, tree: Path) -> list[str]:
    return git.out("diff", "--name-only", "--diff-filter=U", cwd=tree).splitlines()


def explain_planned(graph: Graph, edge: Edge) -> str:
    """What a planned edge lacks before `merge` can act on it."""
    lines = [f"{edge.name} is planned in {CONFIG}; nothing was touched. Missing:"]
    for role in (edge.up, edge.down):
        if not role.planned:
            continue
        lines.append(f"  the {role.key} role: no established branch {role.branch}"
                     + (f" (its work is on {role.today} today)" if role.today else ""))
    lines.append(f"To establish a role, create its branch from its upstream's tip (or rename "
                 f"the branch that holds its work), then remove `planned = true` from its "
                 f"entry in {CONFIG}. Which branches get which names is the owner's decision")
    return "\n".join(lines)


def merge(root: Path, graph: Graph, name: str, *, push: bool = False, yes_push: bool = False,
          fetch_first: bool = False, scratch: Path | None = None, log,
          runner=run_check) -> int:
    edge = graph.edge_into(name)
    up, down = edge.up, edge.down
    if edge.kind != "merge":
        raise RippleError(f"{down.key} takes its work by {edge.kind}, not merge "
                          f"(`gruntz ripple {edge.kind}`); it never takes a hand-made commit")
    if edge.planned:
        raise RippleError(explain_planned(graph, edge))
    git = Git(root)
    require_push_allowed(graph, down, push, yes_push)
    if git.dirty():
        raise RippleError("refusing to run in a dirty checkout: commit or remove the changes "
                          "and untracked files first")
    if push or fetch_first:
        fetch(git, graph, [up, down])
    upstream = tip(git, graph, up).commit
    if upstream is None:
        raise RippleError(f"{up.branch} exists neither locally nor on {graph.remote}")
    if push:
        require_published(git, graph, up, upstream)
    scratch = scratch or root / SCRATCH
    path = scratch / f"merge-{down.key}"
    tree = downstream_checkout(git, graph, down, upstream, path, log)
    run = _fresh(scratch, f"merge-{down.key}")
    log.to(run.with_name(run.name + ".log"))
    head = git.commit(local_ref(down))
    if git.is_ancestor(upstream, head):
        log(f"{down.branch} {short(head)} already contains {up.branch} {short(upstream)}")
    else:
        recorded = recorded_commit(git, upstream)
        message = (f"Merge {up.branch} {short(upstream)} into {down.branch}"
                   + (f"\n\nThe export of decomp {short(recorded)}." if recorded else ""))
        done = git.run("merge", "--no-ff", "--no-commit", "-m", message, upstream, cwd=tree,
                       check=False)
        files = conflicted(git, tree)
        if done.returncode and not files:
            raise RippleError(f"git merge failed in {tree}: "
                              f"{(done.stderr or done.stdout).strip()}")
        if files:
            log(f"STOPPED: merging {up.branch} {short(upstream)} into {down.branch} conflicts "
                f"in {len(files)} file(s):")
            for conflict in files:
                log(f"  {conflict}")
            log(f"resolve them in {tree} and `git commit` there, then run "
                f"`gruntz ripple merge {down.key}` again for the checks")
            return 1
        git.run("commit", "-q", "--no-edit", "--cleanup=strip", cwd=tree)
        head = git.commit(local_ref(down))
        log(f"merged {up.branch} {short(upstream)} into {down.branch}: {short(head)}")
    if not run_checks(edge, tree, log, runner):
        log(f"FAILED: {down.branch} {short(head)} did not pass its checks; it is local, "
            f"checked out in {tree}")
        return 1
    git.run("worktree", "remove", str(tree))
    log(f"removed {tree}")
    if push:
        push_fast_forward(git, graph, down, log)
    else:
        log(f"local {down.branch} is {short(head)}; nothing was pushed")
    return 0


# ------------------------------------------------------------------ entry

def main(argv=None, root: Path | None = None) -> int:
    argv = list(sys.argv[1:] if argv is None else argv)
    if not argv or argv[0].startswith("-") and argv[0] not in ("-h", "--help"):
        argv.insert(0, "status")
    parser = argparse.ArgumentParser(prog="gruntz ripple", description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = parser.add_subparsers(dest="command", required=True)
    p = sub.add_parser("status", help="what each downstream role lacks (exit 1 when behind)")
    p.add_argument("--fetch", action="store_true", help="fetch the roles' branches first")
    p.add_argument("--json", action="store_true")
    for name, text in (("export", "generate source from this decomp checkout and check it"),
                       ("merge", "merge the upstream role's tip into ROLE and check it")):
        p = sub.add_parser(name, help=text)
        if name == "merge":
            p.add_argument("role", help="engine to merge source, new-world to merge engine")
        p.add_argument("--fetch", action="store_true", help="fetch the edge's branches first")
        p.add_argument("--scratch", type=Path, metavar="DIR",
                       help=f"work here instead of {SCRATCH}/")
        p.add_argument("--push", action="store_true",
                       help="push the result (fast-forward only); needs --yes-push")
        p.add_argument("--yes-push", action="store_true", help="confirm --push")
    args = parser.parse_args(argv)
    if root is None:
        from gruntz.core.paths import REPO
        root = REPO
    root = Path(root).resolve()
    log = Log()
    try:
        graph = load_file(root)
        if args.command == "status":
            return status(Git(root), graph, fetch_first=args.fetch, as_json=args.json)
        options = dict(push=args.push, yes_push=args.yes_push, fetch_first=args.fetch,
                       scratch=args.scratch.absolute() if args.scratch else None, log=log)
        if args.command == "export":
            return export(root, graph, **options)
        return merge(root, graph, args.role, **options)
    except RippleError as exc:
        print(f"[ripple] ERROR: {exc}", file=sys.stderr)
        return 2
    finally:
        log.close()
