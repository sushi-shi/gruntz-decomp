#include <StdAfx.h>

#include <rva.h>

#include <ZTools/BitSet.h>

#include <ctype.h>
#include <iostream.h>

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

RVA(0x00193140, 0x1fa)
istream& operator>>(istream& accum, zBitSet& bits) {
    if (accum.ipfx(0)) {
        i32 bit;
        char ch;
        accum >> ch;
        if (!accum) {
            return accum;
        }
        if (ch != '[') {
            accum.putback(ch);
            if (isdigit(ch)) {
                accum >> bit;
                bits += bit;
            } else {
                accum.clear(accum.rdstate() | ios::failbit);
            }
            return accum;
        }

        for (;;) {
            accum >> ws;
            if (!accum) {
                return accum;
            }
            bit = -1;
            accum >> bit;
            if (!accum) {
                return accum;
            }
            if (bit == -1) {
                return accum;
            }
            bits += bit;

            accum >> ch;
            if (!accum) {
                return accum;
            }
            if (ch == ',') {
                continue;
            }
            if (ch == ']') {
                return accum;
            }
            accum.putback(ch);
            if (isdigit(ch)) {
                continue;
            }
            accum.clear(accum.rdstate() | ios::failbit);
            return accum;
        }
    }
    return accum;
}
