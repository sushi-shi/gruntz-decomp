#ifndef GRUNTZ_ZTOOLS_BITSET_H
#define GRUNTZ_ZTOOLS_BITSET_H

#include <Utils/BitArrayWord.h>
#include <ZTools/Error.h>

class istream;
class ostream;

class zBitSet : public zErrHandling {
    friend ostream& operator<<(ostream& accum, const zBitSet& bits);
    friend istream& operator>>(istream& accum, zBitSet& bits);

public:
    zBitSet();
    zBitSet(u32 idx, u32 sizehint = 0);
    zBitSet(const char* tokens, u32 minSize = 0);
    virtual ~zBitSet() OVERRIDE;

    static ehm_t class_error_mode(ehm_t em) {
        return ceh.setmode(em);
    }

    zBitSet& operator=(const zBitSet& that);
    zBitSet& operator+=(u32 idx) {
        if (idx >= m_capacity) {
            return extend(idx);
        }
        body()[idx >> BITARRAY_WORD_SHIFT] |= 1u << (idx & BITARRAY_BIT_MASK);
        return *this;
    }
    zBitSet& operator+=(const zBitSet& that);

    i32 operator()(u32 idx) const {
        if (idx >= m_capacity) {
            return 0;
        }
        return (body()[idx >> BITARRAY_WORD_SHIFT] & (1u << (idx & BITARRAY_BIT_MASK))) != 0;
    }

private:
    u32* body() const {
        return m_capacity > BITARRAY_WORD_BITS ? m_words : const_cast<u32*>(&m_inline);
    }
    zBitSet& extend(u32 idx);
    i32 fixup(u32 nbits);
    i32 realloc(u32 nbits);

    static u32 defcap;
    u32 m_capacity;
    union {
        u32* m_words;
        u32 m_inline;
    };
    static zErrHandler ceh;
};

#endif // GRUNTZ_ZTOOLS_BITSET_H
