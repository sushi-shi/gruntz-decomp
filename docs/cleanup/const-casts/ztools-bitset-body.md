# Mutable storage returned by `zBitSet::body() const`

[All sites](README.md) · [Declaration in ztools.h](../../../include/ZTools/ztools.h#L390)

```cpp
u32* body() const {
    return max > UPB ? _body : reinterpret_cast<u32*>(const_cast<u32**>(&_body));
}
```

A set of up to one word of bits keeps them in the place of the pointer `_body`.
Larger sets keep a pointer to allocated words there. In a const member function
the address of the member has type `u32* const*`. The casts let the two
branches return the same pointer type.

The surviving [ZTools declaration](https://github.com/osgcc/no-one-lives-forever/blob/dfbe22fb4cc01bf7e5f54a79174fa8f108dd2f54/LT2/lithshared/incs/ztools.h#L368-L380)
returns a mutable word pointer from a const member function and uses the
pointer field itself for inline storage, as here. The
[lineage ledger](../../../config/lithtech_lineage.tsv) records the source
revision and blob under `hs-bitset-body`.

## Callers

- The [constructors](../../../src/ZTools/ZBitSetCt.cpp), the
  [one from a text](../../../src/ZTools/ZBitSetParse.cpp) and the
  [assignment operator](../../../src/ZTools/ZBitSetAssign.cpp) write to the
  destination set. Assignment reads the source through
  `memcpy`'s const input.
- [Bit lookup](../../../include/ZTools/ztools.h) reads a word. Adding a bit
  writes to the receiving set, either inline or through `extend`.
- [Set union](../../../src/ZTools/ZBitSetAdd.cpp) reads the other set through
  a `const u32*` and updates the receiving set.

Writing through this pointer into the inline storage of a const object
would be undefined. Keep reads from const sets read-only. Separate const
and mutable overloads could enforce that distinction if the source
declaration is ever reconsidered.
