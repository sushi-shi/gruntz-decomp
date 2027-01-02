# The number of names in front (VC5 SP3)

An unchanged function can compile differently when something in front of it in
the translation unit changes. On the pinned compiler (Visual C++ 5.0 SP3,
`c1xx.dll` SHA-256 `e27df3bb…d3d9`, `c2.exe` `e75aecaf…5fae`) the variable is a
**count of names**. The compiler numbers every name it meets, and the back end
puts operands and names in orders that follow from the numbers.
Nothing about the names themselves enters: not their spelling, not their
length, not their order.

For one function it comes down to these counts, which other code decides:

| | is the counter's value | and so the first number of |
| --- | --- | --- |
| `names` | where the front end meets the function's definition | its own names: parameters, `this`, locals, temporaries of expressions |
| `made` | where the back end begins the function | the names that the back end makes for it: the parameters and locals of the bodies it expands |
| a name's own | where the front end meets the name's first declaration | itself: a global or a function that the function uses |

[`gruntz names-in-front`](../tooling/names-in-front.md) uses this to tell the
compiler these for a function. This file is the mechanism.

## The counter

The C++ front end gives every declared name a 24-bit key from one counter, the
dword at RVA `0xccb58` of `c1xx.dll` (section `.datafe`). The image holds 16
there. 36 places in the code take the value into the low 24 bits of a symbol
record and add 1, each behind a check that ends in fatal error C1055,
"compiler limit: out of keys".

- The compiler declares 147 names for itself, so the first name of an empty
  `.cpp` gets key 163 with the project's flags.
- The key is the symbol handle of the `gl` and `sy` streams that the front end
  hands to `c2.exe` (`/d1il<prefix>` writes them to files). The streams are
  otherwise the same with any count.
- A function's own names have the keys that follow one another from its
  definition on, also when a class has declared it long before.
- `c2.exe` takes the last count over (`0x497df8`) and goes on from it in a
  counter of its own, `0x491050`. Each time it expands a body it gives that
  body's parameters and locals new keys there, and it numbers its labels from
  the same counter. So `made` depends on all names of the unit, those behind
  the function too, and on what was expanded in the functions before it.
- Some temporaries count down from `0x3fffff`, again for each function
  (`0x104ccb5c` in `c1xx.dll`). Nothing in front moves them.
- The key is also the number in compiler-private names: `$L<n>` labels and the
  `$S<n>` suffix of file statics.

## Where a key decides code

`c2.exe` sorts the operands of `+`, `*`, `|` and `&` (a merge sort at `0x40922a`,
compared at `0x408d58`) by one dword, the larger first. The order of the source
is lost.

```text
bits 24..31   the depth of the operand
bits 16..23   the number of its leaves, a constant counts 0
bits  0..15   its hash (0x4053bf)
                  a name:         (key & 0xffff) ^ (key >> 16)
                  a temporary:    its number
                  a constant:     the same of its value
                  memory:         the offset ^ the hash of the base
                  an operation:   the hashes of its operands ^ the operator's number
```

Two operands of one depth and as many leaves stand in the order of their hashes. Which one
is evaluated first then decides the order of two loads, which of two equal
register candidates is taken first, and which operand stands left
([an unchanged function](patterns/tu-state-probe-family-decides-reachability.md)).
The key is read for this at `0x40548e` and `0x4054b8`. In two more places,
`0x41802d` and `0x418035`, its six low bits choose one of 64 lists of names at
`0x494250`, which the register allocator walks.

**Numbers come in blocks of 32** (`0x40c75a`, drawn from at `0x401c98`).
Temporaries, names, constants and shared expressions each draw from a block of
their own and get the next free block of the function when it is used up. So a
local more moves the temporaries behind it by nothing, or by 32 where it opens a
block; a temporary more moves those behind it in its block by one.

**A freed number is used again.** `c2.exe` puts the number of a temporary that is done on a
list (`0x48e2b4`) and takes the next one from there first. So it is not how many temporaries
a function makes that opens the next block, but how many live at once.

**Temporaries have numbers of their own.** A value that the compiler shares by
itself is numbered as the function needs it, beginning anew in each function. Where
two operands hold only temporaries, no count moves their order. Another number of
locals, loops or expressions further up in the same function does, and that is
source work. The findings say for each function how many of its orders hang on a
name and how many on temporaries alone.

**How many temporaries a construct takes**, measured with eight copies of it in one function
(the whole function is read before the first shared value is numbered, so code behind the place
counts as well):

| | temporaries | names |
| --- | ---: | ---: |
| a release `TRACE("x")`, and for each plain argument | 4, and 1 | 0 |
| `if (a == b) TRACE("x")` | 5 | 0 |
| a getter in place of the member, in a test | up to 1 | up to 1 |
| `p = CPoint(a, b)` in place of two stores | 5 | 2.6 |
| a local for a sum that is used once | -0.8 | 1 |
| `map->CellFlagsAt(a, b)`, also when nothing reads it | 16 | 2 |

The front end keeps a release `TRACE`: the back end reads `1 ? (void)0 : AfxTrace(...)`, gives out the
numbers and drops it later. So a function in which only temporaries are missing, by tens and with no
name, points to removed `TRACE`s or a look-up that nothing reads. The number says neither where nor how many.

**The members of an array element have the keys of two names in them.** The hash of `pal[i].peGreen` is
the offset ^ `i` ^ `pal` ^ a constant, so the order of three such members in a sum hangs on the two lowest bits
of `i` ^ `pal`. Let `d` be the key of `i` less that of `pal`. With an even `d` the two bits are the same at every
count; with an odd `d` the upper one turns with each count, and two orders come, each at half of all counts. So
two orders of one sum in two builds of the same text say that `d` is odd. Each variable declared between the
two adds one, and the order of the declarations counts, not that of the statements. Locals
that the element is first copied into are replaced by temporaries: their sum is ordered by the statements, and no count
turns it. `CShadeTableCache::BrightRampTable` is the example.

**Live ranges have numbers of their own, too.** The register allocator counts the values that want a
register apart from all this (next number `0x494238`; made at `0x40ebb6`) and has its own list of
freed ones (`0x493230`, freed at `0x40ecd2`), also last in, first out. Two values that are loaded again
at one place are loaded in the order of these numbers. When the first value is split (`0x437e67`) the
list holds, in the order in which they were put there:

1. one number for each copy `a = b` that was joined into one value (`0x41c72e`), the last copy of the
   function first;
2. one for each address that went into the operands that use it (`0x41ca9b`);
3. one for each constant that got no register (`0x4375fe`).
4. one for each copy that is used once, in the very next instruction, and folded into it (`0x41a6f8`).

The parts of split values take from the top. So two loads in the wrong order at a place where nothing else differs
can mean one joined copy too few or too many, or the same copies in another order of the blocks. Two sources do this
without an instruction of their own: a value that is read from memory twice, once into a local and once
where it is tested (the shared read is copied into the local, and the copy is joined); and a part that
stands behind both arms of an `if`, where ours has it in one arm with a `goto` from the other. A copy that the
source writes, such as `i32 b = a;`, is gone before that and frees no number.

The list starts empty for every function, so a wrong order of this kind is a fact of the function's own
source and no count of names in front changes it.

**Where a value is cut.** When a value gets its register, the allocator counts at each instruction where that
value lives (`0x41a985`): the values there that have a register, and the larger of the numbers of operands
read and written that have none yet. At seven (six without `ebp`) every other value that lives there is cut
at this instruction, and of the operands read that live on, the lightest. So a value that retail stores at once and reads
again further on may have been cut where the count was full, and retail then had a value more there than ours. First see
which values have a register when its turn comes: a heavy value has its own before the count can fill. Then it
was lighter in retail, or split from the start.

The stored part goes to the home of its variable. In traced runs of one function the slot followed the variable that
the source used, so a slot that retail shares with an earlier variable may say that the source used that one again.

The second way is the order of a walk. The names of a function hang in a scope of
1,024 lists, by the ten low bits of their keys (insertion `0x4285e8`), and two
things go over them list by list:

- the next name of a scope (`0x42105e`), which the passes ask that visit every
  name of a function;
- the expansion of a body (`0x44ac08`): it takes the names of the body's scope in
  that order, gives each the next key and puts it into the function's scope.

So the order of a function's own names against the made ones follows from both
counts modulo 1,024, and turns where one of them passes a multiple of it.

These are all the places where a count reaches the code: a back end that reads
told keys there, and nowhere else, gives what real names give
([the proof](../tooling/names-in-front.md#the-proof)).

The counter can be read at every line of a compile. A copy of `c1xx.dll` that logs
each allocation ([how](comdat-order.md#what-decides-the-address)) writes the dword down
with the file and the line; it is `notes/c1xx-trace` in the archive of evidence. At
the first line of a unit's own code behind its includes:

| unit | names |
| --- | ---: |
| `dib`, `shadetablecache` | 29,631 and 30,170 |
| `butemgr`, `fontrenderer`, `dirsurf` | 34,972 to 38,310 |
| `worldmgr`, `plane` | 47,690 and 48,462 |
| a game unit that reads nothing of its own | 59,900 |
| a game unit that reads `GruntzMgr.h` | 66,000 to 71,800 |

So the game's units have crossed 65,536, where the order of equal values changes
once, and the shade tables and dibmgr stand just below 32,768. Since most of what the
count does comes again after 512, a right count is a number below 512 but for these
crossings.

## What each declaration adds

Measured through `/d1il` as the key of a variable declared behind the probe,
with `/O2 /MT /GX /GR`. The second and third copy of a kind add the same as
the first.

| Declaration | Keys |
| --- | ---: |
| a macro, a comment, `#pragma pack`, the same declaration again | 0 |
| `typedef int T;`, `extern int x;`, `int x;`, `static int x;`, `const int x = 1;`, `class C;` | 1 |
| `enum E { };` | 1, and 1 for each enumerator |
| `void f();`, also a further overload of a declared function | 1, and 1 for each parameter, named or not |
| `typedef int (*T)(int, int);` | 3 |
| a function with its body, `inline`, `static` or neither | 2, and 1 for each parameter and each local |
| `struct S { };`, `union U { ... };` | 7 |
| each data member, member typedef, constructor declared alone | 0 |
| each declared method | 1, and 1 for each parameter |
| a method with its body in the class | 3 |
| a static data member, a member enum | 1, the enum 1 more for each enumerator |
| the first virtual function of a class | 2, each further one 1 |
| a destructor declared beside a constructor | 4 |
| a copy constructor declared | -1 |
| one base class | 5 |
| `template<class T> struct S { T a; };` | 1 |
| `template<class T> T f(T x) { return x; }` | 2 |
| `<stddef.h>` | 10 |
| `<string.h>` | 266 |
| `<windows.h>` | 28,798 |
| `<afxwin.h>` with what it reads | 26,751 |
| behind `<afxwin.h>` with `VC_EXTRALEAN`: `<afxext.h>`, `<afxcmn.h>`, `<afxsock.h>`, `<afxdb.h>` | 2,198, 2,965, 723, 4,510 |
| the same: `<afxdisp.h>`, `<afxole.h>` (it reads `<afxext.h>`) | 16,032, 21,968 |
| behind our `StdAfx.h`: `<math.h>`, `<io.h>`, `<winsock.h>`, `<mmsystem.h>` | 336, 217, 364, 1,800 |
| the same: `<ddraw.h>`, `<ole2.h>`, `<dplay.h>` | 8,055, 12,157, 13,224 |
| behind `Gruntz/StdAfx.h`: `<smack.h>`, `<mss.h>`, `<dplay.h>` | 351, 1,696, 6,383 |

A control on real code: `CButeMgr::ScanTok` turns exact when 105 keys are
added behind the includes of `ButeMgr.cpp`. It does so with 105 typedefs,
externs, constants, forward classes or prototypes without parameters, with 53
prototypes of one parameter, 35 inline functions of one parameter, 27 enums of
three values and 15 structs, and with one fewer of each it does not. 300
macros do nothing. Typedefs with long names or other names turn it at the
same count.

## Renames

A rename alone never changed code. Eleven renames were made by a macro in
front of the whole unit, which keeps the count: members, locals, a function
and its class, in `gruntbehavior` and `butemgr`. Every code section kept its
bytes and its relocation places. Where the name is part of a decorated symbol
the relocation names changed and nothing else.

So a rename that costs a match has changed a count somewhere: a declaration
was added or removed with it, or a header was read at another place.

## What follows from the counts

- **A choice is right for half of the counts.** In `a->x + a->y` the two hashes
  are made of one key and two offsets. So the order follows from one bit of the
  key of `a`: the highest bit in which the offsets of `x` and `y` differ. With
  offsets 4 and 8 that is bit 3, and the order holds for 8 counts and fails for
  the next 8. Measured with eight pairs of offsets from 4 to 0x2030, each at 40
  counts between 1 and 60,000, without an exception.
- **The runs are 4, 8, 16, 64 or 256 long** for the offsets of most classes, and
  the cycle is twice that. Offsets that differ by more than 512 bytes give
  longer ones: `CGrunt` is large. A function with several such choices is
  retail's where all of them are right at once: a quarter, an eighth or a
  sixteenth of the counts, in short runs.
- **An operand that holds two names has both keys in its hash.** Then every bit in
  which the two differ plays a part, and the order can turn where one of them
  passes any power of two, such as 32,768.
- **Two names keep their order until one of them passes 65,536.** A hash has
  sixteen bits. Up to key 65,535 the name declared later has the larger one.
  The next key is 1 in the hash, so a name that passes the boundary comes from
  the largest to the smallest, and every order with a name in front of the
  boundary turns. Once both have passed, the old order is back. So for a pair of
  names the question is not how many names there are, but whether the key of this
  name has passed and the key of that one has not.
- **The game's units lie at the boundary.** Their headers bring about 58,000
  names, so some functions have own names on this side and made ones on the
  other, and some hundred names more or fewer in a header can turn them. Counts
  that turn several functions of a unit cluster where its first own names pass,
  5,000 to 7,500 more than ours. That is where the boundary lies and says nothing
  of how many names the original had: each larger count with the same low bits
  does the same.
- **No one number of names is missing in front of all units.** Units contradict
  each other: some functions are exact only with their own names past the
  boundary, and others, such as `CAmbientSound::Restart`, not where their made
  names have passed and their own have not. Which number fits which units stands
  in [the findings](../todos/names-in-front-findings.md).
- **A walk turns at 1,024.** It depends on where the own names and the made
  ones stand in the 1,024 lists. Most counts give one order of the two groups,
  and the few at which a group runs over the last list another.
- **The two counts are independent.** A choice within the function's own text
  hangs on `names`, one within an expanded body on `made`. Real declarations in
  front of a function move both; a longer function behind it moves `made`
  alone.
- **Names of headers** stand in front of the function in both the original and
  ours, each at its own distance. An expression such as
  `(r >> rightR) << leftR | (g >> rightG) << leftG` of four globals orders its two
  sides by the keys of the four, whatever stands between them and the function: the eight palettes of
  `CMiniMap` are retail's when four such globals count 1 more, or 3 fewer.
- **Not every lost match is a count.** Of the functions below 100 that no count
  makes exact, about half do not change with any
  ([the findings](../todos/names-in-front-findings.md)). The others have
  something else wrong as well, and what differs at their best count is that.

## The same compiler made both versions

The other builds of the game agree with this (`gruntz sibling`). Our
compiler's code for `CGrunt::StartEntranceAnimation` is what the German demo,
the European and the Polish build have, and its code for `zBitSet::realloc` is
that of Claw of 1998 and of Get Medieval; retail has the other version of
each. One count gives the one and another count the other, from the same
source, so those builds differed in what stood in front of the function and
not in the compiler.

## What else moves

- **Private names.** `$L` labels and the `$S` at the end of a static's name carry
  the key. They are static symbols and reach no linked image; the comparison
  rewrites them on both sides. The number of `$E` helpers and of the `$S` at the
  beginning of a guard's name is
  [another counter](data-layout.md) and decides no code.
- **The order of functions, a little.** A body in the stream holds the key of each
  name that it uses, and a larger key takes more bytes there. In a unit with a
  precompiled header the back end compares places in two streams, so real names
  in front can move an inline body among the functions ([the rule](comdat-order.md)).
- **The order of type records and some thunks** follows addresses in the front end
  (the same page). Real declarations take memory there and can move it.
- **Nothing else.** A told count takes neither bytes nor memory: with the numbers
  in private names masked, telling a function other counts changes that
  function's sections and no other, in any unit.
