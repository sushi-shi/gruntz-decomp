# Landing lanes: `gruntz land`

```sh
gruntz land --dry-run lane/cleanup-play      # what would happen; changes nothing
gruntz land lane/cleanup-play                # one lane
gruntz land --queue lane/a lane/b lane/c     # several, in this order
gruntz land --check lane/a                   # everything except moving main
gruntz land --status                         # the holder, the queue, the last landings
```

A landing takes a branch that is checked out in a worktree, brings it up to
date with `main`, regenerates what belongs to the whole tree, checks it, and
fast-forwards `main`. It runs in the lane's worktree with the lane's code. It
never pushes.

One landing runs at a time. The lock is in the repository's git directory, so
it holds for every worktree, and those who wait are served in the order they
came ([queue.py](../../scripts/gruntz/land/queue.py)). `main` can therefore not
move between a lane's rebase and its fast-forward, and every check runs once.

## The steps

| step | what it does | stops when |
| :-- | :-- | :-- |
| preflight | reads the lane and the target | the lane or the target has uncommitted or untracked files; `build` is a link or is tracked; the commits touch files outside [the lane's list](worktrees.md#lanes) |
| rebase | onto the target; merges the score ledger, the review lists and the todo tables row by row | another file conflicts: the rebase is undone and the commands to do it by hand are printed |
| build | `gruntz build` with a new delink, then a proof that every object and claim fragment was made from exactly this tree | it does not compile, or a label is in violation |
| link | `gruntz link` and the link tier | an external is unresolved or defined twice, or an exact body differs in the image |
| lists | the lane's verdicts, `--extend-ledger` of `globals`, `names` and `constants` (a renamed item takes its verdict along), the verdicts again for the rows that reopened, `--gate` of each | a verdict is outside its list's vocabulary, or a list is out of step |
| ledgers | the lane's state drops into `docs/todos/state-drops.tsv`, its proposals into `docs/todos/cleanup-proposals/<lane>.md`; its pending files go | a state-drop row is malformed |
| gates | the MAX gate, then the fast and normal tiers, once | a fresh `REGRESS` has no row in the lane's state drops or in `docs/todos/syntactic-recovery.tsv`; a body is `LOST`; a gate has a finding |
| bank | `gruntz verify bank`, then the MAX gate against what was banked | the banked ledger does not describe the build |
| commit | one commit, `land: <lane>` | |
| checks | the tree is clean; no tracked `build` or pending file; only known top-level paths; one column count per table; no conflict markers | any of them fails |
| advance | fast-forwards the target, in its checkout when it has one | the target moved by something that does not take the lock |

A `RESET` of the MAX gate (an edit that kept the score and lost the best one)
gets its row in `syntactic-recovery.tsv`. When functions look edited although
no file their unit reads has changed, the fingerprint cache is from another
state: the landing reads every fingerprint again before it believes one.

Only the units whose inputs moved are compiled, and the objects come from the
[store](worktrees.md#the-store) when the lane or another worktree has made
them. The proof makes that as good as compiling everything: each output's
digest covers its sources, headers, flags, tools and toolchain.

## When it stops

The target has not moved. The last line names the step and the log,
`build/land/<time>-<lane>.log` in the checkout where the command ran
(`latest.log` links the newest), which holds the whole output. The lane stays
rebased, and what the landing had written in its worktree is taken back, so the
worker can go on from a clean tree. A queue stops at the first lane that
does not land and names the ones it left. Interrupting a landing (Ctrl-C, or
`kill` with its pid) undoes an unfinished rebase and frees the lock.

A conflict you settle by hand in one of the merged files:

```sh
gruntz verify merge-baseline        # config/match_baseline.tsv
gruntz verify merge-lists           # the review lists and the docs/todos tables
```

The commit's last line comes from `--trailer TEXT` or
`$GRUNTZ_COMMIT_TRAILER`. `--target BRANCH` lands on another branch, `--lane
NAME` says which pending files are the lane's when the branch has another name.
