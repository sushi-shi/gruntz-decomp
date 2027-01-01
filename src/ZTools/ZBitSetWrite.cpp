#include <StdAfx.h>

#include <rva.h>

#include <ZTools/BitSet.h>

#include <iostream.h>

// @identity-TODO: the original zTools file name is unknown; no surviving library carries this
// object.

RVA(0x00193080, 0xb5)
ostream& operator<<(ostream& accum, const zBitSet& bits) {
    if (accum.opfx()) {
        long saved = accum.flags();
        accum << '[';
        b32 first = true;
        for (u32 i = 0; i < bits.m_capacity; i++) {
            if (bits(i)) {
                if (!first) {
                    accum << ' ';
                }
                accum << i;
                first = false;
            }
        }
        accum << ']';
        accum.flags(saved);
    }
    accum.osfx();
    return accum;
}
