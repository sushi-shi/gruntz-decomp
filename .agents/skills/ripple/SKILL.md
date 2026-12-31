---
name: ripple
description: Carry a Gruntz change through the repository's branch roles with `gruntz ripple` - decomp (the reconstruction) exports to the generated source branch, which merges into engine, which merges into new-world - and report what is behind. Use after a merge into the reconstruction, when asked to export or publish the clean source, when asked whether the branches are in step, when deciding which branch a change belongs on, or when a fault turns up on a downstream branch.
---

# Ripple a change outward

[config/branches.toml](../../../config/branches.toml) names the roles, the
branch that does each today, and the checks of every edge.
[docs/tooling/ripple.md](../../../docs/tooling/ripple.md) is the reference.

```text
decomp --export--> source --merge--> engine --merge--> new-world
```

- **decomp**: the reconstruction, its evidence and tools. `AGENTS.md` governs
  it.
- **source**: generated from decomp. Nobody edits it.
- **engine**: small hand-written improvements. Behaviour stays; machine code
  may change.
- **new-world**: large refactors and the port.

Start a change on the role that owns it. A fault found downstream that
belongs to the reconstruction or the exporter is fixed on decomp and carried
down again; nothing travels upstream.

## Order

1. `gruntz ripple status` in a checkout of the decomp branch. `--fetch`
   updates the remote-tracking refs first.
2. Do the edges from the owning role downward, one at a time: `export`, then
   `merge engine`, then `merge new-world`. Skip an edge whose role `status`
   prints as planned and say so.
3. Finish with `gruntz ripple status` and report it.

## Export

In a clean checkout of the decomp branch itself, not a lane:

```sh
nice -n 19 gruntz ripple export
```

It generates the source project from `HEAD`, adds it as one commit of the
local source branch, clones that commit and runs the checks: the clone holds
exactly the generated files, and it compiles and links `GRUNTZ.EXE` in its
own Nix shell (several minutes under Wine). On a failure the local source
branch is put back and the clone stays under `build/ripple/export-*/clone`.
Find the cause there, fix it in the decomp source or in `scripts/gruntz/clean`,
land that on decomp and export again.

A worktree whose `build` is a symbolic link passes `--scratch DIR`, with a
directory outside the shared build.

## Merge

```sh
gruntz ripple merge engine
gruntz ripple merge new-world
```

Each merges the upstream role's head in `build/ripple/merge-<role>` and runs
the role's checks. On a conflict, resolve it in that directory so that both
changes keep their intent: a correction from source goes into the code engine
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
- Create, rename or delete a remote branch, change which branch a role names,
  or remove `planned` from a role. Those are the owner's decisions; report
  what is needed.
- Act on a planned role.
- Merge downstream work into its upstream.

## Report

Per edge: what moved, from which commit to which, local or pushed; each
check and its result; what is still behind and why (a conflict waiting in
`build/ripple/merge-*`, a failed check, a planned role). End with the last
`gruntz ripple status` output.
