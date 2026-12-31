#include <StdAfx.h>

#include <rva.h>

#include <Utils/BitArrayWord.h>
#include <ZTools/BitSet.h>

#include <ctype.h>
#include <stdlib.h>
#include <string.h>

// @identity-TODO: the original zTools file name is unknown; no surviving library carries this
// object. The retail contribution band proves only that it is its own translation unit.

#undef isspace
#undef isdigit

DATA(0x0021ad28)
u32 zBitSet::defcap = BITARRAY_WORD_BITS;

RVA_DYNINIT(0x0016d6f0, 0x5, zBitSet::ceh)
RVA_DYNINIT(0x0016d700, 0x10, zBitSet::ceh)
DATA(0x002bf408)
zErrHandler zBitSet::ceh("zBitSet: ");

RVA(0x0016d2a0, 0x26)
zBitSet::~zBitSet() {
    if (m_capacity > BITARRAY_WORD_BITS) {
        free(m_words);
    }
}

RVA_COMPGEN(0x0016d2d0, 0x1e, ??_GzBitSet@@UAEPAXI@Z)
RVA(0x0016d2f0, 0xac)
zBitSet& zBitSet::operator=(const zBitSet& that) {
    if (this != &that) {
        if (m_capacity != that.m_capacity) {
            if (m_capacity > BITARRAY_WORD_BITS) {
                delete[] m_words;
            }
            if (that.m_capacity > BITARRAY_WORD_BITS) {
                m_words = static_cast<u32*>(
                    malloc((that.m_capacity >> BITARRAY_WORD_SHIFT) * sizeof(*m_words))
                );
                if (!m_words) {
                    handle(_nomem, 0xc);
                    m_capacity = BITARRAY_WORD_BITS;
                    return *this;
                }
            }
            m_capacity = that.m_capacity;
        }
        memmove(body(), that.body(), m_capacity >> 3);
    }
    return *this;
}

RVA(0x0016d3a0, 0x344)
zBitSet::zBitSet(const char* tokens, u32 minSize) : zErrHandling(&zBitSet::ceh) {
    const char* start;
    const char* q;
    if (tokens == NULL) {
        handle(_nullparg, 0x16);
        return;
    }
    if (minSize == 0) {
        minSize = defcap;
    }

    u32 maxv = 0;
    const char* p = tokens;
    if (isspace(*p)) {
        do {
            ++p;
        } while (isspace(*p));
    }
    if (*p == 0) {
        if (fixup(minSize)) {
            return;
        }
        goto oom;
    }
    if (!isdigit(*p)) {
        goto badchar;
    }

    start = p;
    while (*p != 0) {
        u32 v = 0;
        i32 sawSep = 0;
        while (isdigit(*p)) {
            v = v * 10 + (*p - '0');
            ++p;
        }
        maxv = max(v, maxv);
        if (*p == 0) {
            break;
        }
        while (!isdigit(*p)) {
            if (*p == 0) {
                break;
            }
            if (sawSep && *p != ' ') {
                goto badchar;
            }
            if (strchr(" ,-", *p) == NULL) {
                goto badchar;
            }
            if (*p != ' ') {
                sawSep = 1;
            }
            ++p;
        }
    }

    maxv = max(minSize, maxv);
    if (!fixup(maxv)) {
        goto oom;
    }

    q = start;
    while (*q != 0) {
        u32 v = 0;
        while (isdigit(*q)) {
            v = v * 10 + (*q - '0');
            ++q;
        }
        {
            u32* band = body();
            band[v >> BITARRAY_WORD_SHIFT] |= 1u << (v & BITARRAY_BIT_MASK);
        }
        if (*q == 0) {
            break;
        }
        if (isspace(*q)) {
            do {
                ++q;
            } while (isspace(*q));
        }
        char sep = *q;
        ++q;
        if (isspace(*q)) {
            do {
                ++q;
            } while (isspace(*q));
        }
        if (sep == '-') {
            u32 rangeEnd = 0;
            if (*q == 0) {
                break;
            }
            while (isdigit(*q)) {
                rangeEnd = rangeEnd * 10 + (*q - '0');
                ++q;
            }
            if (v > rangeEnd) {
                u32 t = v;
                v = rangeEnd;
                rangeEnd = t;
            }
            for (++v; v <= rangeEnd; ++v) {
                u32* band = body();
                band[v >> BITARRAY_WORD_SHIFT] |= 1u << (v & BITARRAY_BIT_MASK);
            }
            if (*q == 0) {
                break;
            }
            while (*q != 0 && !isdigit(*q)) {
                ++q;
            }
        }
    }
    return;

oom: {
    handle(_nomem, 0xc);
    return;
}
badchar: {
    handle(_badarg, 0x16);
    return;
}
}

RVA(0x0016d710, 0x76)
zBitSet::zBitSet() : zErrHandling(&zBitSet::ceh) {
    if (!fixup(defcap)) {
        handle(_nomem, 0xc);
    }
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0016d790, 0xb1)
zBitSet::zBitSet(u32 idx, u32 sizehint) : zErrHandling(&zBitSet::ceh) {
    u32 n = sizehint;
    if (n == 0) {
        n = defcap;
    }
    if (idx >= n) {
        n = idx + 1;
    }
    if (!fixup(n)) {
        handle(_nomem, 0xc);
    } else {
        u32* slot = body() + (idx >> BITARRAY_WORD_SHIFT);
        *slot |= 1u << (idx & BITARRAY_BIT_MASK);
    }
}
