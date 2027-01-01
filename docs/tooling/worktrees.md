# Worktrees, lanes and what they share

Several workers can use this repository at once when each has a worktree, a
branch and files of its own. `gruntz worktree` makes the checkout, `gruntz
lane` adds the list of files, and [`gruntz land`](land.md) puts the result on
`main`.

```sh
gruntz worktree new ../gruntz-probe -b probe          # a checkout, built
gruntz lane new cleanup-play src/Gruntz/Play.cpp --cut  # a checkout with a file list
gruntz lane status                                    # every lane
gruntz worktree list                                  # every checkout, its state and disk
gruntz worktree remove ../gruntz-probe --delete-branch
```

## The checkout decides

`gruntz` works on the checkout the current directory lies in, whatever
`GRUNTZ_DIR`, `PYTHONPATH` or `WINEPREFIX` the shell exports: a shell entered
in the main checkout can `cd` into a worktree and use it. `GRUNTZ_DIR` counts
only outside of every checkout. A module started by hand
(`python3 -m gruntz.graph.compdb`) still takes its code from `PYTHONPATH`.

## What a new worktree holds

`gruntz worktree new PATH -b BRANCH [--from REF]` runs `git worktree add` and
then the new tree's own `gruntz build`. `build/` is a real directory. It is
never a link to another checkout's: git would take a link named `build` for a
file to commit, and a merge of that commit deletes the ignored `build/` of the
checkout that receives it.

- **The Wine prefix is the tree's own.** Wine needs three things of its own per
  prefix: a registry it can write, the drive letters, and one server, which has
  a single thread. Lanes on one prefix queue behind that thread. The 560 MB of
  Windows files are only read, so they are hard links to the main checkout's
  files; the rest is 9 MB. Only `wineboot` of another Wine version writes them,
  with the same bytes for everybody.
- **Drive `G:` is the checkout.** cl writes its source's path into the object
  and orders some symbols and sections by addresses that move with the length
  of that path ([the rule](../vc5/comdat-order.md)). With
  `G:\src\Gruntz\Play.cpp` in every worktree, every worktree gets the same
  object, byte for byte, whenever it compiles: cl's clock stands still, too
  ([the compiler bridge](build-system.md#the-cl-rule-the-wine-compiler-bridge)).
- **Objects and claim fragments come from the store** (next section), so a tree
  that differs from `main` in ten files compiles what those ten files reach.

`gruntz init`, which the dev shell runs on entry, gives a worktree made with
plain `git worktree add` the same kind of prefix. A worktree whose prefix is a
link to another checkout's keeps working, slowly and without the shared
objects; `gruntz worktree adopt` changes it over, and so does a landing.

`remove` refuses uncommitted and untracked files, stops the tree's own Wine
server, unlinks links as links, and moves the tree's command records to
`.git/gruntz/usage/` for [`gruntz usage`](performance.md#what-commands-took).

## The store

`.git/gruntz/store/` holds results that every worktree can use, each under a
digest of all its inputs ([store.py](../../scripts/gruntz/core/store.py)):

| kind | result | digest of |
| :-- | :-- | :-- |
| `object` | a unit's object | its include closure, `vendor/`, flags, told count, the precompiled header's digest, the spelling of its path, the toolchain, the modules that run cl |
| `fragment` | a unit's claim fragment | the closure, the clang flags, the extraction's modules; the object too when a `DATA_COMPGEN` pin is proven against it |
| `declarations`, `constants`, `layout` | one unit's libclang scan for the review lists and the data gates | the closure, the flags, the scan's modules |
| `scores` | every function's score after a `gruntz build` of a commit, for `gruntz verify status --since REV` | the git objects of what the build reads |
| `measure`, `rel32`, `library` | counts of a certified function; retail's call sites; the toolchain's import tables | the objects or files they are read from, and the modules |

Nothing is found by name or time stamp. A digest is taken before a compile and
again after it, and the result is stored only when both agree, so a file saved
in between cannot poison the store. An entry carries its own checksum; a
damaged one is a miss. The store is kept under 768 MB, and what was used
longest ago goes first. `GRUNTZ_STORE=off` compiles everything, and deleting
the directory is always safe.

The digest also stands beside each output in `build/gen/receipts/`. That is how
a landing proves that `build/` belongs to the tree in front of it
(`gruntz.graph.inputs.stale`).

## One budget of processors

Every compile, clang pass and libclang scan takes one of as many slots as the
machine has processors, counted over all worktrees
([slots.py](../../scripts/gruntz/core/slots.py)). Eight lanes that build at
once therefore share the machine instead of starting two hundred processes. A
slot is a file lock, so a killed build gives it back. A landing may take a
quarter more, because everybody waits for it. `GRUNTZ_SLOTS=N` changes the
number, `0` removes the limit.

`gruntz build`, `match`, `link`, `delink` and `land` also lock `build/` of
their worktree: a second one in the same tree waits and says for what.

## Lanes

`gruntz lane new NAME FILE...` makes a worktree on branch `lane/NAME` and
writes the files the lane owns into `.lane/files.txt`. With `--cut` the FILEs
are sources, and the headers of their classes are added: those of the same
stem, and those no other file includes. A file of another live lane is
refused. Give the worker the path, the branch and
[the lane brief](../cleanup/lane-brief.md).

The pre-commit hook lets a lane commit its own files and
`config/reviews/pending/NAME.*`, and names everything else it finds staged:

- `README.md`, the review lists and the ledgers are written by the landing;
- a file of nobody's or of another lane is a proposal, or, for a one-line fix
  the change needs to compile, `gruntz lane allow FILE --reason '...'`;
- `build` and `.lane` are refused in every worktree, lane or not.

It also reads the lane's verdict file with `gruntz verify apply-verdicts
--check`, so a verdict the list does not know is found by who wrote it. Git
skips the hook for `--no-verify`; the landing looks at the commits again.

Git also skips it for the commits `git rebase --continue` writes, so a file
staged while a conflict was settled gets in unseen. The post-rewrite hook asks
the same question of every commit a rebase wrote and warns with the commit's
name and the files. It cannot undo the commit; the landing refuses the branch.

`gruntz lane check` answers at any time, commit by commit: the files outside
the list, and which of them a later commit took back (exit 1 when one is left).
`--staged` asks the index. In a worktree without a file list, such as one of
`gruntz worktree new`, there is nothing to check and it exits 0.

`gruntz lane allow` starts its answer with `REFUSED` and names the lane and its
worktree when a live lane owns the file; the list is then unchanged (exit 1).

## Disk

`gruntz worktree list` counts for each tree the bytes that only it holds and
prints what is free. `new` refuses to start below 1 GB. Two things grow beside
the trees: the store (bounded), and copies of the compiler and scratch of
trials under `build/told`, `build/c2-shim/told`, `build/try` and
`build/pch/auto`, which the list names above 200 MB and `gruntz worktree
clean` deletes.
