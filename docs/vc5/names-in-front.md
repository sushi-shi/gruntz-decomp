# The number of names in front (VC5 SP3)

An unchanged function can compile differently when something in front of it in
the translation unit changes. On the pinned compiler (Visual C++ 5.0 SP3,
`c1xx.dll` SHA-256 `e27df3bb…d3d9`) the variable is the **count of names declared in front
of the function**. Nothing about the names themselves enters: not their
spelling, not their length, not their order.

[`gruntz names-in-front`](../tooling/names-in-front.md) uses this to tell the
compiler a count for a unit. This file is the mechanism and its measurements.
The counts and unit names below are those of commit `4e74021b6`. A count moves
with every name a header gains or loses; what a declaration adds, the length
of the runs and what else moves do not.

## The counter

The C++ front end gives every declared name a 24-bit key from one counter, the
dword at RVA `0xccb58` of `c1xx.dll` (section `.datafe`, file offset
`0xba158`). The image holds 16 there. 36 places in the code take the value
into the low 24 bits of a symbol record and add 1, each behind a check that
ends in fatal error C1055, "compiler limit: out of keys".

- The compiler declares 147 names for itself, so the first name of an empty
  `.cpp` gets key 163 with the project's flags.
- The key is the symbol handle of the `gl` and `sy` streams that the front end
  hands to `c2.exe` (`/d1il<prefix>` writes them to files).
- The key is also the number in compiler-private names: `$L<n>` labels and the
  `$S<n>` suffix of file statics.

A copy of the DLL with 16 + N at that offset numbers every name of the unit N
higher. That is the whole of what `cl /Bx<copy>` changes.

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

## What follows from the count

The front end's streams for a unit are the same with N names more as with N
typedefs in front, and differ from the plain ones in the keys alone. The back
end then orders some equal choices by the key: which of two independent loads
comes first, which of two equal register candidates is taken first, which
operand of a commutative operation stands left
([an unchanged function](patterns/tu-state-probe-family-decides-reachability.md)).
`c2.exe` has a table of 64 lists at `0x494250`, indexed at `0x417fca` by the
low six bits of a number in the expression node. That it is the carrier is not
shown, and the cycles below are longer than 64.

Of the 114 C++ units with a function below 100, 68 have a function whose code
changes with the count, and in 29 of them some count turns functions exact,
47 in all. Measured with the told copy, which moves every key of a unit by
the same amount, for every count from 0 to 511:

| Function | Unit | Exact with so many names more | Of 512 | Cycle |
| --- | --- | --- | ---: | ---: |
| `CButeMgr::ScanTok` | `butemgr` | 105 to 360 | 256 | 512 |
| `zBitSet::realloc` | `bitarray` | 80 to 335 | 256 | 512 |
| `CGrunt::StartEntranceAnimation` | `gruntbehavior` | 24 to 279 | 256 | 512 |
| `CInitLevel::IsSameWorld` | `initlevel` | 139 to 394 | 256 | 512 |
| `CDib::Fill` | `imagepool` | 22 to 85, then every 128 | 256 | 128 |
| `CDib::FillRect` | `imagepool` | 5 to 20, then every 32 | 256 | 32 |
| `CPlane::ActivateVisibleObjects` | `plane` | 3 to 10, then every 16 | 256 | 16 |
| `CImageSet::GetMemoryUsage` | `imageset` | 1 to 4, then every 8 | 256 | 8 |
| `CDynamicMgr::SumWeighted` | `dynamicmgr` | 57 to 72, then every 128 | 64 | 128 |
| `CMiniMap::BuildHoneyPalette` | `minimap` | 5, then every 16 | 32 | 16 |
| `CLevelTimer::AddTime` | `leveltimer` | 12, 28, 44, 52, 60, then nearly every 64 | 39 | 512 |

- **A choice is right for half of the counts.** The plain case is one choice
  that holds for a run of counts and fails for the next run of the same
  length; the runs seen are 4, 8, 16, 64 and 256 long. A function with
  several such choices is retail's where all of them are right at once: a
  quarter, an eighth or a sixteenth of the counts, in short runs.
- **Most of it comes again 512 later.** The whole objects of `butemgr`,
  `visualandmarkerlogic` and `state` are the same with N and
  with N + 512 names, section by section, for every N tried, and for
  `butemgr` also with 1,024 to 65,536 more. With 16, 64, 128 or 256 more
  `butemgr` is not.
- **512 is not a law.** In `gruntbehavior` four unfinished functions keep
  changing: `CGrunt::GruntInRadius` repeats at 1,024 and not at 512,
  `CGrunt::PreprocessState` at none of the shifts tried up to 1,048,576,
  `CGrunt::AdvanceMotion` differs at 8,192 more and `CGrunt::SetUsingToy` at
  65,536 more.
- **The place counts, too.** With N typedefs behind the includes instead of in
  front of them, only the unit's own names move against those of the headers.
  `ScanTok` turns at the same 105, but `StartEntranceAnimation` then holds for
  runs of 251 to 261 counts and not for 256.
- **Not every lost match is the count.** `CState::ReleaseResources` and
  `CSingleFrameMessage::CSingleFrameMessage` do not change with any count from
  0 to 511. The first one neither with 52 counts of typedefs behind its
  includes up to 1,024, nor with one to three functions in front of it; the
  second one neither with up to 1,150 typedefs behind the includes.

## The same compiler made both versions

The other builds of the game agree with this (`gruntz sibling`). Our
compiler's code for `CGrunt::StartEntranceAnimation` is what the German demo,
the European and the Polish build have, and its code for `zBitSet::realloc` is
that of Claw of 1998 and of Get Medieval; retail has the other version of
each. One count gives the one and another count the other, from the same
source, so those builds differed in what stood in front of the function and
not in the compiler.

182 functions differ between retail and the European build. Ours is retail's
already in 116 of them. Of the other 66 a count turns 13 exact, 30 change with
the count and stay below 100, and 23 do not change with it.

## What else moves

- **Private names.** `$L` labels and `$S` statics carry the key, so a told
  count renumbers them. They are static symbols and reach no linked image; the
  comparison rewrites them on both sides.
- **The order of some COMDATs** ([the rule](comdat-order.md)). The vector deleting destructor thunks at the
  end of `butemgr`'s object stand in another order with 105 names more than
  with 0. Real declarations move such an order more often, since they also
  take memory: seven typedefs in front of `visualandmarkerlogic` exchange the
  RTTI records of two classes, and the told copy never does there.
  `gruntz walls emission --unit UNIT` shows the order against retail's.
- **Nothing else.** With the numbers in private names masked, a told object
  differs from the plain one only in the functions that change and in those
  thunks: no section, symbol value or relocation place besides. In the 29
  units that a count helped, no section stood elsewhere than with the plain
  compiler.

## Told copy and real names

Compiled from the same path, the told copy with N and the plain compiler with
N typedefs in front of the first include gave byte-identical objects in 19 of
27 trials over `butemgr`, `gruntbehavior`, `bitarray` and
`visualandmarkerlogic` (N from 0 to 777). In the other eight every section is
the same by name, bytes and relocations, and thunks or RTTI records stand in
another order, which the typedefs moved.

The path of the source is part of the comparison: the same source compiled
from a path of another length can order those thunks differently too
([why](comdat-order.md)).
