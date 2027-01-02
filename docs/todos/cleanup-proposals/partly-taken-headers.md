# The surviving headers that we still carry in part

Every header with a surviving text that the ledger knows. Nothing here is taken in. The names are counted by
cl itself: its counter stands in the `$S<n>` of a file static, so two statics around an `#include` give
what the header adds. The reach is the include graph of our 261 units, prelude included.

| original | of | our units | names it adds | retail |
| --- | --- | --- | --- | --- |
| `lith.h` | AVP2, 2001 | 160 | 94: 87 of `baselistcounter.h`, 7 of `lithtypes.h` | says nothing |
| `butemgr.h` | NOLF, 2000 | 139 | 256, of which 211 were tried | rules out most of the other 45 |
| `Globals.h` | NOLF, 1999 | 131 | 1, `MAX_OBJECT_ARRAY_SIZE` | says nothing |
| `regmgr.h` | AVP2, 2001 | 128 | 1; in the unit `regmgr` also the 288 of `lith.h` | says nothing |
| `cryptmgr.h`, `rezmgr.h`, `dibmgr.h` with `dib.h` and `dibpal.h`, `avector.h`, `arange.h` | 2000, 2001 | | none | |

- **`lith.h`** reaches the 139 units of `butemgr.h` and `ani aniframerecord animgr cimage
  ddrawpaletteregistry ddrawshadeblit dsndmgr dsndmgsr imageset imagesetmgr menutree pagemgr regmgr rezfile
  rezhash rezmgr sound soundmgr sprite virtpage wap`. `regmgr` counts only with the include in `regmgr.h`.
- **`lithtmpl.h`** would add 116, but only `controlfilemgr.h` includes it in 2001, and we have no
  such library.
- **The headers of the engine and of the games** (`bdefs.h`, `ltrect.h`, `ltvector.h`, `ObjectUtilities.h`,
  `ClientUtilities.h`) are no libraries of ours: we borrow single helpers, and each needs the engine's own
  headers. Not counted.
- `DDrawMgr`, `DSndMgr`, `DinMgr`, `MidiMgr` and `NetMgr` have no surviving header.

## What the two large ones do

Exact functions of 7,485 without told numbers, on `51a03d72b`, where the tree has 7,373. No trial emits a
function that the tree does not.

| | exact | come to 100 | leave 100 |
| --- | --- | --- | --- |
| `lith.h` whole | 7,377 | 30 | 26 |
| `butemgr.h` with what retail allows | 7,365 | 27 | 35 |
| both | 7,370 | 22 | 25 |

With `lith.h` alone nine functions of `minimap` come to 100 together. The sum says little: the names of
our own headers stand behind both, and their number is not the original's.

`baselistcounter.h` was left out because retail has no user of its class. Since ztools.h came in with
declarations that retail does not use, that is no reason any more. Clang does not read its
`CBaseList::CBaseList();`, so it needs the class hidden from clang or that one call.

## butemgr.h: what ours leaves out

**Includes.** Only `lithtypes.h`, which `lith.h` would bring. The order is another one. Ours adds
`Enums.h` (1 name) and `stdlib.h` (none).

**Not ruled out by retail**, the 211 names of the trial: `Term`, `SetDisplayFunc`, `GetErrorString`, `GetTags`,
`GetKeys`, `AddTag`, `GetType`, `GetItem`, Get and Set of `Byte` and `Bool`, the two `GetString` that fill
a buffer, `TagExtraData`, `KeyExtraData` and their two traverse functions, and the four further `Parse`
with their bodies. Not in the trial: the copy constructor of `CSymTabItem`, its constructors from `BYTE` and
`bool`, and the two arms of the union.

**Ruled out.** The 49 functions of the class that retail has are all exact with our layout and our
declarations, and these contradict them:

- `NullType`, `ByteType` and `BoolType`: retail's values go from 0 for `IntType` to 8 for `RangeType`.
- `m_bSuccess`: it stands in front of `m_bErrorFlag` and moves it.
- `m_szTokenString[4096]`: retail has room for 82 characters at most in front of `m_sTagName`.
- `Save(const char* = NULL)`: retail's takes nothing.
- The body of `Parse(CString, int)`, which in 2000 deletes the stream when the file does not open.

The rows `nolf-bute-later-api` and `bute-later-api-family` turn the first group down for want of a body
in retail. They need another look if the header is taken like ztools.h.
