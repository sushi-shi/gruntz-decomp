#include <StdAfx.h>

#include <rva.h>

#include <Utils/BitArrayWord.h>
#include <ZTools/BitSet.h>

#include <stdlib.h>
#include <string.h>

RVA(0x0016d2f0, 0xac)
zBitSet& zBitSet::operator=(const zBitSet& that) {
    if (this != &that) {
        if (max != that.max) {
            if (max > UPB) {
                delete[] _body;
            }
            if (that.max > UPB) {
                _body =
                    static_cast<u32*>(malloc((that.max >> BITARRAY_WORD_SHIFT) * sizeof(*_body)));
                if (!_body) {
                    handle(_nomem, 0xc);
                    max = UPB;
                    return *this;
                }
            }
            max = that.max;
        }
        memmove(body(), that.body(), max >> 3);
    }
    return *this;
}
