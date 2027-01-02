#include <StdAfx.h>

#include <rva.h>

#include <ZTools/ztools.h>

RVA(0x0016e1d0, 0x4b)
i32 zErrHandler::srch(void* o) {
    i32 lo = 0;
    i32 hi = ndh - 1;
    long cmp;
    if (hi >= 0) {
        do {
            slot = (lo + hi) / 2;
            // PROVEN: the table search compares signed 32-bit object-address differences.
            cmp = reinterpret_cast<long>(dl[slot].object) - reinterpret_cast<long>(o);
            if (cmp < 0) {
                lo = slot + 1;
            } else if (cmp <= 0) {
                return slot;
            } else {
                hi = slot - 1;
            }
        } while (lo <= hi);
    }
    slot = hi + 1;
    return -1;
}
