# Mutable storage returned by `zBitSet::body() const`

[All sites](README.md) · [Declaration in BitSet.h](../../../include/ZTools/BitSet.h#L42)

```cpp
u32* body() const {
    return m_capacity > UPB ? m_words : const_cast<u32*>(&m_inline);
}
```

A set holds up to one word of bits in `m_inline`. Larger sets keep a pointer
to allocated words in the same union. In a const member function, the address
of the inline word has type `const u32*`. The pointer to allocated words still
has mutable elements. The cast lets the two branches return the same pointer
type.

The surviving [ZTools declaration](https://github.com/osgcc/no-one-lives-forever/blob/dfbe22fb4cc01bf7e5f54a79174fa8f108dd2f54/LT2/lithshared/incs/ztools.h#L368-L380)
returns a mutable word pointer from a const member function. It uses the
pointer field itself for inline storage. The typed union here gives that
word its own name. The [lineage ledger](../../../config/lithtech_lineage.tsv)
records the source revision and blob under `hs-bitset-body`.

## Callers

- The [constructors](../../../src/ZTools/ZBitSetCt.cpp), the
  [one from a text](../../../src/ZTools/ZBitSetParse.cpp) and the
  [assignment operator](../../../src/ZTools/ZBitSetAssign.cpp) write to the
  destination set. Assignment reads the source through
  `memcpy`'s const input.
- [Bit lookup](../../../include/ZTools/BitSet.h) reads a word. Adding a bit
  writes to the receiving set, either inline or through `extend`.
- [Set union](../../../src/ZTools/ZBitSetAdd.cpp) reads the other set through
  a `const u32*` and updates the receiving set.

Writing through this pointer into the inline storage of a const object
would be undefined. Keep reads from const sets read-only. Separate const
and mutable overloads could enforce that distinction if the source
declaration is ever reconsidered.
