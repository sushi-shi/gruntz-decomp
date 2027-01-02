#include <StdAfx.h>

#include <rva.h>

#include <Utils/BitArrayWord.h>
#include <ZTools/BitSet.h>
#include <ZTools/Error.h>

#include <errno.h>
#include <stdlib.h>
#include <string.h>

RVA(0x001936e0, 0xd3)
i32 zBitSet::realloc(u32 nbits) {
    i32 ndwords = (nbits >> BITARRAY_WORD_SHIFT) + ((nbits & BITARRAY_BIT_MASK) != 0);
    u32* nbuf;
    if (max > UPB) {
        nbuf = static_cast<u32*>(::realloc(_body, ndwords * sizeof(*nbuf)));
        if (!nbuf) {
            goto fail;
        }
        u32 oldn = max >> BITARRAY_WORD_SHIFT;
        memset(nbuf + oldn, 0, (ndwords - oldn) * sizeof(*nbuf));
    } else {
        nbuf = static_cast<u32*>(malloc(ndwords * sizeof(*nbuf)));
        if (!nbuf) {
            goto fail;
        }
        memset(nbuf, 0, ndwords * sizeof(*nbuf));
        memmove(nbuf, &m_inline, sizeof(m_inline));
    }
    _body = nbuf;
    max = ndwords * UPB;
    return 1;
fail:
    handle(_nomem, ENOMEM);
    return 0;
}
