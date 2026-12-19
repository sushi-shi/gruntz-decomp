#include <StdAfx.h>

#include <rva.h>

#include <Utils/BitArrayWord.h>
#include <ZTools/BitSet.h>
#include <ZTools/Error.h>

#include <stdlib.h>
#include <string.h>

RVA(0x00193640, 0x40)
zBitSet& zBitSet::extend(u32 idx) {
    if (realloc(idx + 1)) {
        body()[idx >> BITARRAY_WORD_SHIFT] |= 1u << (idx & BITARRAY_BIT_MASK);
    }
    return *this;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00193680, 0x5e)
zBitSet& zBitSet::operator+=(const zBitSet& that) {
    if (that.m_capacity > m_capacity) {
        if (!realloc(that.m_capacity)) {
            return *this;
        }
    }
    i32 nwords = static_cast<i32>((that.m_capacity + 1) >> BITARRAY_WORD_SHIFT);
    const u32* obuf = that.body();
    u32* tbuf = body();
    for (i32 i = 0; i < nwords; i++) {
        tbuf[i] |= obuf[i];
    }
    return *this;
}

#pragma function(memcpy)
// @early-stop
RVA(0x001936e0, 0xd3)
i32 zBitSet::realloc(u32 nbits) {
    u32 ndwords = (nbits >> BITARRAY_WORD_SHIFT) + ((nbits & BITARRAY_BIT_MASK) != 0);
    u32* nbuf;
    if (m_capacity > BITARRAY_WORD_BITS) {
        nbuf = static_cast<u32*>(::realloc(m_words, ndwords * sizeof(*nbuf)));
        if (!nbuf) {
            goto fail;
        }
        u32 oldn = m_capacity >> BITARRAY_WORD_SHIFT;
        memset(nbuf + oldn, 0, (ndwords - oldn) * sizeof(*nbuf));
    } else {
        nbuf = static_cast<u32*>(malloc(ndwords * sizeof(*nbuf)));
        if (!nbuf) {
            goto fail;
        }
        memset(nbuf, 0, ndwords * sizeof(*nbuf));
        memcpy(nbuf, &m_inline, sizeof(m_inline));
    }
    m_words = nbuf;
    m_capacity = ndwords * BITARRAY_WORD_BITS;
    return 1;
fail:
    handle(_nomem, 0xc);
    return 0;
}
