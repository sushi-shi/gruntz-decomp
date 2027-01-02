#include <StdAfx.h>

#include <rva.h>

#include <Utils/BitArrayWord.h>
#include <ZTools/BitSet.h>

#include <stdlib.h>
#include <string.h>

RVA(0x0016e100, 0x7f)
i32 zBitSet::fixup(u32 nbits) {
    if (nbits > UPB) {
        max = (nbits >> BITARRAY_WORD_SHIFT) + ((nbits & BITARRAY_BIT_MASK) != 0);
        _body = static_cast<u32*>(malloc(max * sizeof(*_body)));
        if (!_body) {
            return 0;
        }
        memset(_body, 0, max * sizeof(*_body));
        max *= UPB;
        return 1;
    }
    m_inline = 0;
    max = UPB;
    return 1;
}
