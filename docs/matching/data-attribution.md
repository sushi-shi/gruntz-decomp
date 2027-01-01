# Data attribution

Retail bytes and ordered relocation targets are the authority. Source claims,
delinked objects, and generated PDBs are models; matching a synthesized data
section is not independent proof of original storage or ownership.

## Identity and source pins

Declare real storage once in its evidence-backed owner. `DATA(rva)` records
semantic identity; it does not force a linker address. Use the actual type,
initializer, storage duration, and linkage. An interior address belongs to the
owning object, not a second overlapping global.

Compiler-generated identities should come from the automatic oracles:

- String literals require a referenced retail address, the full payload
  including the terminator, and agreement with the COFF section in every
  contributing unit. A read-only wide string can start with the same two
  bytes as a short writable literal. For same-section duplicates, a
  zero-addend COFF DIR32 must agree in offset and ordinal with a PE HIGHLOW
  in an independently identified caller. Conflicting witnesses withhold
  the name. The CRT's absolute `__except_list` symbol consumes no HIGHLOW
  slot in either the literal or floating-point comparison.
- FP pool constants: payload and corroborated ordered relocation sites. Each
  side is read over its own extent, so a candidate that is longer than retail
  keeps its last constants; the two must have the same number of sites. One
  reference more or less names none of the function's constants, and then a
  constant that no other function corroborates needs a pin (below).
  A function address may point at a verified incremental linker jump
  to that exact function entry. An interior address or a data pointer
  must match directly. Decoded x87 scalar reads or explicit pins establish
  the literal width.
  Candidate alignment padding stays in the section layout, outside the
  literal's retail extent. Opaque references retain their byte-proved
  boundary span when no narrower extent is established.
- Dynamic initialization: `RVA_DYNINIT(rva, size, owner)` on the owning datum,
  not an `RVA_COMPGEN` pin on a volatile `_$E<n>` ordinal.
- An ambiguous literal or an FP slot without a corroborated referrer may need
  `DATA_COMPGEN(rva, value)`. This is a last-resort use-site pin, admitted only
  when the claiming TU emits the payload and retail has those bytes.

See [include/rva.h](../../include/rva.h) and the [label extractor](../../scripts/gruntz/retail_labels/source.py)
for the actual annotation contract. Removing a pin requires a real rebuild and
inspection of referent identity; a superficially unchanged score is insufficient.

## Qualifiers and memory protection

PE section flags establish the image's initial memory protection, not a unique
C++ declaration. Read-only placement and folded consumers support a `const`
model, but do not prove its exact qualifier, aggregate owner, or original cast
syntax. Corroborate those choices with source evidence and the complete consumer
family; distinguish observations from the reconstruction used to explain them.

A `const_cast` does not itself modify an object. Writing to an object originally
defined as const is undefined behavior; removing a const view of a mutable object
is a different case. If retail passes read-only storage as a write destination,
record the unsafe path rather than silently substituting writable storage. Such
a substitution changes behavior and must be identified as a bug fix rather than
source recovery. Static evidence alone does not establish whether that
path is reached or how a failing archive backend handles it.

## Header statics and COMMONs

[config/retail/data_compgen.tsv](../../config/retail/data_compgen.tsv) is distinct
from the `DATA_COMPGEN` macro:

- `class=common` describes header-inline local statics and their compiler guard
  bytes. No unique source TU owns the shared storage. Base-object COMMON tables
  must corroborate emission; a row with no emitting object is an error.
- `class=copy` identifies per-TU copies of header statics. The emitting TU is
  part of the identity.

These rows and those of
[config/retail/data_vtables.tsv](../../config/retail/data_vtables.tsv) hold
decorated names that no source line spells, so a rename in the source does not
reach them, and every function that refers to such a datum then reads as
mismatched. `gruntz verify unique-names` (normal tier) holds each name against
the symbols of the tree's objects and names the rows that are stale. Rename a
class together with its rows.

Do not manufacture a guard global or source alias to make the model bind.
Linkage and all emitters decide whether state is shared or per-TU.

## Startup order

After a build, run `gruntz walls initializers` to compare the constant stores
reached from the retail startup table and the raw objects' `.CRT$XCU` sections.
Use `--unit battlezdlg` to see the retail startup slot, helper address and object
offset for each pair. The check pairs each destination by unit and symbol,
then compares instruction bytes, relocation sites, field offsets and relative
initialization order within that unit. An include can emit these helpers even
when no function in its source file reads the static.

The check covers a direct jump to a sequence of constant dword stores into one
object. Calls, destructor registration and other initialization code need
separate inspection. Storage addresses alone do not establish declaration
order. A successful comparison leaves final storage placement and inter-object
link order open.

To inspect a linked candidate, run
`gruntz walls initializers --linked build/exe/control.EXE`. Supply the
companion map with `--map PATH` if it has another stem. The check compares
the C++ startup sentinels, the extent of `.CRT$XCU`, every occupied slot and
every zero gap. It follows each constructor and, where present, its exit
registration and destructor. Instruction bytes must agree after accounting
for HIGHLOW operands and direct call and jump displacements. The check
follows incremental thunks and verifies public map names and field addends
where available.

Private targets must stay in the same section and maintain a one-to-one
correspondence throughout the walk. This can catch two guards sharing a
byte. It cannot identify an otherwise unobserved private object or establish
final storage addresses. Use the raw-object comparison to check local symbols.

## Generated manifests and comparison copies

The [data manifest builder](../../scripts/gruntz/delink/data_manifest.py) writes
`build/gen/delink_data_manifest.tsv` and
`build/gen/delink_data_section_manifest.tsv`. It joins model identities,
retail storage evidence, and base-object section topology. Its module header
defines both schemas; do not maintain another schema copy here.

Shared COMDATs can legitimately contribute copies in multiple target objects.
Vtable/RTTI enrollment must follow emitted definitions and associations, not
assume every leader symbol is external and at offset zero. Ambiguous identity,
overlap, or unsupported storage evidence must not be resolved by guessing.

The [normalizer](../../scripts/gruntz/compare/normalize.py) and
[canonicalizer](../../scripts/gruntz/compare/canonicalize.py) create disposable
comparison copies. They handle compiler-private names, COMMONs, and authorized
relocation normalization; original objects remain available for auditing.
For paired functions, identical complete windows can prove that a larger
aligned COMDAT adds only unreferenced terminal NOPs. Comparison copies then
state the shorter window in COFF function-size metadata, preserving every
section byte and switch-table entry. Proofs are generated under the comparison
directory's `function_sizes/`; either input changing invalidates the proof.
Content equality alone does not make distinct semantic data interchangeable.

The enrolled data manifest can also prove that an exact one-past address of
one datum is the next datum's start. Normalization rewrites only DIR32
references whose unique definitions and adjacency agree in both that
manifest and the object's data section. It preserves the resolved section
offset, leaves definitions and other addends distinct, and records rewrites
under `data_boundaries/` in the comparison directory. Manifest changes
invalidate these disposable copies; missing evidence leaves the reference
unchanged.

## Checks

Run inside `nix develop`, after `gruntz build`:

```sh
gruntz verify unique-names
gruntz verify data-relocs
gruntz verify data-access
gruntz verify data-coverage
gruntz verify library-data-refs
```

Consult each command's help and [gate registration](../../scripts/gruntz/verify/tiers.py)
for its current scope. Final placement and linked references additionally need
the [candidate-image checks](../tooling/image-diff.md).

Do not infer original .data/.bss membership from delinked section percentages.
Retail's file-alignment tail can leave storage classification ambiguous.
Do not fill final-image gaps with fake arrays, infer extents from adjacency
without qualification, or split one object into overlapping definitions.

Historical experiments and score tables were removed from this document.
Use `git show b27b05deb:docs/matching/data-attribution.md` for provenance, not current
tool instructions.
