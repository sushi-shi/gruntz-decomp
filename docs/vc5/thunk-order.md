# The jump table: the linker's order of function names

Retail is an incremental link. `.text` begins with a table of five-byte jumps,
one for every external function of the command-line objects, and every call
between objects goes through it. link 5.10 writes the jumps in the order of its
table of external symbols, a hash table keyed by the whole **decorated** name.
A function's slot in retail therefore bounds the hash of the name it had:
class, method, calling convention, constness, access, return and parameter
types.

`gruntz verify thunk-order` ([thunk_order.py](../../scripts/gruntz/verify/thunk_order.py))
implements the rule, proves it on our own link, and tests our names with it.

## The rule

Read from `link.exe` 5.10.7303: lookup and insertion at `0x430e20`, the hash
at `0x430e47`, the split of a bucket at `0x430f60`, the walk at `0x431160`.

```text
h = 0
for each byte c of the decorated name, as a signed number:
    h = h + (h ^ (h >> 1)) + c * 0x40001          (32 bits, the shift unsigned)
h = h mod 0x1eca9d3b

N = 1024;  before each lookup, while symbols * 16 / N, rounded down, is above 48:
    N = N + 1                                     (one split a lookup)
B = the largest power of two that is not above N
bucket = h mod 2B;  if bucket >= N: bucket = bucket - B
```

- The table is walked in ascending bucket. A new name goes to the head of its
  bucket and a split keeps the order, so in one bucket the name met last comes
  first.
- An object's symbol table is read twice: the external symbols it defines are
  entered first, then the ones it refers to, weak externals among them, each in
  table order. `/include:` names come before both. Objects follow in link
  order, then the entry point, then library members as they are loaded.
- A jump exists for each external function defined in a command-line object and
  for each weak `??_E` that stands for a `??_G`. A library object's functions
  and `static` functions have none.

## The proof

`gruntz.graph.archives` replays the whole link, so the order in which the
linker met every external name is known for our own candidate. With the rule
above that gives a complete predicted table, names in one bucket included,
from the objects alone. The verb compares it with the table in
`GRUNTZ.candidate.EXE` slot by slot and prints the result first; every slot
has to hold the predicted function. Run `gruntz link` first, or the comparison
is refused as stale.

## The test on retail

Retail's table is bounded by names nobody here chose:

- `??1C@@UAE@XZ`, `??_GC@@UAEPAXI@Z` and `??_EC@@UAEPAXI@Z` of each class `C`
  that retail's RTTI names;
- functions the toolchain's own libraries define under the same decorated name
  (the copies of MFC and CRT inlines the game's objects carry).

All of them stand in ascending bucket for a small range of table sizes, which
also gives retail's number of external symbols: about `N * 49 / 16`.

For any other function the nearest proven names before and after its slot give
an interval of buckets. The name fits when its bucket lies inside, ends
included, for a possible table size. With `--bounds fitting` the names of ours
that stand in one ascending order with all proven names bound it too
([narrow slots](../tooling/image-diff.md#narrow-slots)); a miss is certain only
between proven names.

- **A miss is certain.** The decorated name is not the original. Any part of
  it can be the wrong one: the class, the method, a parameter's class or enum,
  `int` against `long`, `public` against `protected`, a missing `const`.
- **A hit is evidence, not proof.** `chance` is the share of all buckets the
  interval holds: the probability that an unrelated name fits. It differs from
  slot to slot, and the summary prints the sum over all judged functions next
  to the hits, and the rate measured by putting our names on other functions'
  slots.
- **Overrides decide.** The overrides of one virtual share name and signature
  and differ in the class, which RTTI proves. A name that fits all of six
  slots at half a percent each is settled; one that fits none of them is wrong
  in all.
- **Close signatures land close together.** The last letters of a name move
  its bucket a little, so a wrong parameter type can fit some of the slots.
  Take the signature that fits all, and compare it with the related methods.

- **Word lists work on families.** With four or more overrides a search over
  hundreds of thousands of names gives the original and nothing else, so a
  method's lost name can be found if its words can be guessed
  ([`--words`](../tooling/image-diff.md#a-word-list), or `--signatures F
  --names FILE` for one family). A name whose letters lead the hash to the
  same state fits everywhere too (`Exit` for `Init`): the meaning decides.

## Not judged

| reason | meaning |
| :-- | :-- |
| library object | the unit is a `lib` row of `config/retail/link_order.tsv`: no jumps |
| internal linkage, or not emitted by its own object | `static`, or another object's copy was kept |
| external in our object, but retail has no jump to it | our linkage is wrong; `--gate` fails on it |
| no name is claimed for its target | the function has no label |
| several jumps lead to its body | more than the `??_G`/`??_E` pair |

None of them counts as a fit. Names with compiler ordinals (`$E<n>`) are
static and never have a jump.

## Limits

- The order inside one bucket also needs the order in which the original
  objects mentioned names, so a name that shares a proven name's bucket is
  taken as fitting and marked. Our own link's order is nearly the original's,
  and `--pairs` reads the table with it
  ([contradictions](../tooling/image-diff.md#names-that-exclude-each-other)).
- The table says nothing about names that leave the decorated name alone:
  parameter names, locals, fields, macros.
- A function whose name cannot be found keeps its semantic name. The table is
  no reason to invent one that hashes right: the
  [exact link](../tooling/exact-link.md) tells the linker a stand-in, in copies
  of the objects.
