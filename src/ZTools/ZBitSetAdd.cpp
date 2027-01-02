#include <StdAfx.h>

#include <rva.h>

#include <Utils/BitArrayWord.h>
#include <ZTools/BitSet.h>

RVA(0x00193640, 0x40)
zBitSet& zBitSet::extend(u32 idx) {
    if (realloc(idx + 1)) {
        body()[idx >> 5] |= 1u << (idx & 31);
    }
    return *this;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00193680, 0x5e)
zBitSet& zBitSet::operator+=(const zBitSet& that) {
    if (that.max > max) {
        if (!realloc(that.max)) {
            return *this;
        }
    }
    i32 nwords = (that.max + 1) >> 5;
    const u32* obuf = that.body();
    u32* tbuf = body();
    for (i32 i = 0; i < nwords; i++) {
        tbuf[i] |= obuf[i];
    }
    return *this;
}
