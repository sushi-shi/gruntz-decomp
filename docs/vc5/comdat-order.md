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
declaration (`0x104c6500`: next free byte, limit). It is one reservation at a
64 KB boundary and grows in place (`0x1041d738`), so `key` is the number of
bytes taken before the record, modulo 16 KB. Behind the image of a precompiled
header the front end goes on in a second reservation, and counts from its
start. The heap of the operating system, the environment and the output's path
have no part in it.

Bytes a declaration in front of the class takes, measured on the address of a
class behind it:

| in front | bytes |
| :-- | --: |
| a comment, blank lines, the use of a macro, a second `#include` of a guarded header | 0 |
| `#define M` | 16 |
| `typedef int T;`, `extern int x;`, `void f(int);` | 52 |
| `class C;` | 116 |
| `enum E { A };` | 200 |
| `struct S { };` | 340 |
| each data member | 56 |
| each name beyond three letters | its length, in steps of four |
| a file that is opened | the same for its path as cl was told it, and a record |

Two things follow.

- **The length of a name counts**, unlike in
  [the number of names in front](names-in-front.md).
- **The effect is not a shift.** Two pools of small nodes (`0x104c0560`,
  `0x104c06e8`) take their blocks out of the same arena, each up to the end of
  a page of 4 KB (`0x1041ee58`). A few bytes more in front make a pool take its
  block earlier or later, and a class behind it moves by thousands. Eight
  letters more in one path moved the classes of `gruntzmgr` by amounts from
  -9,952 to +15,760 bytes.

So a header, a macro or a path that no class depends on can exchange the
records of two classes, and a unit with many classes has practically another
order after each edit in front of them.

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

The order of its type records is not. Four units have a group of them out of
retail's order. In `battlezdlg` it is three records of MFC's, and half of 40
lengths of the path to the compiler's headers put them right, though not the
path its setup gives. In the other three no setting of the compile brings the
group back. Type records in the longest run that is in retail's order:

| unit | records | `G:` | `C:\Proj` | 48 lengths of the project's path: mean, best | any order at random: mean |
| :-- | --: | --: | --: | :-- | --: |
| `serialobjectfactory` | 65 | 18 | 14 | 14.8, 19 | 13.2 |
| `gruntzstatusbar` | 2 and 6 | 5 | 6 | 5.2, 6 | 4.7 |
| `gruntzmgr` | 7 | 3 | 4 | 3.3, 5 | 3.4 |

`C:\Proj\Gruntz\GruntzMgr.cpp` is the path retail's own strings give, with
`c:\proj\incs` for the headers of the libraries. With these paths and the
compiler's headers under `C:\Program Files\DevStudio\VC`, where its setup
puts them, the units have 18, 5 and 3. No uniform shift of the addresses gives
a whole group either, in steps of four through all 16 KB. This is what chance
gives, or a little more where our headers stand in the original order for a
stretch. The original path decides the order only together with the original
text of every header in front of the classes, the length of each member's name
included.

So the `order` rows of the exact link that name a type record stay, their
number changes by a few with any edit of a header, and a change that loses
some of them is not worse for it. They go when the declarations are the
original's.

A hint is left where two classes are first declared side by side
(`class A; class B;`). Their keys are neighbours unless a pool's block or the
16 KB border falls between them. `CSBI_WellGoo` and `CSBI_GruntMachine`, which
`StatusBarMgr.h` declares so, are neighbours in retail as well.
`CSBI_StatzTabArrow` and `CSBI_WarlordHead` have two of the group's other four
between them, so the original probably did not declare these two in one place.

## Limits

- The bytes of a declaration are measurements, not a model. To know a key, run
  the compiler.
- Order across two functions is not judged by keys: each group stands behind
  the function that needed it.
- `.bss` has [its own rule](data-layout.md), by name.
