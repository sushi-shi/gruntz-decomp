# The order of COMDATs (VC5 SP3)

With `/O2` every function, vtable, type record and pooled string is a section
of its own, and `link.exe` keeps the sections of one name in the order the
object lists them. Two rules give that order. Functions follow the places of their bodies. Type
records (`??_R4` with its `??_R1`, `??_R2`, `??_R3`, `??_R0`) and the thunks of
vtables follow **addresses inside the compiler**, which everything declared in
front of a class moves: names, macros, the paths of the headers.

Read from `c1xx.dll` (SHA-256 `e27df3bb…d3d9`, image base `0x10400000`) and
`c2.exe` (`e75aecaf…5fae`, image base `0x400000`).

## Functions: the first one needed, in the order of the bodies

The front end writes every body to one stream: a function at its definition,
the inline members of a class at the end of the class. The back end keeps the
functions in a list ordered by the place of the body in that stream
(`0x4973d4`, insertion at `0x42054b`). To choose the next function it walks the
list **from the head** and takes the first that is needed (bit `0x20`) and not
done (bit `2`), at `0x4537a2`.

- A function of the `.cpp` with external linkage is needed from the start. An
  inline one becomes needed when compiled code or a written vtable refers to it.
- A header's bodies stand in front of the `.cpp`'s. So the inline functions a
  function needs follow it directly, in the order of their bodies and not of
  the calls; what those need comes next, by the same rule.

```cpp
inline int a() { ... }  inline int b() { ... }  inline int c() { ... }
int f() { return c() + a(); }     // object: f a c g b   (when none is expanded)
int g() { return b(); }
```

Without a precompiled header no path, macro or count moves this order. A
function out of retail's order has its body, or what first needs it, in
another place: another header, another order of classes, another member order.

### Behind a precompiled header: two streams, one comparison

The bodies of a precompiled header (`/Yu`, `/YX`) are in a stream of their own.
The list compares the plain offsets (`record + 0x56`, a file position; bit 0 of
`record + 0x6a` says which stream), and each stream counts from its own start:
the header's from the first line of the prelude, the unit's from 0 behind it.

- A header's function at offset *P* stands, once it is needed, in front of
  every needed function of the unit whose body begins behind *P* and behind
  every one that begins before it. In a unit with few bodies in front that is
  the end of the object.
- So what counts is the number of bytes of bodies in front: in the unit's own
  headers, in the `.cpp`, and for the header's functions in the prelude in
  front of them. Macros, typedefs, declarations and whether an inline function
  is used take no bytes themselves.
- The names in front count a little: a body holds the key of each name that it
  uses ([the counter](names-in-front.md)), and a larger key takes more bytes.
  One `v = 1;` takes 12 bytes where the key is near 163, 14 near 1,163, 16 near
  33,163 and 11 near 66,163. A header that brings the names behind it past
  32,767 moves every body behind them: `<afxext.h>` has 11 KB of bodies, and in
  front of the game's prelude it moves `CSprite::SetAni` by 15.

`gruntz walls inline-trace <unit> --order` prints the list with both offsets.

**What a body takes.** `void f() { g = 1; }` takes 56 bytes, a statement such as
`p[1] = 1;` 24. In it stand the line numbers: one for the opening brace, one for
the closing one and one for each statement. A line number takes one byte up to
127 and five from 128 on, so a body of *n* statements below line 127 of its file
takes `4 * (n + 2)` bytes more.

That is the whole effect of the length of a file. Blank lines on top of
`WorldMgr.cpp` move the offsets of its later functions so:

| lines | 1 | 2 | 10 | 50 | 100 | 200 | 300 |
| :-- | --: | --: | --: | --: | --: | --: | --: |
| bytes | 4 | 4 | 28 | 182 | 342 | 342 | 342 |

Once the whole file stands behind line 127 more lines change nothing. In the
194 units that are compiled from a precompiled header or make one, 200 lines on
top move the last function by 278 bytes in the median and by 750 at most. It
decides where two offsets are that close: in
`worldmgr` the header's `CObject::operator delete` is at 26,875 and the unit's
`CheckFooting` at 26,911, and 36 bytes are what the comment lines of our file
are worth, so the exported tree without them has the two the other way round.

The same holds in each header for the bodies it defines: whether a class stands
in front of line 128 of its file changes the offsets of everything behind it.

### The scalar deleting destructor

`??_G` has no definition of its own. Its body joins the stream with the first
inline body that stores the vtable, a constructor or the destructor:

| the first inline constructor or destructor is defined | `??_G` stands |
| --- | --- |
| in the class body | behind the members defined in the class body, in front of the ones defined behind the class |
| `inline` behind the class | in that definition's place among the others |

The destructor itself stays in its own place, so the two are neighbours only
when nothing is defined between them. Measured with small classes of five
virtuals (`/O2 /MT /GX`), one function calling `new` on each:

| in the class body | `inline` behind the class, in this order | object |
| --- | --- | --- |
| everything | | `IsValid`, `Kind`, `Setup`, `Un`, `??_G`, `~E` |
| constructor, `IsValid`, `Kind` | `~D`, `Setup`, `Un` | `IsValid`, `Kind`, `??_G`, `~D`, `Setup`, `Un` |
| constructor, `IsValid`, `Kind` | `Setup`, `Un`, `~D` | `IsValid`, `Kind`, `??_G`, `Setup`, `Un`, `~D` |
| | `IsValid`, `Kind`, constructor, `~C`, `Setup`, `Un` | `IsValid`, `Kind`, `??_G`, `~C`, `Setup`, `Un` |
| | constructor, `Un`, `~C`, `Setup`, `IsValid`, `Kind` | `??_G`, `Un`, `~C`, `Setup`, `IsValid`, `Kind` |
| constructor, destructor | `IsValid`, `Kind`, `Setup`, `Un` | `??_G`, `~F`, `IsValid`, `Kind`, `Setup`, `Un` |

Monolith's engine classes have `IsValid`, `GetType`, `??_G`, `~X`, `Setup`,
`Unload` in retail: their headers define the small virtuals in the class and
the destructor and the others, in this order, as `inline` functions behind it.

## Type records and thunks: the address of the class, modulo 16 KB

```text
record(C)   where the front end put the record of class C, at the FIRST
            declaration of its name (`class C;` counts)
key(C)      record(C) & 0x3fff

vtable definitions, and the thunks they need:   ascending key
type records behind one function:               descending key
```

- The front end keeps the classes whose vtables a unit defines in a sorted
  array (`0x104cc6b4`, filled at `0x10422580`). Its insertion `0x1041486a`
  finds the place by binary search (`0x104147cd`), which compares **the low 14
  bits of the two pointers** and nothing else. Two classes more than 16 KB
  apart in memory can therefore stand in either order.
- One walk at the end of the unit (`0x10435441`) writes the vtables in the
  order of the array.
- The back end holds the definitions in a list (`0x497d98`) and goes over it
  behind each function (`0x435805`). The locators of the vtables the function
  referred to come out from the last to the first, each behind the records it
  needs. The vtables themselves follow in the order of reference.
- A unit that starts from a precompiled header has two walks. The header's own
  ran when the image was made, and its classes come last in each group.

## What decides the address

The records lie in an arena with everything else the front end keeps of a
declaration (`0x104c6500`: next free byte, limit, base). Nothing is ever given back,
and a record takes the next free bytes, so **the address is the sum of what was
declared in front**. The arena is one reservation at a 64 KB boundary and grows in
place (`0x1041d738`). Behind the image of a precompiled header the front end goes on
in a second reservation and counts from its start: only what the unit itself reads
in front of a class matters. The heap of the operating system, the environment and
the output's path have no part in it.

A copy of `c1xx.dll` whose limit is always 0 calls its growth routine for every
allocation. A hook there writes down each one with its caller, the file and the
line, and the object stays the plain compiler's. What a declaration takes:

| declaration | bytes of the arena |
| :-- | --: |
| a comment, blank lines, the use of a macro, a second `#include` of a guarded header | 0 |
| a name that the unit or its precompiled header has not used before | its length and 1, in steps of four; once |
| `#define M`, and with a value, `#define M 15` | 8, 12 |
| `typedef int T;`, `extern int x;`, `void f(int);` | 48 |
| `class C;` | 40 and 72; the 40 are the record |
| each member of a class | 48, and 4 in the list of the members |
| **each parameter that is given a name**, also in a declaration | 48; without a name 0 |
| a class with two bases and two constructors, an inline type and an inline archive function: a small logic class | 1,468 |
| `enum { A, B, C };` with new names | about 300 |
| a file that is opened | its path as cl was told it, and 20; each folder in which it was looked for in vain the same |

Ten pools of small nodes take their blocks out of the same arena
(`0x1041ee29`; the largest users are `0x104c0ac8` with 20 bytes for each declared
name and `0x104c0560` with 16 for each new text). **A block reaches from the next
free byte to the end of the page of 4 KB behind**, 4,097 to 8,192 bytes, so the
next record stands at the start of a page. Two things follow.

- **The length of a name counts**, unlike in
  [the number of names in front](names-in-front.md).
- **The effect is not a shift.** A few bytes more in front make a pool take its
  block earlier or later, and a class behind it moves by thousands. And behind
  the next block a difference in front is gone, but for whole pages.

The sorted array of the vtable walk lies there, too, and holds each class whose inline
constructor or destructor has been read. When it is full it is copied to one of a quarter
and one more entries (`0x1044c5c9`): 59, 74, 93, 117, 147, 184. The new one takes 4 bytes for
each and 4, so once the 117th class is passed 592 bytes.

## The symbols an object mentions

link.exe asks the libraries for an object's undefined symbols in the order of its
symbol table ([the search](linker-flags.md#how-link-510-searches-libraries)), so
their order decides when a library member or an import arrives.

- cl writes an undefined symbol down with the first function that names it,
  behind the function's own symbol.
- Of one function's the one it names **last** for the first time comes first:
  the run is in falling order of first mention. 1,273 of 1,275 neighbours in the
  runs of our 264 objects are; the other two are `__ftol`, which comes last.
- The members of a vtable that is written behind a function stand in front of
  the records of its class, class by class in the order of the records. So that
  order is the chance of the rule above.

## The proof

- **The addresses were read while cl ran**, by a copy of `c1xx.dll` with a hook
  at the walk. The objects were byte for byte those of the plain compiler in
  all 263 C++ units. The type records of one group are neighbours 134 times in
  the 263 objects, and each time the keys fall, the precompiled header's
  classes last. The three neighbouring pairs of thunks rise.
- **The order can be foretold and made.** With *n* macros `P000`, `P001`, ...
  in front of this file, compiled with `/O2 /MT /GX /GR`,

  ```cpp
  struct Aa { virtual void f(); };
  struct Bb { virtual void f(); };
  void Aa::f() {}
  void Bb::f() {}
  void *g(int i) { if (i) return new Aa; return new Bb; }
  ```

  the type records come out `Bb`, `Aa` for every *n* up to 1,200, except from
  222 to 224 and from 990 to 992. There a 16 KB border falls between the two
  classes together with a pool's block, and `Bb` has the lower key (`0x2f30`
  and `0x1004`). The keys gave the object's order for each of the 90 values of
  *n* at which both were read. `struct Bb;` in front of the file turns the
  order, too.

## What retail's order tells

The order of retail's functions is evidence about its source, and the
`order` rows of [the exact link](../tooling/exact-link.md) that name a function
are work for it.

The order of its type records tells the size of the declarations between two
classes. Four units have a group of them: `serialobjectfactory` with 65 classes,
`gruntzmgr` with 11, `gruntzstatusbar` and `actionarea`.

- **The address can be counted, so the order can be read backwards.** Retail and
  the six other builds of the game have the 65 classes in seven quite different
  orders. One set of class sizes explains all of them: with the order of the
  headers that the function order proves, the sizes of ours changed where the
  orders ask for it, and 8 to 10 blocks of the pools in each build, 14 of 13,237
  pairs stand the wrong way round. The blocks were placed freely, but where they
  have to end at a page the arithmetic came out right. The same search on shuffled
  orders needs some 40 blocks for each build.
- **What it resolves.** A size is known to about 50 bytes, one or two members.
  It says that something is missing or too much between two classes, not what. The fit leans
  on the sizes it starts from, so a stretch at 0 is one that nothing contradicts, not a proof.
- **Where the surplus stands tells the shape of the headers.** With a header for each class ours
  lacked text behind just the 14 classes that come last in their `.cpp`, as much as the declarations
  of the procedures of that `.cpp` take; behind `CLevelTime` it was the whole of `CLevelTimer`.
  So each logic `.cpp` had one header.
- **A test that does not lean on ours.** The sizes are held; for each build only the first address and
  what is left in eight pools are searched, and every block follows from the text. Of the 13,237 pairs
  552 stand the wrong way round with the sizes of our headers, 627 to 653 when each class is moved by 20 to 60 bytes
  at random, 1,074 with a header for each class and its enumerations. The search is not exhaustive: the
  numbers compare, they are no limit.
- **Classes that are neighbours in every build were declared side by side.**
  `CSBI_StatzTabArrow`, `CSBI_WellGoo`, `CSBI_GruntMachine` and
  `CSBI_WarlordHead` are, in the order of the pointers in `CGruntzStatusBar`, so
  `GruntzStatusBar.h` names them so.
- **A class declared earlier than it is defined shows, too.** `CGruntPuddle`
  stands where its definition would put it, so no header of the unit names it
  before; `CWarlord` does not, so one does.

To have retail's whole order the bytes in front of every class have to be right to
some hundred, and the pools' blocks have to fall behind the same classes.
They depend on everything that the unit read in front, 1.2 MB in
`serialobjectfactory`. Of 16,384 distances in front of our text the best has 21 of 63
classes in one run of retail's order, and 27 once the sizes are corrected; 13 or 14
is the usual number. So an `order` row that
names a type record goes only with the original text, and the number of such rows
changes by ten with any edit of a header. A change that loses some is not
worse for it.

## Limits

- To know a key, run the compiler. The logger is `notes/c1xx-trace` in the archive
  of evidence, with the searches that read the seven builds.
- Order across two functions is not judged by keys: each group stands behind
  the function that needed it.
- `.bss` has [its own rule](data-layout.md), by name.
