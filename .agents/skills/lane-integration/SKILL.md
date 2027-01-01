---
name: lane-integration
description: Run parallel Gruntz matching lanes and integrate them - pick disjoint lanes, give each a worktree slot and a worker, run each lane through plain matching then holista then structural passes, and merge every result into main while keeping the MAX and HIST each side earned (rebase, per-row baseline merge, gates, bank, squash-merge). Use when asked to start, steer, rebase, review, or merge matching workers and agent branches, or to push a module or score band toward 100%.
---

# lane-integration — run the lanes, merge the results

You plan lanes, launch workers, relay rulings, and merge. Workers do the
matching; `AGENTS.md` and the `match`/`holista` skills are their guide. Keep
the user informed with short, concrete reports: functions closed, MAX changes,
what is open and why.

## Slots and branches

- A slot is a git worktree with its own `build/`, created for one lane and
  removed after that lane's landing. Never share a `build/` between lanes,
  and never edit inputs another worker is compiling.
- Create one from local main with `gruntz lane new NAME FILES...` (a lane
  with its file list and a commit check that refuses files outside it), or
  `gruntz worktree new PATH -b BRANCH` for work without a file list
  (`docs/tooling/worktrees.md`). Both give a real `build/`, adopt matching
  objects from the shared store, and never link `build` to another tree's.
  The directory a command is typed in selects the worktree.
- `gruntz lane status` lists the lanes; `gruntz worktree list` shows each
  tree's disk. Lane branches stay local. After the landing,
  `gruntz worktree remove PATH` and delete the branch.
- Workers read `docs/cleanup/lane-brief.md` for a cleanup lane.

## Lanes

- Lanes are disjoint: split by module (README table) or by HIST band, never
  overlapping another running lane. List the lane's functions (rva, name, MAX)
  from `config/match_baseline.tsv` in the prompt.
- Good lanes: modules close to 100%, the lowest-HIST band, `HIST > MAX` lost
  matches, a `docs/todos/` task, a holista sweep over random functions, the
  library functions shared with the sibling games (`sibling-evidence`).

## Worker prompt

Launch a subagent (the `match` agent in `.claude/agents/match.md`, or a
general-purpose one), or a separate `claude -p` session in the slot when this
session's project instructions are stale. The prompt holds only: the slot path
and branch, "read AGENTS.md first; it takes precedence", the skill to start
with, the goal and lane list, what other lanes own, and: do the work yourself,
commit on the branch as you go, no push or PR, no per-step verification,
report per function the fix and what is left.
Never add verification requirements (gates, tests, behaviour proofs) to a
worker prompt: checks run once, at merge.

## Passes

1. **Plain matching** (`match` skill).
2. When the worker returns with walls: merge its work, then resume the same
   worker (it keeps its context) on the open functions with the `holista`
   skill: inline helpers, accessors, macros, scoped blocks. `helper-placement`
   decides where a recovered body lives.
3. Still stuck: resume for a **structural** pass (types and ownership, API
   level, function boundaries, control structure, surviving sources, the
   other builds through `sibling-evidence`), not permutation. Stop when the
   worker reports no open structural lead. Keep the first differing
   instruction or relocation and the evidence needed to resolve it. Do not
   start a permutation campaign.

## Read score events

Score events are observations; evidence and the source rules decide whether a
reconstruction stays. `gruntz build verify` sorts every row below its banked
MAX:

- `DIP`: the function's own source is unchanged and its CUR fell. MAX holds.
  No action.
- `RESET`: the function's own source changed and CUR held against the banked
  snapshot. The new source has not reproduced the older MAX; the peak stays
  in HIST and the row goes to `docs/todos/syntactic-recovery.tsv`.
- `REGRESS`: an edited function's emitted score moved down. It needs a byte
  or source review. `fresh` rows are the lane's own; `carried` rows were
  already below their MAX in the committed snapshot.
- `RENAMED` / `MOVED`: the same RVA under a new name or unit. Its MAX
  transfers. `LOST`: an RVA no longer scored and not banked absent.

Keep source-supported helper, interface, and layout changes through
incidental dips. When a lane reports a loss, read the authored source and the
target bytes before accepting or rejecting it; a percentage alone decides
nothing.

## Merging a lane

`gruntz land BRANCH` (`docs/tooling/land.md`) does the whole landing in the
lane's slot, one landing at a time: rebase onto main, build, link, the review
lists and the lane's verdicts, ledgers, gates, bank, one commit, checks,
fast-forward of main. `--dry-run` shows what it would do, `--check` does
everything except moving main, `--queue A B C` lands several in order and
stops at the first problem. It never pushes.

What it does for you, and what to know when it stops:

1. Rebase. Finish source conflicts by hand; the landing undoes its rebase and
   says which file. The score ledger is merged per row
   (`gruntz verify merge-baseline`): a row only one side changed comes from
   that side; a row both changed keeps the higher MAX (the lane's on a tie)
   and the higher HIST. Never take either whole side of the ledger: that
   drops a banked MAX that cannot be re-earned or revives stale fingerprints.
   The review lists are merged per row too (`gruntz verify merge-lists`).
   `config/exact/link-marks.tsv` is never resolved by hand: regenerate it
   (`gruntz link && gruntz exact marks --write`).
2. Gates run BEFORE the bank, so the MAX gate compares the lane with main's
   baseline. Of the score events only a fresh `REGRESS` or a `LOST` row
   blocks; `RESET` and `DIP` are informational. A REGRESS passes only when
   the function is listed in the lane's state drops or in
   `docs/todos/syntactic-recovery.tsv`; otherwise it is fixed in the lane or
   adjudicated by the user.
3. Link. A lane whose tree does not link does not land.
4. After a landing that changed source, regenerate the exact-link table on
   main if `gruntz exact marks` reports findings.

Never commit or build in a half-finished rebase: check `git status` for
unmerged paths before every build.

## Ledgers and rulings

- A 100% match that breaks a project rule, or a rule-breaking spelling
  retail's bytes require, is kept: gate allow entry plus a row in
  `docs/todos/rule-exceptions.tsv`. Never leave such a decision unrecorded.
- Byte-neutral edits that lowered MAX are rows in
  `docs/todos/syntactic-recovery.tsv`; lanes do not chase them unless that
  file is their task.
- Relay user rulings to every running worker. When a tooling fix lands on
  main that affects running lanes (e.g. a gate fix), send each worker the
  commit to cherry-pick.
- Treat worker claims about tools as leads: if a worker avoided a correct
  change because a gate or tool objected, check the tool. A wrong gate steers
  every worker.
