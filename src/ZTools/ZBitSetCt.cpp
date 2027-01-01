#include <StdAfx.h>

#include <rva.h>

#include <Utils/BitArrayWord.h>
#include <ZTools/BitSet.h>

// @identity-TODO: the original zTools file name is unknown; no surviving library carries this
// object. Claw and Get Medieval keep it away from the other members of its class.

DATA(0x0021ad28)
u32 zBitSet::defcap = UPB;

RVA_DYNINIT(0x0016d6f0, 0x5, zBitSet::ceh)
RVA_DYNINIT(0x0016d700, 0x10, zBitSet::ceh)
DATA(0x002bf408)
zErrHandler zBitSet::ceh("zBitSet: ");

RVA(0x0016d710, 0x76)
zBitSet::zBitSet() : zErrHandling(&zBitSet::ceh) {
    if (!fixup(defcap)) {
        handle(_nomem, 0xc);
    }
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0016d790, 0xb1)
zBitSet::zBitSet(u32 idx, u32 sizehint) : zErrHandling(&zBitSet::ceh) {
    u32 n = sizehint;
    if (n == 0) {
        n = defcap;
    }
    if (idx >= n) {
        n = idx + 1;
    }
    if (!fixup(n)) {
        handle(_nomem, 0xc);
    } else {
        u32* slot = body() + (idx >> BITARRAY_WORD_SHIFT);
        *slot |= 1u << (idx & BITARRAY_BIT_MASK);
    }
}
