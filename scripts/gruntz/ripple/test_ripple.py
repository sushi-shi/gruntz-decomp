"""`gruntz ripple` on temporary repositories: a work repository whose `origin`
is a local bare one. The exporter and the checks are stubs, so nothing
compiles and nothing reaches the network."""

import datetime
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from unittest import mock

from gruntz import ripple
from gruntz.ripple import CheckResult, Generated, Log, RippleError

GRAPH = """
remote = "origin"

[role.decomp]
branch = "main"
remote_branch = "main"

[role.source]
branch = "source"
SOURCE_REMOTE
upstream = "decomp"
edge = "export"
first_export = "fresh"
[[role.source.check]]
name = "only generated files"
generated = true
[[role.source.check]]
name = "builds"
run = ["build"]

[role.monolith]
branch = "monolith"
MONOLITH_STATE
upstream = "source"
edge = "merge"
[[role.monolith.check]]
name = "builds"
run = ["build"]
"""
PLANNED = 'planned = true\npaused = true\nholds = "the port"\nremote_branch = "monolith"'


def graph(source_remote=False, monolith=PLANNED, first="fresh"):
    text = GRAPH.replace("SOURCE_REMOTE", 'remote_branch = "source"' if source_remote else "")
    text = text.replace('first_export = "fresh"', f'first_export = "{first}"' if first else "")
    return ripple.load(text.replace("MONOLITH_STATE", monolith))


def fake_export(root, commit, out):
    """What the exporter does, on a one-file game."""
    out.mkdir(parents=True)
    (out / "src").mkdir()
    (out / "src/game.cpp").write_bytes(subprocess.check_output(
        ["git", "-C", str(root), "show", f"{commit}:game.cpp"]))
    (out / "game.obj").write_text("not ignored\n")
    (out / ripple.MARKER).write_text(json.dumps(
        {"generator": ripple.GENERATOR, "commit": commit, "working_tree": False}) + "\n")
    return Generated(out, frozenset({"src/game.cpp", "game.obj", ripple.MARKER}))


def passing(check, tree, log, generated=None):
    if check.generated:
        return ripple.run_check(check, tree, log, generated)
    return CheckResult(check, "passed")


def failing(check, tree, log, generated=None):
    return CheckResult(check, "passed" if check.generated else "failed", "stub")


class RepoCase(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        env = mock.patch.dict(os.environ, {
            "GIT_CONFIG_GLOBAL": os.devnull, "GIT_CONFIG_SYSTEM": os.devnull,
            "GIT_AUTHOR_NAME": "Ripple Test", "GIT_AUTHOR_EMAIL": "test@example.invalid",
            "GIT_COMMITTER_NAME": "Ripple Test", "GIT_COMMITTER_EMAIL": "test@example.invalid"})
        env.start()
        self.addCleanup(env.stop)
        self.top = Path(temp.name).resolve()
        self.origin = self.top / "origin.git"
        self.root = self.top / "work"
        self.scratch = self.top / "scratch"
        subprocess.check_call(["git", "init", "-q", "--bare", "-b", "main", str(self.origin)])
        subprocess.check_call(["git", "init", "-q", "-b", "main", str(self.root)])
        self.git("remote", "add", "origin", str(self.origin))
        self.lines = []
        self.log = Log(out=self.lines.append)
        self.addCleanup(self.log.close)
        self.decomp("first")

    def git(self, *argv, cwd=None):
        return subprocess.run(["git", *argv], cwd=cwd or self.root, text=True, check=True,
                              capture_output=True).stdout.strip()

    def ref(self, name, cwd=None):
        done = subprocess.run(["git", "rev-parse", "--verify", "-q", name], text=True,
                              cwd=cwd or self.root, capture_output=True)
        return done.stdout.strip() or None

    def decomp(self, text):
        """One more commit of the reconstruction."""
        (self.root / "game.cpp").write_text(f"RVA(1, 2) {text}\n")
        self.git("add", "game.cpp")
        self.git("commit", "-q", "-m", text)
        return self.ref("HEAD")

    def hand_made(self):
        """A source branch no export made, and two branches of work on it: the
        commits of source and of monolith."""
        tree = self.git("rev-parse", "HEAD^{tree}")
        snapshot = self.git("commit-tree", "-m", "hand-made", tree)
        self.git("update-ref", "refs/heads/source", snapshot)
        for name in ("monolith", "topic"):
            self.git("update-ref", f"refs/heads/{name}",
                     self.git("commit-tree", "-p", snapshot, "-m", name, tree))
        return snapshot, self.ref("monolith")

    def refs(self):
        return dict(line.split(" ") for line in self.git(
            "for-each-ref", "--format=%(refname) %(objectname)").splitlines())

    def publish(self, *branches):
        self.git("push", "-q", "origin", *branches)
        self.git("fetch", "-q", "origin")

    def export(self, graph_=None, runner=passing, generate=fake_export, **options):
        return ripple.export(self.root, graph_ or graph(), scratch=self.scratch, log=self.log,
                             generate=generate, runner=runner, **options)

    def merge(self, name, graph_, runner=passing, **options):
        return ripple.merge(self.root, graph_, name, scratch=self.scratch, log=self.log,
                            runner=runner, **options)

    def status(self, graph_):
        lines = []
        rc = ripple.status(ripple.Git(self.root), graph_, fetch_first=False, as_json=True,
                           out=lines.append)
        return rc, json.loads("\n".join(lines))


class Configuration(unittest.TestCase):
    def test_the_repository_configuration(self):
        loaded = ripple.load_file(Path(__file__).resolve().parents[3])
        self.assertEqual(list(loaded.roles), ["decomp", "source", "monolith"])
        self.assertEqual([(edge.name, edge.kind) for edge in loaded.edges],
                         [("decomp -> source", "export"), ("source -> monolith", "merge")])
        port = loaded.roles["monolith"]
        self.assertEqual((port.branch, port.remote_branch, port.planned, port.paused),
                         ("monolith", "monolith", True, True))
        self.assertTrue(all(edge.checks for edge in loaded.edges))
        self.assertTrue(all(role.owns for role in loaded.roles.values()))
        self.assertEqual(loaded.roles["source"].first_export, "fresh")
        self.assertEqual([check.candidate for check in loaded.roles["source"].checks],
                         [False, False, True])

    def test_rejected_configurations(self):
        base = '[role.a]\nbranch = "a"\n'
        for text in ('[role.a]\n',
                     base + 'holds = "work"\n', base + 'paused = true\n',
                     base + 'upstream = "b"\nedge = "merge"\n',
                     base + '[role.b]\nbranch = "b"\nupstream = "a"\n',
                     base + '[role.b]\nbranch = "b"\nupstream = "a"\nedge = "mirror"\n',
                     base + '[role.b]\nbranch = "a"\n',
                     base + '[[role.a.check]]\nname = "x"\nrun = ["x"]\n',
                     base + 'upstream = "a"\nedge = "merge"\n',
                     base + '[role.b]\nbranch = "b"\nupstream = "a"\nedge = "merge"\n'
                            '[[role.b.check]]\nname = "x"\ngenerated = true\n',
                     base + '[role.b]\nbranch = "b"\nupstream = "a"\nedge = "export"\n'
                            '[[role.b.check]]\nname = "x"\n',
                     base + '[role.b]\nbranch = "b"\nupstream = "a"\nedge = "export"\n'
                            'first_export = "somehow"\n',
                     base + '[role.b]\nbranch = "b"\nupstream = "a"\nedge = "merge"\n'
                            'first_export = "fresh"\n',
                     base + '[role.b]\nbranch = "b"\nupstream = "a"\nedge = "export"\n'
                            '[[role.b.check]]\nname = "x"\ncandidate = true\noutput = "x"\n',
                     base + '[role.b]\nbranch = "b"\nupstream = "a"\nedge = "merge"\n'
                            '[[role.b.check]]\nname = "x"\ncandidate = true\n'):
            with self.subTest(text=text), self.assertRaises(RippleError):
                ripple.load(text)


class Status(RepoCase):
    def test_export_edge_counts_the_decomp_commits_since(self):
        rc, report = self.status(graph())
        self.assertEqual((rc, report["edges"][0]["state"]), (1, "missing"))
        self.assertEqual(self.export(), 0)
        rc, report = self.status(graph())
        self.assertEqual((rc, report["level"], report["edges"][0]["state"]), (0, True, "level"))
        for text in ("second", "third", "fourth"):
            head = self.decomp(text)
        rc, report = self.status(graph())
        edge = report["edges"][0]
        self.assertEqual((rc, edge["state"], edge["behind"], edge["decomp"]),
                         (1, "behind", 3, head))
        self.assertIn("3 commit(s) since", edge["summary"])

    def test_a_source_branch_that_is_no_export_is_behind(self):
        self.hand_made()
        rc, report = self.status(graph())
        edge = report["edges"][0]
        self.assertEqual((rc, edge["state"], edge["records"], edge["generated"]),
                         (1, "behind", None, False))
        self.assertIn("gruntz ripple export --fresh", edge["summary"])
        for first, text in (("append", "goes on top of it"), (None, "does not say")):
            _rc, report = self.status(graph(first=first))
            self.assertIn(text, report["edges"][0]["summary"])

    def test_a_commit_made_by_hand_on_an_export_is_said_so(self):
        self.export()
        self.git("rm", "-q", "-r", "--cached", ".")
        tree = self.git("write-tree")
        self.git("reset", "-q", "--hard")
        self.git("update-ref", "refs/heads/source",
                 self.git("commit-tree", "-p", "source", "-m", "by hand", tree))
        _rc, report = self.status(graph())
        self.assertEqual((report["edges"][0]["state"], report["edges"][0]["generated"]),
                         ("behind", True))
        self.assertIn("made by hand", report["edges"][0]["summary"])

    def test_work_that_descends_from_the_pre_export_snapshot_is_said_so(self):
        snapshot, port = self.hand_made()
        self.publish("monolith")
        said = ("planned; level with origin/monolith; holds the port; descends from the "
                f"pre-export source snapshot {snapshot[:9]}; carrying it onto the generated "
                "history is an owner decision; paused")
        for when in ("before the first export", "after it"):
            with self.subTest(when=when):
                _rc, report = self.status(graph())
                role = report["roles"][2]
                self.assertEqual((role["snapshot"], role["relation"]), (snapshot, said))
                self.assertEqual([report["roles"][at]["snapshot"] for at in range(2)], [None] * 2)
            if when.startswith("before"):
                self.assertEqual(self.export(fresh=True), 0)
        # On the generated history there is nothing left to say.
        self.git("branch", "-f", "monolith", "source")
        _rc, report = self.status(graph())
        self.assertIsNone(report["roles"][2]["snapshot"])
        self.assertNotIn("descends", report["roles"][2]["relation"])
        self.assertEqual(self.ref("refs/heads/topic^"), snapshot)

    def test_merge_edge_counts_the_upstream_commits_not_merged(self):
        established = graph(monolith="")
        self.export()
        self.git("branch", "monolith", "source")
        rc, report = self.status(established)
        self.assertEqual((rc, report["edges"][1]["state"]), (0, "level"))
        self.decomp("second")
        self.export()
        self.decomp("third")
        self.export()
        rc, report = self.status(established)
        self.assertEqual((rc, report["edges"][1]["state"], report["edges"][1]["missing"]),
                         (1, "behind", 2))
        self.git("branch", "-f", "monolith", "main")
        rc, report = self.status(established)
        self.assertTrue(report["edges"][1]["unrelated"])

    def test_planned_roles_are_reported_and_never_fail(self):
        self.export()
        rc, report = self.status(graph())
        self.assertEqual(rc, 0)
        self.assertEqual([edge["state"] for edge in report["edges"]], ["level", "planned"])
        self.assertEqual(report["roles"][2]["relation"], "planned; does not exist")
        # A planned branch that exists and is behind is still only reported.
        self.git("branch", "monolith", "source")
        self.decomp("second")
        self.export()
        rc, report = self.status(graph())
        self.assertEqual((rc, report["edges"][1]["state"], report["edges"][1]["missing"]),
                         (0, "planned", 1))
        self.assertEqual(report["roles"][2]["relation"],
                         "planned; local only; holds the port; paused")

    def test_local_and_remote_tips(self):
        self.publish("main")
        git, roles = ripple.Git(self.root), graph().roles
        self.assertEqual(ripple.tip(git, graph(), roles["decomp"]).relation(),
                         "level with origin/main")
        pushed = self.ref("HEAD")
        self.decomp("second")
        local = self.decomp("third")
        tip = ripple.tip(git, graph(), roles["decomp"])
        self.assertEqual((tip.ahead, tip.behind, tip.commit), (2, 0, local))
        self.assertEqual(tip.relation(), "local 2 ahead of origin/main (not pushed)")
        self.git("update-ref", "refs/remotes/origin/main", local)
        self.git("update-ref", "refs/heads/main", pushed)
        tip = ripple.tip(git, graph(), roles["decomp"])
        self.assertEqual((tip.ahead, tip.behind, tip.commit), (0, 2, local))
        # A branch on the remote that the configuration does not list is said so.
        self.git("update-ref", "refs/remotes/origin/source", pushed)
        self.assertIn("lists no remote_branch", ripple.tip(git, graph(), roles["source"]).relation())

    def test_text_report(self):
        self.export()
        lines = []
        rc = ripple.status(ripple.Git(self.root), graph(), fetch_first=False, as_json=False,
                           out=lines.append)
        self.assertEqual(rc, 0)
        self.assertEqual(lines[0], "roles")
        self.assertTrue(any(line.split()[:4] == ["decomp", "->", "source", "export"]
                            and "level" in line for line in lines))


class Export(RepoCase):
    def test_first_export_is_a_commit_without_parents(self):
        head = self.ref("HEAD")
        self.assertEqual(self.export(), 0)
        source = self.ref("source")
        self.assertEqual(self.git("rev-list", "--count", "source"), "1")
        self.assertIsNone(ripple.Git(self.root).merge_base(source, head))
        self.assertEqual(sorted(self.git("ls-tree", "-r", "--name-only", "source").splitlines()),
                         sorted([ripple.MARKER, "game.obj", "src/game.cpp"]))
        self.assertEqual(json.loads(self.git("show", f"source:{ripple.MARKER}"))["commit"], head)
        self.assertEqual(self.git("log", "-1", "--format=%(trailers:key=Decomp-Commit,valueonly)",
                                  "source"), head)
        self.assertEqual(self.git("symbolic-ref", "--short", "HEAD"), "main")
        self.assertEqual(self.git("status", "--porcelain"), "")
        self.assertEqual([path.name for path in self.scratch.iterdir() if path.is_dir()], [])
        self.assertIsNone(self.ref("refs/remotes/origin/source"))

    def test_later_exports_add_one_commit_each(self):
        self.export()
        first = self.ref("source")
        self.assertEqual(self.export(), 0)
        self.assertEqual(self.ref("source"), first)
        head = self.decomp("second")
        self.assertEqual(self.export(), 0)
        self.assertEqual(self.git("rev-list", "--parents", "-1", "source").split()[1:], [first])
        self.assertEqual(self.git("show", "source:src/game.cpp"), "RVA(1, 2) second")
        self.assertEqual(ripple.recorded_commit(ripple.Git(self.root), self.ref("source")), head)

    def test_a_failed_check_leaves_the_branch(self):
        self.assertEqual(self.export(runner=failing), 1)
        self.assertIsNone(self.ref("refs/heads/source"))
        clones = list(self.scratch.glob("export-*/clone"))
        self.assertEqual(len(clones), 1)
        self.assertTrue((clones[0] / "src/game.cpp").is_file())
        self.export()
        first = self.ref("source")
        self.decomp("second")
        self.assertEqual(self.export(runner=failing), 1)
        self.assertEqual(self.ref("source"), first)
        self.assertTrue(any(f"source is unchanged at {first[:9]}" in line for line in self.lines))

    def test_the_branch_moves_only_after_the_checks(self):
        self.export()
        first, seen = self.ref("source"), []
        head = self.decomp("second")

        def runner(check, tree, log, generated=None):
            seen.append((self.ref("source"), self.git("rev-parse", "HEAD", cwd=tree),
                         self.git("symbolic-ref", "--short", "HEAD", cwd=tree)))
            return CheckResult(check, "passed")

        self.assertEqual(self.export(runner=runner), 0)
        self.assertEqual(seen, [(first, self.ref("source"), "source")] * 2)
        self.assertEqual(ripple.recorded_commit(ripple.Git(self.root), self.ref("source")), head)
        self.assertEqual([name for name in self.refs() if name.startswith("refs/ripple/")], [])

    def test_a_failed_generator_leaves_the_branch(self):
        self.export()
        first = self.ref("source")
        self.decomp("second")

        def unlisted(root, commit, out):
            generated = fake_export(root, commit, out)
            (out / "stray.txt").write_text("not in the list\n")
            return generated

        def broken(root, commit, out):
            raise RippleError("gruntz clean: unknown annotation")

        for generate in (unlisted, broken):
            with self.subTest(generate=generate.__name__), self.assertRaises(RippleError):
                self.export(generate=generate)
            self.assertEqual(self.ref("source"), first)

    def test_the_users_ignore_rules_do_not_drop_generated_files(self):
        exclude = self.root / ".git/info/exclude"
        exclude.parent.mkdir(exist_ok=True)
        exclude.write_text("*.obj\n")
        self.assertEqual(self.export(), 0)
        self.assertEqual(self.git("show", "source:game.obj"), "not ignored")

    def test_a_checkout_with_another_file_fails_the_generated_check(self):
        self.export()
        clone = self.top / "clone"
        self.git("clone", "-q", "--branch", "source", str(self.root), str(clone), cwd=self.top)
        tree = self.top / "tree"
        generated = fake_export(self.root, self.ref("HEAD"), tree)
        check = graph().edges[0].checks[0]
        self.assertEqual(ripple.run_check(check, clone, self.log, generated).state, "passed")
        (clone / "src/game.cpp").write_text("edited by hand\n")
        result = ripple.run_check(check, clone, self.log, generated)
        self.assertEqual((result.state, "differ" in result.detail), ("failed", True))
        self.git("checkout", "-q", "--", "src/game.cpp", cwd=clone)
        (clone / "notes.md").write_text("added by hand\n")
        self.git("add", "notes.md", cwd=clone)
        result = ripple.run_check(check, clone, self.log, generated)
        self.assertEqual((result.state, "notes.md" in result.detail), ("failed", True))

    def test_refusals_leave_everything_alone(self):
        self.git("checkout", "-q", "-b", "lane/work")
        with self.assertRaisesRegex(RippleError, "checkout of main"):
            self.export()
        self.git("checkout", "-q", "main")
        (self.root / "untracked.cpp").write_text("new\n")
        with self.assertRaisesRegex(RippleError, "dirty"):
            self.export()
        (self.root / "untracked.cpp").unlink()
        self.assertIsNone(self.ref("refs/heads/source"))
        self.assertFalse(self.scratch.exists())
        self.export()
        first = self.ref("source")
        self.git("worktree", "add", "-q", str(self.top / "held"), "source")
        self.decomp("second")
        with self.assertRaisesRegex(RippleError, "checked out"):
            self.export()
        self.assertEqual(self.ref("source"), first)

    def test_an_export_lands_on_the_published_branch(self):
        self.export()
        self.publish("main", "source")
        self.git("branch", "-D", "source")
        published = self.ref("refs/remotes/origin/source")
        self.decomp("second")
        self.assertEqual(self.export(graph(source_remote=True)), 0)
        self.assertEqual(self.git("rev-list", "--parents", "-1", "source").split()[1:],
                         [published])
        self.assertEqual(self.ref("refs/remotes/origin/source"), published)

    def test_the_candidate_check_needs_the_exported_commit_checked_out(self):
        from gruntz.clean import candidate
        check = ripple.Check("same objects", candidate=True)
        tree, head, calls = self.top / "tree", self.ref("HEAD"), []
        generated = Generated(tree, frozenset(), self.root, head)

        def result(answer, during=lambda: None):
            def compare(project, repo, run, environment):
                calls.append((project, repo, "GRUNTZ_DIR" in environment))
                during()
                return answer
            with mock.patch.object(candidate, "check", compare), \
                    mock.patch.dict(os.environ, {"GRUNTZ_DIR": "/decomp"}):
                return ripple.run_check(check, tree, self.log, generated)

        found = result(("", "all the same"))
        self.assertEqual((found.state, found.detail), ("passed", "all the same"))
        found = result(("one is not", ""))
        self.assertEqual((found.state, found.detail), ("failed", "one is not"))
        self.assertEqual(calls, [(tree, self.root, False)] * 2)
        found = result(("", "all the same"), during=lambda: self.decomp("another commit"))
        self.assertEqual(found.state, "failed")
        self.assertIn("no longer a clean checkout", found.detail)
        calls.clear()
        self.assertEqual(result(("", "all the same")).state, "failed")
        self.assertEqual(calls, [])

    def test_a_check_runs_outside_this_shell(self):
        tree = self.top / "tree"
        tree.mkdir()
        script = ("import os, pathlib; "
                  "pathlib.Path('seen').write_text(os.environ.get('GRUNTZ_DIR', 'unset'))")
        with mock.patch.dict(os.environ, {"GRUNTZ_DIR": "/decomp"}), \
                mock.patch.object(Log, "raw", lambda self, line: None):
            for output, state in (("seen", "passed"), ("build/GRUNTZ.EXE", "failed")):
                check = ripple.Check("writes", (sys.executable, "-c", script), output)
                self.assertEqual(ripple.run_check(check, tree, self.log).state, state)
            self.assertEqual((tree / "seen").read_text(), "unset")
            check = ripple.Check("exits", (sys.executable, "-c", "raise SystemExit(3)"))
            self.assertEqual(ripple.run_check(check, tree, self.log).detail, "exited 3")


class FreshExport(RepoCase):
    """The first export onto a source branch this tool did not make."""

    def setUp(self):
        super().setUp()
        self.snapshot, self.port = self.hand_made()
        self.backup = f"refs/backup/source-before-fresh-{datetime.date.today():%Y%m%d}"

    def test_a_plain_export_refuses_and_touches_nothing(self):
        before = self.refs()
        with self.assertRaisesRegex(RippleError, "not an export.*ripple export --fresh"):
            self.export()
        with self.assertRaisesRegex(RippleError, "does not say how its first export goes"):
            self.export(graph(first=None))
        self.assertEqual(self.refs(), before)
        self.assertFalse(self.scratch.exists())

    def test_fresh_starts_a_history_and_keeps_the_old_tip(self):
        before, head = self.refs(), self.ref("HEAD")
        self.assertEqual(self.export(fresh=True), 0)
        after = self.refs()
        source = after.pop("refs/heads/source")
        self.assertEqual(after.pop(self.backup), self.snapshot)
        before.pop("refs/heads/source")
        self.assertEqual(after, before)         # monolith and topic among them
        git = ripple.Git(self.root)
        self.assertEqual(self.git("rev-list", "--count", "source"), "1")
        self.assertIsNone(git.merge_base(source, self.snapshot))
        self.assertEqual(ripple.recorded_commit(git, source), head)
        for commit in (source, self.snapshot):
            self.assertTrue(any(commit in line for line in self.lines), commit)

        # What follows goes on top of it, and it is never started again.
        self.decomp("second")
        self.assertEqual(self.export(), 0)
        self.assertEqual(self.git("rev-list", "--parents", "-1", "source").split()[1:], [source])
        before = self.refs()
        with self.assertRaisesRegex(RippleError, "holds an export"):
            self.export(fresh=True)
        self.assertEqual(self.refs(), before)
        self.assertEqual(before["refs/heads/monolith"], self.port)

    def test_a_failed_check_leaves_every_ref(self):
        before = self.refs()
        self.assertEqual(self.export(fresh=True, runner=failing), 1)
        self.assertEqual(self.refs(), before)
        self.assertEqual(len(list(self.scratch.glob("export-*/clone/src/game.cpp"))), 1)

    def test_an_older_backup_is_kept(self):
        self.git("update-ref", self.backup, self.port)
        self.assertEqual(self.export(fresh=True), 0)
        refs = self.refs()
        self.assertEqual((refs[self.backup], refs[self.backup + "-2"]),
                         (self.port, self.snapshot))

    def test_fresh_has_to_be_declared(self):
        before = self.refs()
        for first in ("append", None):
            with self.assertRaisesRegex(RippleError, "does not declare it"):
                self.export(graph(first=first), fresh=True)
        self.assertEqual(self.refs(), before)
        self.assertEqual(self.export(graph(first="append")), 0)
        self.assertEqual(self.git("rev-list", "--parents", "-1", "source").split()[1:],
                         [self.snapshot])

    def test_fresh_never_pushes_and_respects_a_published_export(self):
        self.publish("main")
        allowed = graph(source_remote=True)
        with self.assertRaisesRegex(RippleError, "never pushes"):
            self.export(allowed, fresh=True, push=True, yes_push=True)
        self.git("branch", "-m", "source", "aside")
        self.assertEqual(self.export(), 0)
        self.publish("source")
        self.git("update-ref", "refs/heads/source", self.snapshot)
        before = self.refs()
        with self.assertRaisesRegex(RippleError, "origin's source .* holds an export"):
            self.export(allowed, fresh=True)
        self.assertEqual(self.refs(), before)

    def test_a_branch_that_does_not_exist_needs_no_backup(self):
        self.git("update-ref", "-d", "refs/heads/source")
        self.assertEqual(self.export(fresh=True), 0)
        self.assertEqual(self.git("rev-list", "--count", "source"), "1")
        self.assertEqual([name for name in self.refs() if "backup" in name], [])

    def test_planned_roles_stay_refused(self):
        self.assertEqual(self.export(fresh=True), 0)
        with self.assertRaisesRegex(RippleError, "planned"):
            self.merge("monolith", graph())
        self.assertEqual(self.ref("monolith"), self.port)


class Push(RepoCase):
    def origin_ref(self, branch):
        return self.ref(f"refs/heads/{branch}", cwd=self.origin)

    def test_push_needs_a_configured_remote_branch_and_the_confirmation(self):
        self.publish("main")
        with self.assertRaisesRegex(RippleError, "lists no remote_branch"):
            self.export(push=True, yes_push=True)
        with self.assertRaisesRegex(RippleError, "without --yes-push"):
            self.export(graph(source_remote=True), push=True)
        with self.assertRaisesRegex(RippleError, "only confirms"):
            self.export(graph(source_remote=True), yes_push=True)
        self.assertIsNone(self.ref("refs/heads/source"))
        self.assertIsNone(self.origin_ref("source"))
        self.assertFalse(self.scratch.exists())

    def test_the_command_line_refuses_too(self):
        (self.root / "config").mkdir()
        (self.root / ripple.CONFIG).write_text(GRAPH.replace("SOURCE_REMOTE", "")
                                               .replace("MONOLITH_STATE", "planned = true"))
        self.git("add", "config")
        self.git("commit", "-q", "-m", "configuration")
        with mock.patch("sys.stderr"):
            self.assertEqual(ripple.main(["export", "--push", "--yes-push", "--scratch",
                                          str(self.scratch)], root=self.root), 2)
            self.assertEqual(ripple.main(["merge", "monolith", "--scratch", str(self.scratch)],
                                         root=self.root), 2)
            self.assertEqual(ripple.main(["merge", "source"], root=self.root), 2)
        self.assertIsNone(self.ref("refs/heads/source"))
        self.assertFalse(self.scratch.exists())

    def test_push_needs_the_decomp_commit_on_the_remote(self):
        self.publish("main")
        self.decomp("not pushed")
        with self.assertRaisesRegex(RippleError, "not on origin yet"):
            self.export(graph(source_remote=True), push=True, yes_push=True)
        self.assertIsNone(self.ref("refs/heads/source"))

    def test_a_confirmed_push_is_a_fast_forward(self):
        self.publish("main")
        allowed = graph(source_remote=True)
        self.assertEqual(self.export(allowed, push=True, yes_push=True), 0)
        first = self.ref("source")
        self.assertEqual(self.origin_ref("source"), first)
        self.decomp("second")
        self.publish("main")
        self.assertEqual(self.export(allowed, push=True, yes_push=True), 0)
        self.assertEqual(self.origin_ref("source"), self.ref("source"))
        self.assertEqual(self.git("rev-list", "--count", "source"), "2")
        # Local and remote diverged: nothing is generated and nothing is forced.
        self.git("update-ref", "refs/heads/source", first)
        elsewhere = self.git("commit-tree", "-p", first, "-m", "elsewhere", f"{first}^{{tree}}")
        self.git("update-ref", "refs/heads/source", elsewhere)
        published = self.origin_ref("source")
        self.decomp("third")
        self.publish("main")
        with self.assertRaisesRegex(RippleError, "diverged"):
            self.export(allowed, push=True, yes_push=True)
        self.assertEqual(self.origin_ref("source"), published)
        self.assertEqual(self.ref("source"), elsewhere)

    def test_a_role_can_have_another_name_on_the_remote(self):
        renamed = ripple.load(GRAPH.replace("SOURCE_REMOTE", 'remote_branch = "generated"')
                              .replace("MONOLITH_STATE", "planned = true"))
        self.publish("main")
        self.assertEqual(self.export(renamed, push=True, yes_push=True), 0)
        self.assertEqual(self.origin_ref("generated"), self.ref("source"))
        self.assertIsNone(self.origin_ref("source"))


class Merge(RepoCase):
    def setUp(self):
        super().setUp()
        self.graph = graph(monolith="")
        self.export()

    def start_monolith(self):
        self.git("branch", "monolith", "source")
        tree = self.top / "monolith"
        self.git("worktree", "add", "-q", str(tree), "monolith")
        (tree / "monolith.cpp").write_text("hand-written\n")
        self.git("add", "monolith.cpp", cwd=tree)
        self.git("commit", "-q", "-m", "monolith work", cwd=tree)
        self.git("worktree", "remove", str(tree))

    def test_a_planned_role_is_explained_and_nothing_is_touched(self):
        self.start_monolith()
        self.publish("main", "source", "monolith")
        before = self.git("for-each-ref")
        # Its branch is on the remote, and no flag pushes it while it is planned.
        for flags in ({}, {"push": True, "yes_push": True}):
            with self.subTest(flags=flags), self.assertRaises(RippleError) as raised:
                self.merge("monolith", graph(), **flags)
            self.assertIn("nothing was touched", str(raised.exception))
            self.assertIn("monolith: planned; level with origin/monolith; holds the port; paused",
                          str(raised.exception))
        self.assertEqual(self.git("for-each-ref"), before)
        self.assertEqual(list(self.scratch.glob("merge-*")), [])

    def test_merge_takes_the_upstream_tip_and_runs_the_checks(self):
        self.start_monolith()
        work = self.ref("monolith")
        self.decomp("second")
        self.export()
        seen = []

        def runner(check, tree, log, generated=None):
            seen.append((check.name, tree, (tree / "monolith.cpp").is_file(),
                         (tree / "src/game.cpp").read_text()))
            return CheckResult(check, "passed")

        self.assertEqual(self.merge("monolith", self.graph, runner=runner), 0)
        self.assertEqual(self.git("rev-list", "--parents", "-1", "monolith").split()[1:],
                         [work, self.ref("source")])
        self.assertEqual(seen, [("builds", self.scratch / "merge-monolith", True,
                                 "RVA(1, 2) second\n")])
        self.assertFalse((self.scratch / "merge-monolith").exists())
        self.assertEqual(self.status(self.graph)[0], 0)
        merged = self.ref("monolith")
        self.assertEqual(self.merge("monolith", self.graph), 0)
        self.assertEqual(self.ref("monolith"), merged)

    def test_a_conflict_stops_with_the_checkout_left(self):
        self.git("branch", "monolith", "source")
        tree = self.top / "monolith"
        self.git("worktree", "add", "-q", str(tree), "monolith")
        (tree / "src/game.cpp").write_text("monolith's version\n")
        self.git("commit", "-q", "-am", "monolith edit", cwd=tree)
        self.git("worktree", "remove", str(tree))
        self.decomp("second")
        self.export()
        self.assertEqual(self.merge("monolith", self.graph), 1)
        checkout = self.scratch / "merge-monolith"
        self.assertTrue(any("src/game.cpp" in line for line in self.lines))
        self.assertTrue(any(f"resolve them in {checkout}" in line for line in self.lines))
        with self.assertRaisesRegex(RippleError, "middle of a merge"):
            self.merge("monolith", self.graph)
        (checkout / "src/game.cpp").write_text("both\n")
        self.git("commit", "-q", "-am", "Merge source into monolith", cwd=checkout)
        self.assertEqual(self.merge("monolith", self.graph), 0)
        self.assertEqual(self.git("show", "monolith:src/game.cpp"), "both")
        self.assertFalse(checkout.exists())

    def test_a_failed_check_leaves_the_merge_local(self):
        self.start_monolith()
        self.publish("main", "source", "monolith")
        published = self.ref("refs/remotes/origin/monolith")
        self.decomp("second")
        self.export()
        allowed = graph(source_remote=True, monolith='remote_branch = "monolith"')
        self.publish("main", "source")
        self.assertEqual(self.merge("monolith", allowed, runner=failing, push=True,
                                    yes_push=True), 1)
        self.assertTrue((self.scratch / "merge-monolith").is_dir())
        self.assertEqual(self.ref("refs/heads/monolith", cwd=self.origin), published)
        self.assertEqual(self.merge("monolith", allowed, push=True, yes_push=True), 0)
        self.assertEqual(self.ref("refs/heads/monolith", cwd=self.origin), self.ref("monolith"))

    def test_refusals(self):
        self.start_monolith()
        with self.assertRaisesRegex(RippleError, "by export, not merge"):
            self.merge("source", self.graph)
        with self.assertRaisesRegex(RippleError, "no role"):
            self.merge("nowhere", self.graph)
        with self.assertRaisesRegex(RippleError, "no upstream"):
            self.merge("decomp", self.graph)
        with self.assertRaisesRegex(RippleError, "lists no remote_branch"):
            self.merge("monolith", self.graph, push=True, yes_push=True)
        (self.root / "untracked.cpp").write_text("new\n")
        with self.assertRaisesRegex(RippleError, "dirty"):
            self.merge("monolith", self.graph)
        (self.root / "untracked.cpp").unlink()
        self.git("branch", "-f", "monolith", "main")
        with self.assertRaisesRegex(RippleError, "shares no history"):
            self.merge("monolith", self.graph)
        self.assertEqual(list(self.scratch.glob("merge-monolith")), [])


if __name__ == "__main__":
    unittest.main()
