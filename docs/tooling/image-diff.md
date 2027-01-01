# Candidate-image checks

Per-function COFF comparison does not establish that the linked program has
correct placement, references, startup, or behavior.

Inside `nix develop`:

```sh
gruntz link
gruntz verify link-tier
gruntz verify link-tier --census
gruntz verify link-tier --segments [--exact|--matched] [--things] [--tsv DIR] [--top N]
```

## The gate

The implementation is [link_tier.py](../../scripts/gruntz/verify/link_tier.py).
It reads the candidate EXE/map produced under `build/exe/` and checks:

- unresolved externals and pre-link symbol closure;
- candidate versus retail section sizes and missing sections;
- linked bytes of functions scored exact, paired through symbols and the
  link-assigned addresses, with relocation masking.

The section-only view (`--census`) is a size census, not a proof of byte or
semantic equality. A masked address field also does not prove that its target
is correct. Inspect ordered referents and the applicable data/ABI checks when
identity matters. See [data attribution](../matching/data-attribution.md).

The link tier is opt-in. A regular `gruntz build` does not certify a candidate
image, and an exact object function does not certify all its callers.

## The jump table as a test of names

Every slot of retail's incremental jump table bounds the decorated name of the
function it leads to ([the rule and its proof](../vc5/thunk-order.md)).
`gruntz verify thunk-order` reports which of our names fit:

```sh
gruntz verify thunk-order                          # proof, totals, worst units and classes
gruntz verify thunk-order --unit gruntzapp         # every function of one unit
gruntz verify thunk-order --class CGruntzApp       # every function of one class
gruntz verify thunk-order --tsv build/thunk-order.tsv
gruntz verify thunk-order --gate                   # rule, proven names and linkage only
```

A listing row reads `verdict rva bucket in low..high chance name`: `fits`,
`OUT`, or `rtti`/`library` for a name that is proven otherwise. `chance` is the
probability that an unrelated name would fit that slot. A function without a
jump is listed with `-` and the reason.

### Narrow slots

`--bounds fitting` bounds each slot by our own names as well, where they stand
in ascending order with all the proven ones. That leaves a slot about a fifth of
its buckets. It works with every report and search of this page except `--gate`:

```sh
gruntz verify thunk-order --bounds fitting --top 0          # the suspects too
gruntz verify thunk-order --bounds fitting --class CPlay
gruntz verify thunk-order --bounds fitting --words words.txt --class CPlay
```

- A name that fits by chance and is wrong would be a wrong bound. So only the
  longest run that holds every proven name counts, a name that could be
  exchanged for its neighbour bounds nothing, and a function never bounds its
  own slot, nor do functions that one search changes together.
- A row shows both chances, `chance` for the narrow slot and `wide` for the one
  between proven names, and what the verdict rests on: `rtti`, `library` or
  `ours` for the name below and above it.
- `suspect` is a name that fits the wide slot only: it or a neighbour it
  contradicts is wrong. `OUT` is refuted by the proven names alone; its row
  shows the wide interval.
- The summary lists every suspect with the names it contradicts and their review
  verdicts. Against one name either can be wrong; against several that agree
  with each other the suspect is. It also lists the names reviewed as proven
  that are out of place, with the type of the signature that is still ours.

### Names that exclude each other

Inside a bucket the name the linker met last comes first. So where a jump's
function was met later than the one of the jump in front of it, the bucket has
grown between the two, whatever they are called, and the jumps between two names
say how far apart their buckets are at least. `--pairs` lists every two names
that each fit and stand too close, or the wrong way round:

```sh
gruntz verify thunk-order --pairs                         # the name in most pairs first
gruntz verify thunk-order --pairs --class CMultiStartDlg
gruntz verify thunk-order --pairs --candidates 0xd9240=StartWarning
```

- One of the two names is wrong: the one that stands in several pairs, or
  against a proven name. Run it on each candidate before adopting it. A name
  without a pair is not confirmed: of 400 random names that fit the narrow slot
  of a function, 86 showed one.
- The order is the one in which our own link meets the names (`gruntz link`
  first). Where the original's objects mentioned a symbol in another order, a
  pair of right names can show; a few proven names do.

### Other names

To test another name for one function, given as its rva, its decorated name or
`Class::Method`:

```sh
# the interval, and what retail has in the slots around it
gruntz verify thunk-order --window CGrunt::Select
# other names: a decorated name, a method name, or Class::Method
gruntz verify thunk-order --candidates 0x8c570=OnKey,CState::KeyDown
# another signature, decorated by cl with the types of the unit's headers
gruntz verify thunk-order --try 'CState::OnKeyDown: virtual int CState::OnKeyDown(int, long)'
# search the signatures one or two types away from ours
gruntz verify thunk-order --signatures CState::OnKeyDown [--changes N]
# search a word list for the method's name
gruntz verify thunk-order --signatures CState::GetStateId --names words.txt
# a class, enum or function renamed wherever a decorated name mentions it
gruntz verify thunk-order --rename CArchiver=CFileStream
```

Two reports say where to look:

```sh
# classes whose functions fit as protected or private members
gruntz verify thunk-order --access [--class CPlay]
# our external symbols by kind, against the number retail's table can have held,
# and the globals no other object mentions
gruntz verify thunk-order --externals [--tsv build/externals.tsv]
```

A search prints up to forty hits (`--words`: twenty lines for a function) and
writes all of them to a file of `build/gen/thunk-order/` when there are more;
the output names the file.

`--candidates`, `--try` and `--signatures` also apply the change to every
function with the same method name and signature. One slot admits an unrelated
name about once in two hundred, so a search over thousands of names always
finds some: believe a search only where several classes share the member.
`--try` accepts `public:`, `protected:` and `private:` in front and takes the
present access otherwise; the class has to be defined in the unit's headers.

### A word list

`--words FILE` (one word a line, `-` for stdin) tries every word as the method
name of many functions and prints only the names that fit, each with its slot's
chance and how many functions of the same name and signature fit it too. Class
and signature stay as they are.

```sh
# every function of a class (or --unit U) that does not fit
gruntz verify thunk-order --words words.txt --class CCompConAI
# names made of a word: {Word} with a capital, {word} as listed
gruntz verify thunk-order --words words.txt --class CPlay --pattern 'Get{Word}' 'Set{Word}'
# chosen functions: all overloads of Class::Method, all classes of *::Method
gruntz verify thunk-order --words words.txt --functions '*::PostprocessState' --together
# one word for a pair: each function has its own pattern
gruntz verify thunk-order --words words.txt --together --functions 'CPlay::GetA=Get{Word}' 'CPlay::SetA=Set{Word}'
# other result and parameter types, constness and access as well
gruntz verify thunk-order --words words.txt --functions CPlay::Foo --signatures [--changes N]
```

With `--together` a word has to fit all `--functions` at once. With `--class`
or `--unit` the groups are each function that does not fit with its overloads
and, when it is virtual, its overrides; functions that stand alone are left
out. Functions of one signature vary it together.

The last lines compare the number of hits with the number unrelated names
would give. A class of forty functions yields a chance hit for every five
words, so a long list means something only for slots asked together. Names
that differ in their last letters fall close to each other: under
`--signatures` hits come in clusters, and a cluster counts as one.

## The segment report

`--segments` is a report, not a gate: it exits 0 and writes nothing unless
`--tsv DIR` names a directory for the detailed rows. It is implemented in
[link_segments.py](../../scripts/gruntz/verify/link_segments.py) on top of
[link_layout.py](../../scripts/gruntz/verify/link_layout.py), and compares the
candidate with retail segment by segment: `.text`, `.rdata`, `.data`, `.bss`
(the part of `.data` past its raw size), `.idata`, `.rsrc`, `.reloc`. In front
of them it compares the headers
([pe_header.py](../../scripts/gruntz/verify/pe_header.py)).

### Where candidate symbols come from

The link 5.10 map lists publics only, and every function is its own COMDAT.
`link_layout` therefore places each object section in the image: by a public
the map attributes to that object, by following the object's COFF relocations
into the linked fields (through an incremental thunk where the target is
code), and for `.CRT$X*` pointer tables by the one run of slots their targets
fit. Each placement is verified against the image bytes outside the
relocation fields. A COMDAT the map gives to another object is counted as
dropped; a section nothing reaches stays unplaced and is counted. Library
members are read from the archives the map's `Lib:Object` column names. A
member of an archive `gruntz link` built from our objects
(`build/exe/GRUNTZ.candidate.archives/`) is treated as its base object: it
keeps its unit and its `link_order.tsv` class.

### What is compared

- **Symbols.** Each byte of a segment belongs to the item that starts at or
  before it, so the footprints of a segment sum to its size and the size delta
  splits exactly into paired items, candidate-only items, and retail-only
  items. Paired footprints are split into own bytes and padding: in `.text`
  the trailing run of `0xCC`, elsewhere what follows the symbol's own extent.
  Padding is also totalled by how retail linked the owning unit (command-line
  object, pulled from a `.LIB`, toolchain library), from
  `config/retail/link_order.tsv`.
- **Order.** The paired items in candidate address order form a sequence of
  retail addresses; the longest increasing subsequence is what already has
  retail's relative order. The rest divides into items out of order inside
  their object and items displaced together with their object. `.text` also
  gets the unit sequence against `link_order.tsv`, the objects COMDATs were
  kept from, and the incremental thunk table (stub count, order, extra and
  missing stubs).
- **Content.** Paired items are compared with every linker-rewritten field
  masked: each image's own `.reloc` sites and the rel32 fields named by the
  object's COFF relocations. For byte-equal pairs the target of each masked
  field is resolved in both images; `referents differ` means a field names
  something whose partner is something else. A field that addresses outside
  its symbol (one past the end of an array, an element before its start) is
  resolved through the addend the candidate's object stores, so it names the
  same symbol at the same distance and not the neighbour each image happens to
  place there. A differing COMDAT function is checked against the copies
  other objects offered.
- **Headers.** The MS-DOS stub, every field of the PE header and the section
  table, and the `Rich` block. A field that restates a segment's size or
  place is told from one that differs on its own. The `Rich` block counts the
  objects of the link by the tool that wrote them (`product/build` of their
  `@comp.id`, `0/0` for objects without one): a parts list of the link line. A
  count of a product retail does not have names a wrong library.
- **Tables.** `.idata`: descriptor order, import order per DLL, IAT slots.
  `.rsrc`: the resource tree leaf by leaf, equal or the first difference.
  `.reloc`: site counts per segment and sites inside paired items.

The summary gives, per segment, the size delta and the share of retail bytes
(table entries for the last three segments) that is paired, in order, and
equal. The distance table behind it gives the bytes that differ, once at the
same place of each segment and once thing by thing, with their cause
([how to read it](exact-link.md#reading-the-distance)).

`--things` lists the rows behind that second reading, one line for each thing
and reason: everything except the functions that do not match, or the causes
named (`--things unmatched,order,size,other`). With `--tsv` all rows are in
`things.tsv`.

`--exact` reads the image of `gruntz link --exact`, whose objects were told an
order ([the exact link](exact-link.md)). Its stand-in names are shown as the
names they stand for. `--matched` reads the image of `gruntz link --matched`, in
which every function that does not match yet has retail's bytes
([why](exact-link.md#as-if-every-function-matched)).

### How items are paired

Retail items are the model's claims, the EH groups carved from retail, and the
string, RTTI, vtable and FP-pool identities of
`build/gen/delink_data_manifest.tsv`. Pairing runs in this order, and the
report counts each kind:

1. a public name carried by exactly one item on each side;
2. the `$E` helpers behind the `.CRT$XCU` slots: when both startup tables fill
   the same slots, slot by slot, otherwise by the `xcu:` evidence of
   `link_order.tsv`. Inside one object two initialisers can stand in another
   order. A pair is kept when its bytes and what it references agree;
3. the target of a masked field of a byte-equal pair, and the siblings of a
   byte-equal symbol at the same distances inside one non-COMDAT section or
   one library member;
4. import thunks (`jmp [slot]`) that jump to the same import of the same
   DLL, each image's slots read from its own import table. Retail's thunks
   have no census row and are carved here;
5. TU-local names by (unit, ordinal-free name), and names claimed more than
   once, in address order;
6. what stands beside the same paired neighbour in both images, when its bytes
   and everything they name agree: a library routine nobody calls, a table
   behind a string.

A retail address with no census row is carved out when a reference lands
there. Unpaired census rows inside the byte-equal extent of a candidate symbol
are treated as interior addresses of that symbol. An unnamed retail data row
that no relocation points into counts as padding, and rows that fill exactly
the room our image has behind the same item are that room.

### Reading it

- A **stale candidate** (a base object newer than the image, or gone) is named
  on the first line. Sections of such objects are placed only where the image
  still holds their bytes, so the figures for those units are not a reading of
  the current tree. Re-run `gruntz link` first.
- `claim conflicts` are TU-local retail claims whose name matches a candidate
  symbol that the code's references pair with another retail address.
- `retail names claimed at several addresses` are census labels reused for
  look-alike routines; a referent that differs on such a label points at the
  label, not at the source.

### Limits

- Retail has no map. Its items are only as fine as the censuses and claims;
  an unclaimed retail routine that nothing byte-equal references stays inside
  the footprint of the item before it.
- Zero-filled storage has no bytes: `.bss` pairs are judged by size, and
  padding there cannot be told from unused storage.
- A pair made by reference inherits the correctness of the pair that
  references it. Identical routines (for example two byte-equal library
  functions) are told apart only by who references them.
- Order is measured on paired items. It does not say which link line or
  library layout would reproduce retail; see
  [candidate linking](../vc5/linker-flags.md).
- Import-library members and the candidate's `.idata` contributions are not
  placed as sections; `.idata` is compared through the import directory.

Old whole-image percentages and per-function worklists were generated by retired
instruments. They are available through Git history, not maintained here.
