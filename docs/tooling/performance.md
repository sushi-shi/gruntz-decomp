# What the tools cost

Wall seconds on the 24-processor build machine, measured on 2027-01-01 while
other lanes were working on it. The load is the one-minute average at the
start. Read a pair of numbers as a proportion, not as a promise.

## One worktree

| step | before | load | after | load | what changed |
| :-- | --: | --: | --: | --: | :-- |
| `nix develop --command true` | 1.4 | 27 | 0.6 | 15 | `gruntz init` reads the registry file instead of starting Wine |
| one `cl` of a small unit | 1.0 | 27 | 0.4 | 31 | paths are translated without the `winepath` program |
| full build from nothing | 258 | 23 | 51 | 52 | the above, a prefix per worktree, 16 compilers, parallel normalize, fingerprints read at labels |
| the same, inputs in the store | – | | 11 | 46 | [the store](worktrees.md#the-store) |
| `gruntz build` with nothing to do | 0.1 | 53 | 0.1 | 40 | |
| `gruntz match <unit>` after an edit | 6.6 | 55 | 2.8 | 28 | |
| gate tiers (`gruntz build verify`), first time | 96 | 53 | 33 | 40 | gates run beside each other |
| the same again after another edit | 53 | 10 | 7 | 31 | the layout scan and the certified counts come from the store |
| `verify globals --extend-ledger` | 60 | 57 | 43 | 26 | |
| the same, units in the store | 60 | 57 | 5 | 24 | the scan is kept per unit, not per tree |
| `verify names --extend-ledger` behind it | 4 | 59 | 2.5 | 24 | |
| `verify constants --ledger --extend-ledger` | 134 | 60 | 38 | 24 | 12 workers, not 4 |
| the same, units in the store | 134 | 60 | 3 | 23 | |
| `gruntz link` | 51 | 69 | 6 | 21 | |
| link tier | 14 | 45 | 0.8 | 20 | retail's call sites are decoded once |

Stages of the full build (sum of the edges' own seconds, and the span they
took):

| stage | before | after, compiled | after, from the store |
| :-- | --: | --: | --: |
| `cl`, 274 units | 876 in 110 | 413 in 26 | 28 in 4 |
| `labels`, 274 units | 433 in 110 | 569 in 40 | 45 in 4 |
| model | 0.5 | 0.5 | 0.5 |
| delink | 6.8 | 6.6 | 5.2 |
| normalize | 7.0 | 2.5 | 1.7 |
| fingerprints | 143 | 4.1 | 0.5 |
| report and the rest | 2.5 | 0.3 | 0.3 |

## Six builds at once

Six worktrees built from nothing to the report at the same moment:

| | each took | peak load |
| :-- | --: | --: |
| before: one Wine prefix for all, eight compilers each | 326 | 38 |
| after, nothing in the store | 227 | 51 |
| after, inputs in the store | 39 | 86 |

Before, the machine was not full: every compile waited for the one thread of
the one `wineserver`. Afterwards the processors are the limit, and the clang
passes of `labels` are most of it.

## A worktree and a landing

| | before | after |
| :-- | :-- | :-- |
| a worktree ready for `gruntz match` | 750 MB copied (220 MB with a linked prefix) and a full build: 90 s idle, 5 to 7 minutes beside other lanes | 13 to 17 s, 98 MB of its own (550 MB shared) |
| landing a lane | about 8 minutes, two builds, gates twice, no link until late | 31 s at load 14, 47 to 75 s at load 40; three minutes with an empty store |

Where a landing's 31 seconds go: build and proof 8, link and its tier 1, lists
8, gates 11, bank and its check 3.

## Choices behind the numbers

- **Compilers per build: 16.** All 274 units on a prefix of their own take 16 s
  with 8 compilers, 13 to 15 with 12, 11 to 12 with 16 and 16 with 24, where
  the wineserver's thread is the limit again (`graph.WINE_POOL_DEPTH`).
- **A count of slots, not `ninja -l`.** HoMM3 builds with `-j6 -l16`. The load
  average lags a minute behind and counts everybody's processes, so lanes that
  start together all see an idle machine, and one unrelated program holds all
  of them at one job. Slots are exact and cost nothing when the machine is
  free.
- **The delink always runs in a landing.** It reads the base objects beside the
  label bindings its edge is keyed on, and costs five seconds. The delinker
  writes the undefined symbols of about 57 units in another order each time, so
  those units are normalized and measured again.

## Measuring again

```sh
gruntz usage --since 1                    # every command of the last day
GRUNTZ_STORE=off gruntz build             # what compiling costs
```

`build/.ninja_log` holds the start and end of every edge in milliseconds. To
time a build from nothing, make a worktree with `--no-build`, and compare two
versions of the tools one after the other at a similar load; with other lanes
at work a second run differs by a third.

## What commands took

Every command leaves its duration and outcome in `build/gruntz_usage.jsonl`.
`gruntz usage` adds them up over all worktrees, the removed ones included: runs,
failures, median, 90th percentile, longest and total per command, the most
expensive first. `--failures` shows the last failed ones with their message.
It is where to look before making something faster. On the day of these
measurements `gruntz init`, one second in front of every command in a dev shell,
had run 2,677 times and cost 78 minutes, half as much as all the builds.
