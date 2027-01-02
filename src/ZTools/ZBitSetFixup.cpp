#include <StdAfx.h>

#include <rva.h>

#include <ZTools/ztools.h>

#include <stdlib.h>
#include <string.h>

RVA(0x0016e100, 0x7f)
i32 zBitSet::fixup(u32 nbits) {
    if (nbits > UPB) {
        max = (nbits >> 5) + ((nbits & 31) != 0);
        _body = static_cast<u32*>(malloc(max * sizeof(*_body)));
        if (!_body) {
            return 0;
        }
        memset(_body, 0, max * sizeof(*_body));
        max *= UPB;
        return 1;
    }
    _body = NULL;
    max = UPB;
    return 1;
}
