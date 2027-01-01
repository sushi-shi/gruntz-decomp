# Gruntz source

The clean C++ base for building and extending Gruntz.

```text
       main
         |
         v
      source (you are here)
         |
         v
     monolith
```

[`main`](https://github.com/sushi-shi/gruntz-decomp/tree/main) owns reconstruction
and the exporter. [`source`](https://github.com/sushi-shi/gruntz-decomp/tree/source)
is generated from it: each export adds one commit, and nobody edits the branch
by hand. [`monolith`](https://github.com/sushi-shi/gruntz-decomp/tree/monolith)
holds the work on the game itself, the port to other platforms first of all.
For work of your own create a branch from `source`, and merge `source` into it
to take a later export.

## Play

On x86_64 Linux, run this from the source directory:

```sh
nix run path:. -- --data "/path/to/your/Gruntz"
```

Nix supplies the compiler, Wine, gamescope, and the real Miles/Smacker DLLs.
The command builds the game and starts it. Point `--data` at a game folder
containing `Gruntz.REZ`, `GRUNTZ.VRZ`, and the four `.FNT` files.
The folder is remembered, so subsequent launches are simply:

```sh
nix run path:.
```

Saves and the game Wine prefix live under `build/game/`. Keep that directory to
keep your progress. The original game-data directory is not modified.

## Build only

To compile without launching:

```sh
nix develop path:. -c python3 build.py
```

The executable is `build/GRUNTZ.EXE`, with its map beside it. `--jobs N`
controls compiler concurrency. Objects are cached against source, header,
build-script and toolchain inputs.

The same source always gives the same executable, in any directory and at any
time. The compiler sees the project as drive `G:`, and its clock and the
linker's stand at the second the original was linked.

`build.json` is the project file:

- `units`: every source with its compiler flags and, in `pch`, the precompiled
  header it starts from (`auto`: it precompiles its own headers);
- `pch`: the precompiled headers;
- `link`: the link line. `objects` stand on the command line in that order.
  `libraries` are searched in that order; one with `members` is built from
  these objects, and the linker takes only what is needed from it.

The order is the original's and decides where everything stands in the
executable. To add a source file, add it to `units`. It is linked last until
`link` names it.

## What's included

The build needs no original game executable. The Miles and Smacker import
libraries are written from the export tables of the real DLLs, which Nix
fetches from pinned sources; the same DLLs are installed when you launch.
Game data stays outside the source tree.

`scripts/gruntzbuild/linker.py` runs a copy of the compiler's own `link.exe`
that sorts with the C library of its time. With Wine's it would put the import
tables in another order.

Generation preserves the existing compiler, platform APIs and source behavior.
This is a base for further development, not a modern compiler or platform port.
Export verification compiles, links and compares the objects and the link with
the reconstruction's; it does not launch or validate gameplay.

Project code is covered by `LICENSE`. Vendored SDK headers and zlib retain their
own notices. Icons, cursors and other game resources retain their original ownership.
