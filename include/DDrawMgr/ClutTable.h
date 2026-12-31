#ifndef DDRAWMGR_CLUTTABLE_H
#define DDRAWMGR_CLUTTABLE_H

#include <DDrawMgr/PixelShift.h>
#include <Enums.h>
#include <Ints.h>

GZ_ENUM_CONST_BEGIN(ClutTableLayout)
    CLUT_CHANNEL_ENTRY_COUNT = 0x8000,
    CLUT_CHANNEL_COUNT = 3,
    CLUT_ENTRY_COUNT = CLUT_CHANNEL_COUNT * CLUT_CHANNEL_ENTRY_COUNT,
    CLUT_GREEN_OFFSET = 0,
    CLUT_BLUE_OFFSET = CLUT_CHANNEL_ENTRY_COUNT,
    CLUT_RED_OFFSET = CLUT_CHANNEL_ENTRY_COUNT * 2,
    CLUT_BLEND_LEVEL_COUNT = 32,
    CLUT_BLEND_PERCENT_MAX = 100,
    CLUT_LEVEL_BYTE_SHIFT = 11,
    CLUT_CHANNEL_VALUE_BYTE_SHIFT = 6,
    CLUT_ALPHA_BANK_ENTRY_COUNT = 0x400,
    CLUT_ALPHA_LEVEL_SHIFT = 3,
    CLUT_ALPHA_NIBBLE_SHIFT = 4,
    CLUT_ALPHA_INDEX_SHIFT = 12
GZ_ENUM_CONST_END(ClutTableLayout)

// Index of a source and destination pixel pair in one level's channel table: the
// source's five channel bits below the destination's.
#define CLUT555_RED_INDEX(src, dst)                                                                \
    (((src) >> RGB555_RED_UP) + (((dst) >> PIXEL16_GREEN_UP) & ~RGB555_CHANNEL_MASK))
#define CLUT555_GREEN_INDEX(src, dst)                                                              \
    ((((src) >> PIXEL16_GREEN_UP) & RGB555_CHANNEL_MASK)                                           \
     + ((((dst) >> PIXEL16_GREEN_UP) & RGB555_CHANNEL_MASK) << RGB555_CHANNEL_BITS))
#define CLUT565_RED_INDEX(src, dst)                                                                \
    (((src) >> RGB565_RED_UP) + (((dst) >> RGB565_GREEN_TO_5_SHIFT) & ~RGB555_CHANNEL_MASK))
#define CLUT565_GREEN_INDEX(src, dst)                                                              \
    ((((src) >> RGB565_GREEN_TO_5_SHIFT) & RGB555_CHANNEL_MASK)                                    \
     + ((((dst) >> RGB565_GREEN_TO_5_SHIFT) & RGB555_CHANNEL_MASK) << RGB555_CHANNEL_BITS))
#define CLUT_BLUE_INDEX(src, dst)                                                                  \
    (((src) & RGB555_CHANNEL_MASK) + (((dst) & RGB555_CHANNEL_MASK) << RGB555_CHANNEL_BITS))

extern u16 g_clut[CLUT_ENTRY_COUNT];

union ClutByteCursor {
    u8* m_bytes;
    u16* m_words;
};

static inline u16* ClutAtByteOffset(u32 byteOffset) {
    ClutByteCursor cursor;
    cursor.m_words = g_clut;
    cursor.m_bytes += byteOffset;
    return cursor.m_words;
}

static inline u16 Clut16(u32 byteOffset) {
    return *ClutAtByteOffset(byteOffset);
}

static inline void ClutStore16(u32 byteOffset, u16 v) {
    *ClutAtByteOffset(byteOffset) = v;
}

#endif // DDRAWMGR_CLUTTABLE_H
