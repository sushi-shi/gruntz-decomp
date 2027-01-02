# The exact link

`gruntz link` is the stock linker with nothing but our objects: the measure of
the source. It does not write retail's image yet, and part of the reason is
not in any function: the linker orders the jump table by the functions'
names and the compiler orders the uninitialised variables by theirs, and most
of those names are ours.

`gruntz link --exact` is a second link, never the default. The same linker on
the same line reads **copies** of the objects to which a generated table is
applied, `config/exact/link-marks.tsv`, and writes
`build/exe/GRUNTZ.exact.EXE`. It answers two questions at any time: how far is
the image from retail once the told part is told, and how much is told?

Two rules keep the table honest:

- **Structure that is recovered goes into the source and shortens the table.**
  A name, a definition in its file, a zero initialiser, an inline member in
  its header: when it is found, its rows go away at the next `--write`.
- **What only fits the bytes goes into the table, not into the source.** No
  fake declaration, no fake storage, no invented name.

```sh
gruntz link                                     # first: the table is made from its image
gruntz exact marks --write                      # the table made again
gruntz link --exact                             # the told link
gruntz verify link-tier --segments --exact      # how far its image is from retail
gruntz verify link-tier --segments --exact --things   # and what is left, thing by thing
gruntz link --matched                           # the same image as if every function matched
gruntz verify link-tier --segments --matched --things # what then still differs
gruntz exact marks                              # every row right, needed, none missing? rc 1 if not
gruntz exact marks --kinds order --limit 0      # every finding of one kind (40 of each otherwise)
gruntz exact marks --source                     # what no row can say: work for the source
gruntz link --exact --kinds thunk               # only these kinds of rows (thunk, bss, order, mention)
```

After a change of the source: `gruntz link`, then `gruntz exact marks`. It
names each row that is stale, wrong or no longer needed and each that is
missing. Never edit the table by hand, and on a merge conflict write it again.

## What is changed in a copy

The base objects are not written. `build/exact/obj/` holds a copy of each, and
in a copy only the object's own tables change:

| kind | what is told | in the copy | what makes a row unnecessary |
| --- | --- | --- | --- |
| `thunk` | the slot of a function in the jump table | the symbol gets letters behind its name that hash into retail's slot, in every object that defines or mentions it | the original name (or retail's number of external symbols) |
| `bss` `bucket` | where an uninitialised variable stands in its object | the offset of its symbol in `.bss` | the original name; for a guard byte, the number of declarations in front |
| `bss` `room` | how much storage lies between it and the next one | the offsets behind it and the length of the section | the unused statics of the original |
| `order` | where a block of sections stands: inline members, deleting destructors, type records | the order of the section headers | for a function, the place of its body and of what first needs it: headers, class order, precompiled header; for a type record, the original declarations in front of its class ([the rule](../vc5/comdat-order.md)) |
| `mention` | the order in which an object mentions what it does not define, where that decides in which order the members of a library arrive | the place of a record in the symbol table, and its number in the relocations | the place of what mentions it: a function, or the record of its class |

No contents of a section changes, and every relocation keeps its site, its type
and the symbol it names. `gruntz.exact.apply` compares both before and after
and refuses a copy in which they differ. The
function names a stand-in replaces leave no byte in the image: retail has no
exports and no debug directory. With an empty table the exact link writes the
candidate, byte for byte.

## The columns

| column | |
| --- | --- |
| `kind` | `thunk`, `bss`, `order` or `mention` |
| `unit` | the object the row is about; `*` for a static that several objects have (a header's, or file statics of one name) when one bucket is right in all of them. Where one of them needs another, each object has its own row. A thunk row names the function's owner and applies to every object |
| `rva` | where retail has the thing |
| `name` | the function's decorated name; the variable as the compiler hashes it; the section as `section name:first symbol`; the undefined symbol |
| `last` | `order`: the last section of the block, `-` for a single one |
| `behind` | `order`: the section the block stands behind, `-` for the front; `mention`: the undefined symbol it stands directly behind |
| `told` | `thunk`: what follows the name in the copies; `bss`: `bucket` or `room` and a number |
| `why` | what would make the row unnecessary |

Names are written without the numbers the compiler counts up (`$S12`, `$E3`),
so a row survives an unrelated edit of its unit. `$S#2` is the second guard
byte of the object, `.text:_$E#3` the third section of that name.

## How each kind is derived

**`thunk`** ([thunks.py](../../scripts/gruntz/exact/thunks.py)). Retail's table
is known slot by slot. `gruntz.graph.archives` replays our link and gives the
size of our table and the order in which the linker meets every name, which
decides inside a bucket ([the rule](../vc5/thunk-order.md)). The names that
stay are the heaviest run of our names whose buckets rise as retail's slots
do: names the toolchain's own objects mention can never be given up, proven
names nearly never, then names that fit, the more the more classes share
them. Every other function gets a stand-in between its neighbours. A
stand-in's bucket does not change while the table has up to 8,192 buckets,
and a stand-in that is still right is kept, so an edit changes the rows it is
about and few others.

- A function whose name fits has no row. Some names fit the proven names
  around them and not each other: one of each such pair has a row that says
  so.
- A proven name can have a row, too: our table has more buckets than
  retail's because we have more external symbols, and a few names wrap around
  elsewhere.

**`bss`** ([variables.py](../../scripts/gruntz/exact/variables.py),
[storage.py](../../scripts/gruntz/exact/storage.py)). The copy is laid out again
from the objects alone: the variables in the compiler's order, each at the next
multiple of its alignment. Without a row this gives every one of our objects
back unchanged. A `bucket` row puts a variable where a name of that bucket
would stand (`0x400` is the first variable with a zero initialiser); a static
that several objects have gets one bucket for all of them, chosen so that the
table is shortest, unless one of them needs another. Names that no object has
together are solved apart. The same objects give the same table on every run,
so the check finds nothing right after `--write`.
A `room` row says how far the next variable is. Behind the last one it is
computed from the next object: link.exe leaves a fifth of each section of a
command-line object free behind it, so the length is known to some six bytes
and the row has the least.

**`order`** ([sections.py](../../scripts/gruntz/exact/sections.py)). The sections
of one name in an object are compared with the places the segment report finds
for them in retail, and the fewest blocks are moved. The exception parts of a
function follow it.

**`mention`** ([mentions.py](../../scripts/gruntz/exact/mentions.py)). link.exe
loads the members of a library in the order in which the objects' symbol tables
ask for them ([the search](../vc5/linker-flags.md#how-link-510-searches-libraries)).
The members one object of ours gets from one library in one visit are compared
with the places retail has them at; where the order differs, the object asked
in another order, and its symbol moves. What another object asked for first is
no row: the source has to mention it there.

## What the table cannot say

`gruntz exact marks --source` lists it; all of it is work for the source:

- **Things retail has in another object.** link.exe takes the objects one
  after the other, so a function, string or variable that stands among another
  object's things was defined there, or was inline there and not in ours, or
  a function there calls it that holds it expanded in ours. Where
  an object's things stand on both sides of another object, the two are one
  file in retail.
- **A variable longer than retail's.** The report says how long it can be.
- **A missing file.** Where retail leaves exactly a free fifth between two of
  our variables, an object ends there.
- **Unread storage** is told as a room, and listed with the number of bytes:
  the unused statics of the original leave exactly this.

Changed bytes inside a function are never told. A function below 100 is work
for the matching lanes, and while one has another length than retail's,
everything behind it in the image stands elsewhere.

## Reading the distance

Both segment reports end with the same table
([link_distance.py](../../scripts/gruntz/verify/link_distance.py)):

- **At the same place**: byte *n* of a segment against byte *n* of retail's.
  This is what has to become 0. Until the last function has retail's length,
  nearly all of it is matching code that stands a little elsewhere (`moved`)
  and the addresses of such code (`address`).
- **Thing by thing**: each function, string, table and variable against its
  partner wherever the two stand, its addresses by what they name. This is
  what is left to do: bytes of functions that do not match (`unmatched`),
  things out of retail's order (`order`, with their padding), padding of
  another length (`size`) and things only one image has (`other`). `--things`
  lists them.

`.bss` has no bytes in the file; its row counts storage. `.reloc`, `.idata`,
`.rsrc` and the headers follow from the rest once their entries are the same.

The verdict line says both with the number of rows told. The table shrinks by
itself, so the two numbers to watch are the bytes thing by thing and the rows.

## As if every function matched

While a function has another length than retail's, everything behind it stands
elsewhere, and the exact image cannot say whether anything else is wrong.
`gruntz link --matched` answers that
([matched.py](../../scripts/gruntz/exact/matched.py)). It takes the objects of
the last exact link and puts into every function that is not retail's yet
retail's bytes, the names its fields refer to and its exception parts. The
inline functions that only such a function calls come and go with it, and the
symbols it mentions stand where cl would write them. The result is an image of
its own, `build/exe/GRUNTZ.matched.EXE`. What it has different from retail is in
no function: a table of a wrong length, a definition in another place, an
object that arrives elsewhere, exception tables of a function whose code is
right. Nothing of it goes into a source, a score or another link.

A function that scores 100 can still differ there: objdiff compares code, and
the unwind tables and funclets of a function are not part of its score. The
matched link hides the same fault below 100, where it takes retail's tables.
`gruntz verify eh-data` compares the tables of every function without a link
and says what differs; `gruntz walls eh <function>` shows them side by side.

## Limits

- The table is for one state of the source. A renamed function, a new global
  or another header makes some rows stale; `gruntz link --exact` names the
  ones no object has, `gruntz exact marks` all of them.
- A row is no finding. A stand-in says nothing about the original name, and a
  told bucket only bounds it: search names with `gruntz verify thunk-order` and
  `gruntz verify bss-order`.
- The order of sections rests on the pairs of the segment report. An item it
  cannot pair has no place and stays where it is.
- Nothing of this is in the clean source tree.
