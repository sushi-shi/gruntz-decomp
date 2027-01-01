# Integer payloads and array cursors

Nine expressions remain: two action IDs in pointer-valued slots and seven payloads of the `Archive` family. The four cursor conversions of `BootyState.cpp` are gone; that file has no `reinterpret_cast` any more.

## Action IDs in pointer-valued slots: two retained sites

[ActRegistry.h](../../../include/Gruntz/ActRegistry.h) contains:

| Site | Exact expression | Source → destination |
| --- | --- | --- |
| `ActFindId` | `reinterpret_cast<i32>(g_buteTree.lookup(key))` | `i32*` slot value → `i32` ID |
| `ActInsertId` | `reinterpret_cast<i32*>(id)` | `i32` ID → non-owning `i32*` slot value |

`i32` is `int` in [Ints.h](../../../include/Ints.h). [zSymTab<T>](../../../include/ZTools/PTree.h) exposes `T* lookup(const char*)` and `T* add(const char*, T*)`; it does not offer an integer-valued specialization. [The global instance](../../../src/Logic/LogicEventDispatch.cpp) is `zSymTab<i32>` constructed with `zPtrColl::PASSIVE`.

[ACT_NAME_ID](../../../include/Gruntz/ActNameRegistry.h#L14) queries an action name, treats zero as absence, and stores the allocated action ID. The associated action-handler array and string collection use that same ID. The returned pointer representation is never used here as the address of an integer object. There is therefore no alignment or pointee-lifetime requirement at these two expressions; dereferencing such a value, or enabling ownership-based teardown, would violate the contract.

The conversions rely on VC5's 32-bit integer/pointer representation. They are implementation-defined encodings, not portable guarantees that an arbitrary integer survives every integer→pointer→integer sequence. They are also not ordinary casts between related class pointers. A modern integer-valued container could remove both, but replacing this source-attested pointer container would change its reconstructed API and instantiation.

[0335a53651](https://github.com/sushi-shi/gruntz-decomp/commit/0335a5365115a8ab7d43891a42363109537dbf9f) introduced these centralized expressions while recovering `zSymTab<i32>` and replacing the old Bute-tree facade. Its relevant reason was actual template/container ownership, not making integer IDs into real allocated integers. The [surviving Monolith zSymTab source at a pinned commit](https://github.com/osgcc/no-one-lives-forever/blob/dfbe22fb4cc01bf7e5f54a79174fa8f108dd2f54/LT2/lithshared/incs/ztools.h) establishes the typed-pointer container API. It does not independently establish this particular Gruntz table's integer-ID policy; registration and consumption supply that evidence.

## The payload of `Archive`: seven retained sites

Retail's jump table gives every function of the family one signature,
`int Archive(CArchiver*, int, unsigned int, long)`
([how](../../vc5/thunk-order.md)): the payload is a `long`, whatever it holds.
The engine puts the address of an object in it, so the callers convert one way
and the readers the other:

| Site | Expression | Direction |
| --- | --- | --- |
| `GameSerializationCallback`, [SerialObjectFactory.cpp](../../../src/Gruntz/SerialObjectFactory.cpp) | `reinterpret_cast<long>(payload)` | the `void*` of the world's callback into the `long` of `CGruntzMgr::Archive` |
| three loops of [DynamicMgr.cpp](../../../src/Wwd/DynamicMgr.cpp) | `reinterpret_cast<long>(object)`, twice, `reinterpret_cast<long>(obj)` | each object is handed its own address |
| `CUserLogic`, [LogicEventDispatch.cpp](../../../src/Logic/LogicEventDispatch.cpp); `CWapX`, [WapSerializationInline.h](../../../include/Gruntz/WapSerializationInline.h); [FortressLogic.cpp](../../../src/Gruntz/FortressLogic.cpp) | `reinterpret_cast<CDynamic*>(object)`, twice, `reinterpret_cast<CDynamic*>(obj)` | on loading the logic takes the object back |

The object is alive for the whole call. The world's callback passes `NULL` in
the save phases and the address of its own snapshot header in the load phases.
A pointer of more than 32 bits
does not fit a Win32 `long`.

## Booty cursor conversions: four removed

[BootyState.cpp](../../../src/Gruntz/BootyState.cpp) had the four expressions below. The flag positions are compared with the end of their own array, and the cheat rows no longer with an address of integer type. What follows is the review of the old form:

| Starting site | Original expression | Source → destination |
| --- | --- | --- |
| `CBootyState::LoadGameAssetNamespaces`, end marker | `reinterpret_cast<i32>(g_bootyCheatMessages[24].m_description + sizeof(BootyCheatMessage))` | `char*` → signed `int` |
| Same function, loop condition | `reinterpret_cast<i32>(p)` | `char*` → signed `int` |
| `CMultiBootyState::LoadGameAssetNamespaces`, current flag position | `reinterpret_cast<i32>(flagPos)` | `const Coord*` → signed `int` |
| Same condition, purported flag end | `reinterpret_cast<i32>(g_bootyTabPos)` | different `const Coord[4]` array decayed to pointer → signed `int` |

### Cheat rows

`BootyCheatMessage` has a 32-byte encoded-code member and a 128-byte description member; the actual owner is a 25-element record array. The current end expression adds a full 160-byte record size to the final description member. That goes beyond the member array's one-past position. Earlier in the same loop, `p - 0x20` reaches a sibling member and `p += 0xa0` crosses between different description arrays. Casting the resulting address to an integer cannot make the preceding out-of-bounds pointer arithmetic valid. This is a real source-model defect even when its x86 instructions matched retail.

A repair would use a `BootyCheatMessage*` row iterator, copy into its two actual members, and stop at `g_bootyCheatMessages + 25`. Those are valid record-array operations, but this rewrite is not in the current source because it changed the matched byte shape. The current signed-address comparison forces the integer casts; neither the SDK nor the record model requires that comparison. Oversized resource strings remain a separate risk in the unbounded string copies.

[ad10628cd7](https://github.com/sushi-shi/gruntz-decomp/commit/ad10628cd75e7c7a81044097971a551c5e515a14) correctly unified a split table into 25 records but formed the problematic beyond-member endpoint to reproduce a retail address. [3b09d668f2](https://github.com/sushi-shi/gruntz-decomp/commit/3b09d668f2f3f65c69c40ad95f8e9afc5cdc30f0) replaced `AddrWord` carriers with the two explicit integer conversions. Later [d912316f58](https://github.com/sushi-shi/gruntz-decomp/commit/d912316f587991908868c1eba495a2a0fab77e20) renamed the record and fields. The naming change was not the origin of the pointer arithmetic.

### Flag positions

The second loop iterates the four entries of `g_bootyFlagPos`, but compared its integer address against a separate `g_bootyTabPos` array. Those arrays happen to be adjacent in the retail data map. They are distinct C++ objects, and `DATA` annotations do not force that ordering in a linked candidate. A later/reordered table could let the loop advance beyond its own array; an earlier table could stop it prematurely. Signed address order is not a substitute for the actual element count.

The corrected condition is `flagPos != g_bootyFlagPos + 4`, keeping traversal within its own array. No aggregate combining unrelated arrays was invented. [1dabef28f6](https://github.com/sushi-shi/gruntz-decomp/commit/1dabef28f6a1d0aee8653cb7d036b3a01a9f0bdc) used `AddrWord` cursor/end carriers; [3b09d668f2](https://github.com/sushi-shi/gruntz-decomp/commit/3b09d668f2f3f65c69c40ad95f8e9afc5cdc30f0) made their signed-address comparison explicit. That commit's machine-comparison rationale did not establish portable array-boundary validity.

The flag repair removes layout-dependent traversal. The cheat-row traversal remains a known source-model defect; equal widths do not make it safe. The signed retail branch is evidence about generated instructions, not proof of the original source expression. No surviving original Booty loop source was found to settle its spelling. As an independent array-traversal example, [Microsoft WordPad’s pinned LoadAbbrevStrings](https://github.com/microsoft/VCSamples/blob/9e1d4475555b76a17a3568369867f1d7b6cc6126/VC2010Samples/MFC/ole/wordpad/wordpad.cpp#L417-L420) indexes records using their element count and accesses each record’s declared fields. It is an actual application pattern, not evidence of original Booty code.
