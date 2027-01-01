#include <StdAfx.h>

#include <rva.h>

#include <Utils/BitArrayWord.h>
#include <ZTools/BitSet.h>

#include <stdlib.h>
#include <string.h>

// @identity-TODO: the original zTools file name is unknown; no surviving library carries this
// object.

RVA(0x0016d2f0, 0xac)
zBitSet& zBitSet::operator=(const zBitSet& that) {
    if (this != &that) {
        if (m_capacity != that.m_capacity) {
            if (m_capacity > UPB) {
                delete[] m_words;
            }
            if (that.m_capacity > UPB) {
                m_words = static_cast<u32*>(
                    malloc((that.m_capacity >> BITARRAY_WORD_SHIFT) * sizeof(*m_words))
                );
                if (!m_words) {
                    handle(_nomem, 0xc);
                    m_capacity = UPB;
                    return *this;
                }
            }
            m_capacity = that.m_capacity;
        }
        memmove(body(), that.body(), m_capacity >> 3);
    }
    return *this;
}
