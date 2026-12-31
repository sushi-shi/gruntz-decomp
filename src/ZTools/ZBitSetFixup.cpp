#include <StdAfx.h>

#include <rva.h>

#include <Utils/BitArrayWord.h>
#include <ZTools/BitSet.h>

#include <stdlib.h>
#include <string.h>

// @identity-TODO: the original zTools file name is unknown; no surviving library carries this
// object. The retail contribution band proves only that it is its own translation unit.

RVA(0x0016e100, 0x7f)
i32 zBitSet::fixup(u32 nbits) {
    if (nbits > BITARRAY_WORD_BITS) {
        m_capacity = (nbits >> BITARRAY_WORD_SHIFT) + ((nbits & BITARRAY_BIT_MASK) != 0);
        m_words = static_cast<u32*>(malloc(m_capacity * sizeof(*m_words)));
        if (!m_words) {
            return 0;
        }
        memset(m_words, 0, m_capacity * sizeof(*m_words));
        m_capacity *= BITARRAY_WORD_BITS;
        return 1;
    }
    m_inline = 0;
    m_capacity = BITARRAY_WORD_BITS;
    return 1;
}
