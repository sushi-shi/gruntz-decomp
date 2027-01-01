---
name: ripple
description: Carry a Gruntz change through the repository's branch roles with `gruntz ripple` - decomp (the reconstruction) exports to the generated source branch, which merges into monolith, the branch of the port - and report what is behind. Use after a merge into the reconstruction, when asked to export or publish the clean source, when asked whether the branches are in step, when deciding which branch a change belongs on, or when a fault turns up on a downstream branch.
---

# Ripple a change outward

[config/branches.toml](../../../config/branches.toml) names the roles, the
branch that does each today, and the checks of every edge.
[docs/tooling/ripple.md](../../../docs/tooling/ripple.md) is the reference.

```text
decomp --export--> source --merge--> monolith
```

- **decomp**: the reconstruction, its evidence and tools. `AGENTS.md` governs
  it.
- **source**: generated from decomp. Nobody edits it.
- **monolith**: all work on the game itself: improvements, large refactors and
  the port. One branch for all of it: make no `port-*` branches beside it.
  While it is `planned` it stands on the pre-export snapshot and takes nothing.

Start a change on the role that owns it. A fault found downstream that
belongs to the reconstruction or the exporter is fixed on decomp and carried
down again; nothing travels upstream.

## Order

1. `gruntz ripple status` in a checkout of the decomp branch. `--fetch`
   updates the remote-tracking refs first.
2. Do the edges from the owning role downward, one at a time: `export`, then
   `merge monolith`. Skip an edge whose role `status` prints as planned and say
   so.
3. Finish with `gruntz ripple status` and report it.

## Export

In a clean checkout of the decomp branch itself, not a lane:

```sh
nice -n 19 gruntz ripple export
```

It generates the source project from `HEAD` as one commit on top of the source
branch, checks that commit out in a new repository and runs the checks there:
the files are exactly the generated ones; they compile and link `GRUNTZ.EXE` in
their own Nix shell; and the objects, the link and the image are those of
`gruntz link`, which it runs in this checkout. That is two builds under Wine, several minutes.
Leave the checkout alone until it is done: a commit or an edit made meanwhile
fails the last check. The local source branch moves only after all of them
passed. On a failure the clone stays under `build/ripple/export-*/clone`. Find
the cause there, fix it in the decomp source or in `scripts/gruntz/clean`, land
that on decomp and export again.

The last check also prints whether the clone's own `GRUNTZ.EXE` is the
candidate byte for byte, and if not, how many type records, jumps and other
things of a few named kinds stand in another order. That is not a failure
([why](../../../docs/tooling/clean-source.md#the-image)); report the line.
Anything else that differs between the two images fails the check.

### The first export

`status` says when the source branch is not an export. `first_export` in the
configuration then decides, not you. For `fresh`:

```sh
nice -n 19 gruntz ripple export --fresh
```

It starts a new history with the same checks, moves the local source branch to
it and keeps the old tip under `refs/backup/<branch>-before-fresh-<date>`.
Report both hashes. It works once, never pushes, and touches no other branch:
work that descends from the old source stays there, and moving it onto the
generated history is the owner's decision.

A worktree whose `build` is a symbolic link passes `--scratch DIR`, with a
directory outside the shared build.

## Merge

```sh
gruntz ripple merge monolith
```

It merges the upstream role's head in `build/ripple/merge-monolith` and runs
the role's checks. On a conflict, resolve it in that directory so that both
changes keep their intent: a correction from source goes into the code monolith
rewrote, not over it. Commit there and run the same command again. Never
replace a branch with its upstream's tree.

The checks compile and link. They do not test behaviour: read the merged
change for that.

## Pushing

Everything above is local. Push only when the owner asked for it in this
task, one edge at a time, with both flags:

```sh
gruntz ripple export --push --yes-push
```

The tool refuses unless the configuration lists the role's `remote_branch`
and the upstream commit is already on the remote, and it never forces.

## Never

- Commit to the source branch by hand or by any other command.
- Force-push a role's branch, or push one with plain `git push`, around its
  checks.
- Move the source branch by hand to get past a refusal, or delete a backup ref.
- Create, rename or delete a remote branch, change which branch a role names,
  or remove `planned` from a role. Those are the owner's decisions; report
  what is needed.
- Act on a planned role.
- Merge downstream work into its upstream.

## Report

Per edge: what moved, from which commit to which, local or pushed; each
check and its result; what is still behind and why (a conflict waiting in
`build/ripple/merge-*`, a failed check, a planned role, work that descends from
the pre-export snapshot). End with the last
`gruntz ripple status` output.
