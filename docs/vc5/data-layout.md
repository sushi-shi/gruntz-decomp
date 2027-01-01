# Data layout: how cl 5.0 orders a unit's globals

`cl` runs the front end (`c1xx.dll`) and then the back end (`c2.exe`). The
front end decides the order in which data definitions reach the back end; the
back end assigns section offsets in arrival order. Three mechanisms follow.

| definition | section | order inside the unit's block |
| :-- | :-- | :-- |
| constant, non-zero initializer | `.data` / `.rdata` | definition order |
| no initializer, or a dynamic one (constructor, call) | `.bss` | the symbol-table walk below |
| constant zero initializer (`int g = 0;`, `T* p = NULL;`, `char s[N] = {0};`) | `.bss` | after every walked symbol, in definition order |

An initialized definition is streamed at the point of definition, so its order
is the source order. An uninitialized one has no such record: it is emitted
only by the front end's walk over the global scope's symbol hash table at the
end of the translation unit. Its position is therefore a function of its
**name**, not of where it is declared.

A C translation unit is compiled by `c1.dll`, where an uninitialized global is
a tentative definition and becomes a COFF COMMON that the linker places.

## The walk

```text
h = 0
for c in name:  h = h*4 + (h >> 4) + c          (32-bit, over the name's bytes)
check16 = (h >> 16) ^ (h & 0xFFFF)
bucket  = check16 & 0x3FF                       (the global table has 1024 buckets)

insert:  symbol.next = table[bucket];  table[bucket] = symbol
walk:    for bucket in 0..0x3FF:  for symbol in chain:  emit
```

- Buckets are emitted in ascending order.
- A chain is last-in, first-out: of two names in one bucket, the one declared
  later is emitted first.
- The slot is taken at the **first declaration**. An earlier `extern int x;`
  pins it; the later definition does not move it.
- Use order is irrelevant: the table has no move-to-front.
- Externs, statics, class statics and function-local statics share one walk.

In `c1xx.dll` (image base `0x10400000`) the identifier intern that computes
`check16` is at `0x1040e132`, the scope-table insert at `0x1040b2b6` and the
end-of-unit walk at `0x10403ea6`.

### Which name is hashed

| datum | object symbol | hashed bytes |
| :-- | :-- | :-- |
| file-scope global | `?g_count@@3HA` | `g_count` |
| file-scope `static` | `_s_table$S123` | `s_table` |
| class static | `?s_m@CFoo@@2HA` | `?s_m@CFoo@@2HA` |
| static in a non-inline function | `_?zed@?1??b@@YAXXZ@4HA$S171` | `?zed@?1??b@@YAXXZ@4HA` |
| its dynamic-init guard byte | `_?$S1@?1??c@@YAXXZ@4EA$S178` | `?$S1@?1??c@@YAXXZ@4EA` |

The type and linkage of a file-scope symbol never enter the hash. A class or
function-local static is interned under its decorated name, so the class, the
enclosing function's signature and its lexical scope number all take part.
`c2` adds the leading `_` and the `$S<n>` suffix afterwards.

The number in a guard byte's hashed name (`$S1` above, `$S217` for a file-scope
static) comes from one counter that also numbers the `_$E<n>` helpers. It is
not [the count of names](names-in-front.md):

| in front | adds |
| :-- | --: |
| a static data member of a class, defined or not | 1 |
| a static object with a constructor; also with a destructor | 3; 5 |
| a function, type, enum, nameless union, variable, `<windows.h>` | 0 |
| `<afxwin.h>`; `<afxcmn.h>`, `<afxext.h>`, `<afxdisp.h>` behind it | 115; 25, 43, 5 |
| `<afxole.h>` behind `<afxwin.h>` (it reads `<afxext.h>`) | 86 |

So the place of a guard byte in retail's `.bss` tells how many of these stood in
front of it, as far as the names of its neighbours are right.

A namespace-scope global lives in the namespace's own table. Its members are
emitted together, at the position the namespace's identifier takes in the
global walk; the size of the inner table is not established.

A static in an **inline** function is not placed by the unit at all: it is a
COMMON (uninitialized) or a COMDAT `.data` section (initialized), and so is its
`??_B` guard. The linker chooses the address. Those rows live in
[data_compgen.tsv](../../config/retail/data_compgen.tsv); see
[data attribution](../matching/data-attribution.md).

## Alignment

`c2` aligns each object as it arrives, with a per-section ratchet that starts
at 4:

```text
double / __int64                 8
any other scalar                 4     (a char takes a 4-byte slot)
array or aggregate, size > 8     8
array or aggregate, size < 4     4
array or aggregate, 4..8 bytes   8 if the section already holds an 8-aligned object, else 4
```

No padding follows the last object. `gruntz.delink.data_manifest.obj_align`
implements the rule. The ratchet depends on emission order, which for `.bss` is
the walk over the original names; do not turn the rule into a test on absolute
addresses.

## Checking names: `gruntz verify bss-order`

The retail address order of a unit's `.bss` globals tests their names: a
reconstructed name that hashes into the wrong bucket predicts the wrong order.

```sh
gruntz verify bss-order                     # summary, then every failing unit
gruntz verify bss-order --unit savemgr     # one unit, including what is not judged
gruntz verify bss-order --tsv build/bss-order.tsv
gruntz verify bss-order --gate              # exit 1 when a unit fails
```

It reads each unit's own object (`build/objdiff/base/<unit>.obj`) for the
`.bss` symbols the unit defines, the Model's data claims for their retail
addresses, and the `DATA()`-pinned definitions in the unit's source for their
initializers. A dynamic initializer is recognized by an `RVA_DYNINIT` pin on the
global or by a guard byte in the same function.

A unit is judged only if the rule reproduces the order `cl` gave its own
object. The judged globals are then listed in retail order:

```text
== <unit>  (<source>)  4 judged, 1 out of place
     retail  rva         pred  bucket  how   name
          1  0x00240010     1  0x0081  walk  g_first
   *      2  0x00240014     4  0x03c9  walk  g_misnamed
          3  0x00240018     2  0x014d  walk  g_second
          4  0x0024001c     3  0x0051  init  g_zeroed
```

`pred` is the rank the names predict, `how` is `walk` or `init` (the
zero-initialized tail), and `*` marks a global outside the longest run that is
already in order. `--tsv` writes one row per global: `unit`, `name` (the object
symbol), `hashed_name`, `rva`, `retail_rank`, `predicted_rank`, `fits`
(`yes`, `no` or `not-judged`), `bucket`, `emit` and `note`. Without `--gate`
the verb always exits 0.

A marked `walk` global has one of these causes:

- its name is not the original name;
- the original defined it with a zero initializer, so it belongs to the tail;
- for a class or function-local static, the class, the function signature or
  the scope number differs;
- it is not part of this unit's contribution.

A marked `init` global means the definition order of the zero-initialized
globals differs, or the original left it uninitialized.

### Testing a name

```sh
gruntz verify bss-order --unit savemgr --candidates g_previewImage=g_preview,g_previewDib
gruntz verify bss-order --candidates s_dirA=g_a s_dirB=g_b s_dirC=g_c
```

`NAME` is an identifier, a hashed name or an object symbol. For each
alternative the verb prints the bucket window left by the in-place neighbours
and `fits`, `ties` or `no`. An alternative for a class or function-local static
replaces only the identifier; one that starts with `?` is taken as the whole
decorated name.

A window is only as good as the neighbours' names. Given several `NAME`s, the
verb also judges the units with the first alternative of each applied
together, which is the test to use for statics that share a header.

### What is not judged

Nothing below is counted as a pass; the summary and the TSV carry the reason.

| case | why |
| :-- | :-- |
| same bucket | the order is set by first declaration; the pair is reported with whether our object agrees with retail |
| compiler-numbered name (`$S<n>`) | the ordinal depends on everything declared before it |
| namespace scope | the inner table's size is not established |
| COMDAT section, COMMON | the linker places each on its own |
| no retail address, or several | the symbol cannot be joined to one claim |
| non-zero retail bytes | the original initialized it |
| apart from the unit's retail block | the unit spans more than twice its own object's block and most of another unit's globals lie between: not one contribution |
| C translation unit | a different front end |
| the rule does not reproduce our own object | an initializer or scope the model reads wrongly |
| fewer than two judged globals | nothing to order |

Three limits are structural.

- A unit that stands for several retail objects is judged as one block. Each
  retail object walks on its own, so such a unit shows several ascending runs
  and fails without a wrong name.
- A unit whose judged globals are all zero-initialized fits by definition
  order alone and tests no name.
- Only order is compared: a gap between two globals in retail is not examined.
