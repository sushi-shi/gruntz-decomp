# Standalone source export

`gruntz clean` generates one C++ project with its own build support. The exporter
stays in the reconstruction repository; its output contains source, headers,
resources, vendor notices, licensing and a small MSVC 5.0 SP3 build and launcher.

```sh
nix develop -c gruntz clean --out build/clean-source --verify
```

By default all inputs, including templates, come from committed `HEAD`.
`--ref REVISION` selects another committed revision containing the exporter.
`--working-tree` previews tracked working files, including staged new files;
untracked files are excluded. It cannot be combined with `--ref`.

The file contents are deterministic for a given input snapshot. The export
prints a content digest and records the originating commit in
`.gruntz-source-export`. Only directories bearing this generator's marker can
be replaced. Output inside the current checkout must be below `build/`.
Symlink paths and outputs containing Git repositories are refused. To start
independent development, copy the output or initialize a new repository there;
future exports must then use a different destination.
`gruntz ripple export` makes an export the next commit of the generated source
branch and checks a fresh clone of it; see [branches](ripple.md).

The lexer ([lexer.py](../../scripts/gruntz/clean/lexer.py)) gives the text as if
the reconstruction had left nothing in it:

- Project comments go, and so do the labels `RVA`, `DATA`, `DATA_MESSAGE_MAP`,
  `RVA_COMPGEN` and `RVA_DYNINIT`. `DATA_COMPGEN` becomes its value expression;
  `OVERRIDE` disappears for VC5.
- What only Clang reads goes: our tools parse the sources with it and nothing
  compiles with it. `#ifdef __clang__` and its like leave the branch cl takes, and
  `MFC_MESSAGE_MAP_CLASS` goes with its definition.
- A line that held nothing else goes with them, and no blank line is left at
  the edge of a block. A macro over several lines keeps its lines. Nothing is
  formatted: every other character is the reconstruction's.
- `rva.h` becomes `ProjectInts.h`, which brings the integer types and nothing
  else. It stays a header of its own because cl 5.0 counts each header file it
  opens as one [name in front](../vc5/names-in-front.md), and without it a few
  functions compile differently.
- Strings and license notices survive. An unknown annotation, or a condition on
  Clang of another form, fails generation.

Vendor files retain their original contents. Matching configuration, score
tables, analysis tools and test suites are excluded. The exported flake has only
the pinned Nixpkgs input and build tools.

Everything about the build comes from the files the reconstruction's build
reads, at each export: units, sources, [flag profiles](../vc5/project-settings.md)
and precompiled headers from `config/units.toml`, libraries and members from
`config/link_archives.tsv` and `link_order.tsv`. A new profile, a renamed library
or a split file needs no change of the exporter.

The shared Nix toolchain definition and low-level Wine compiler/resource/linker
bridges are reused. Exported builds use their own Wine prefix. No retail
executable is read during generation or building.

## The link

The project links on the [link line of `gruntz link`](../vc5/linker-flags.md).
What that line needs from this repository goes along as generated input:

| In the project | Made from | Holds |
| --- | --- | --- |
| `build.json`, `link.objects` | `config/retail/link_order.tsv`, `object_after` in `config/units.toml` | the command line's objects in order, the precompiled header's among them |
| `build.json`, `link.libraries` | `config/link_archives.tsv`, `link_order.tsv` | every library in search order; for an archive of our objects, its members in order |
| `build.json`, `link.time` | the second in retail's PE header | where the linker's and the compiler's clocks stand |
| `build.json`, `pch` and each unit's `pch` | `config/units.toml` | the precompiled header, and the units that start from it or precompile their own |
| `build.json`, each unit's `names_in_front` | `config/exact/names-in-front.tsv` | for each function with a row the two counts it is told; `names_in_front.py` comes with the first row |
| `scripts/gruntzbuild/linker.py` | `gruntz.graph.link` | the copy of link.exe bound to the period `qsort`, and the frozen clock |
| `scripts/gruntzbuild/pch.py` | `gruntz.graph.pch` | the precompiled-header flags |

No retail address goes along. The two Python modules are cut out of ours
definition by definition at export time (`PARTS` in `gruntz.clean`), so there is
no second version to keep in step; the export fails when a definition is gone.

Miles and Smacker import libraries are written by the reconstruction's own
[import_library.py](../../scripts/gruntz/tool/import_library.py) from the export
tables of the real DLLs, so every import has the hint it has in retail. The
build shell and the launcher get the DLLs through the shared `nix/runtime.nix`
pins; game data is supplied locally and stays outside the export.

## The image

Every clone of one export builds the same `build/GRUNTZ.EXE`, wherever it is
and whenever it runs: the compiler sees the project as drive `G:` of its own
prefix, with its clock standing still. Both reach the objects otherwise. cl 5.0
orders some COMDATs (RTTI records, the thunks of vtables) by the addresses
of its own allocations, which the length of the source's path moves, and the
name of an unnamed namespace holds the path and the time of the compile.

So does every other text the preprocessor reads in front of a class
([what moves them](../vc5/comdat-order.md)): the definitions in `rva.h`, its
name, the conditions on Clang. A label in front of a function costs nothing. The
clean source does without these, so its objects hold what the reconstruction's
objects hold, and in some units cl writes type records, vtables or their thunks
in another order. The object's symbol table follows, and the linker takes two
more orders from it: that of jumps whose names share a bucket, and that in which
members of the libraries arrive.

Lines count as well, in a unit with a precompiled header. cl merges the header's
inline functions with the unit's own by their offsets in two streams, and those
of the unit grow with the numbers of its lines. Without its comments a unit can
have such a function one place later.

`--verify` therefore checks three things, in the project's own Nix shell. It
builds the project and runs `gruntz link` here, and then:

1. **The objects.** Every object has to be the reconstruction's: the same
   sections, bytes, relocations with their referents, and symbols. Type records,
   vtables and adjusting thunks may stand in another order. In a unit with a
   precompiled header its shared inline functions may stand elsewhere among the
   unit's own, and both keep their order. Everything else keeps its place
   (`gruntz.clean.objects`).
2. **The link.** The project links the reconstruction's objects
   (`build.py --objects build/objdiff/base`), and that image has to be
   `GRUNTZ.candidate.EXE` byte for byte.
3. **The image.** The project's own image has to be the candidate, or the same
   things in another order that these causes explain (`gruntz.clean.images`).

For the third the maps of the two links cut both images into things: what
stands from one symbol to the next, and each jump of the linker's table. Both
images need the same things; each thing needs the same bytes, with every
address counted as the thing it leads to. The functions and data that belong to
one object have to stand in the same order; type records, vtables, thunks,
shared inline functions and strings, jumps and whole library members may not.
The relocation table names every absolute address, so none is missed. Imports,
resources and the headers have to be the same bytes, but for the lengths of the
sections, which the padding between two things moves. The report counts what
moved, and names it where it is little.

The files exported have to be those of the checkout: a clean one at `--ref`, or
`--working-tree`. It does not launch the game or claim gameplay verification.
From the output directory, the build is:

```sh
nix develop path:. -c python3 build.py --jobs 4
```

Source changes rebuild their objects; header, build-support or toolchain-path
changes invalidate all objects. Resources, archives and import libraries are
rebuilt on each invocation. A unit that `link` does not name is linked last and
printed. The current compiler, MFC and DirectX APIs remain part of the
source base; compiler modernization and platform porting are subsequent work.

To build and play from the exported source directory:

```sh
nix run path:. -- --data "/path/to/your/Gruntz"
```

Nix supplies Wine, gamescope, the compiler and the real runtime DLLs. The game
folder must contain `Gruntz.REZ`, `GRUNTZ.VRZ`, and `LARGE.FNT`, `MEDIUM.FNT`,
`SMALL.FNT`, `TINY.FNT`. Its path is remembered; later launches need only
`nix run path:.`. Each launch builds first, then installs the compiled EXE in
`build/game/game/`, preserving saves. A separate game Wine prefix and CDROM
mapping use the compiled EXE; no retail EXE is needed. The shared gamescope
runner integer-scales the 640x480 Wine desktop and cleans up Wine on exit.
