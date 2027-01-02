# The surviving headers that we carry in part

Every header with a surviving text that the ledger knows. The names are counted by cl itself: its
counter stands in the `$S<n>` of a file static, so two statics around an `#include` give what the header
adds. The reach is the include graph of our 261 units, prelude included.

| original | of | our units | names it would add | |
| --- | --- | --- | --- | --- |
| `butemgr.h` | NOLF, 2000 | 139 | 256 | settled: a later revision, see below |
| `Globals.h` | NOLF, 1999 | 131 | 1, `MAX_OBJECT_ARRAY_SIZE` | open |
| `regmgr.h` | AVP2, 2001 | 128 | 1; in the unit `regmgr` also the 288 of `lith.h` | open |
| `lith.h`, `ztools.h`, `cryptmgr.h`, `rezmgr.h`, `dibmgr.h`, `avector.h`, `arange.h` | | | none | taken |

- **`lithtmpl.h`** would add 116, but only `controlfilemgr.h` includes it in 2001, and we have no
  such library.
- **The headers of the engine and of the games** (`bdefs.h`, `ltrect.h`, `ltvector.h`, `ObjectUtilities.h`,
  `ClientUtilities.h`) are no libraries of ours: we borrow single helpers, and each needs the engine's own
  headers. Not counted.
- `DDrawMgr`, `DSndMgr`, `DinMgr`, `MidiMgr` and `NetMgr` have no surviving header.

## lith.h

Taken because it is the surviving text. The scores neither support nor oppose it: on `d8130cf9f` the exact
functions go from 7,375 to 7,372 without told numbers and from 7,432 to 7,429 with them, and every
function that moves has the text it had. An earlier trial brought nine functions of `minimap` to 100
together. It had one name less than the original, and with that name only `DrawBorder` comes.

Its age is an assumption. The oldest compiled trace of `CBaseListCounter` is the debug `RegMgr.lib` of NOLF,
compiled on 2001-04-19, and no older library of Monolith that reads these headers is in the archive. None of
our library units (`rezmgr`, `rezfile`, `rezhash`, `regmgr`, `butemgr`, `baselist`, `basehash`, `virtlist`) changes with it, so they
do not say either.

## butemgr.h is a later revision than the one of Gruntz

**The object was linked whole.** 16 of the 46 ordinary members in retail have no reference in the whole
image, neither a call nor an address: `Save`, the nine `Set` members, and the six getters with a default
of `Float`, `Double`, `Rect`, `Point`, `Vector` and `Range`. The library of 2000 is compiled with one section for
each function. If Gruntz's was too, then the linker dropped none of them.

**So what is missing did not exist.** The object of 2000 defines 15 ordinary members more: both `GetByte`,
`SetByte`, both `GetBool`, `SetBool`, the two `GetString` that fill a buffer, `AddTag`, `GetType`, `GetItem`, `GetTags`,
`GetKeys`, `TagTraverseFunc` and `KeyTraverseFunc`. All 73 functions in the stretch of the object are known, and none of
the 15 is among them. Their declarations stay out.

**What the test does not reach.** An inline member that nobody calls leaves no code: `Term`, `SetDisplayFunc`,
`GetErrorString`, the copy constructor of `CSymTabItem` and four further `Parse`. Nothing speaks for them
but a header that is known to be later, so they stay out as well.

**Ruled out by the layout and the code**, as before: `NullType`, `ByteType` and `BoolType`, `m_bSuccess`,
`m_szTokenString[4096]` (retail has room for 82 characters at most), the parameter of `Save`, and the `delete` of
the stream in `Parse(CString, int)` when the file does not open.
