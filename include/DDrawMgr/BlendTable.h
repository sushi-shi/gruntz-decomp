#ifndef DDRAWMGR_BLENDTABLE_H
#define DDRAWMGR_BLENDTABLE_H

#include <DDrawMgr/PixelShift.h>
#include <Enums.h>
#include <Ints.h>

GZ_ENUM_CONST_BEGIN(BlendTableLayout)
    BLEND_LEVEL_COUNT = 32,
    BLEND_CHANNEL_VALUE_COUNT = 32,
    BLEND_LEVEL_SHIFT = 3
GZ_ENUM_CONST_END(BlendTableLayout)

// Index into one blend level: five bits of the destination channel above the
// source's.
#define BLEND555_RED_INDEX(src, dst)                                                               \
    (((src) >> RGB555_RED_UP) + (((dst) >> PIXEL16_GREEN_UP) & ~RGB555_CHANNEL_MASK))
#define BLEND555_GREEN_INDEX(src, dst)                                                             \
    ((((src) >> PIXEL16_GREEN_UP) & RGB555_CHANNEL_MASK)                                           \
     + ((((dst) >> PIXEL16_GREEN_UP) & RGB555_CHANNEL_MASK) << RGB555_CHANNEL_BITS))
#define BLEND565_RED_INDEX(src, dst)                                                               \
    (((src) >> RGB565_RED_UP) + (((dst) >> RGB565_GREEN_TO_5_SHIFT) & ~RGB555_CHANNEL_MASK))
#define BLEND565_GREEN_INDEX(src, dst)                                                             \
    ((((src) >> RGB565_GREEN_TO_5_SHIFT) & RGB555_CHANNEL_MASK)                                    \
     + ((((dst) >> RGB565_GREEN_TO_5_SHIFT) & RGB555_CHANNEL_MASK) << RGB555_CHANNEL_BITS))
#define BLEND_BLUE_INDEX(src, dst)                                                                 \
    (((src) & RGB555_CHANNEL_MASK) + (((dst) & RGB555_CHANNEL_MASK) << RGB555_CHANNEL_BITS))

// Each channel of a blended 16-bit pixel, in place: [level][destination][source].
extern u16 g_BlendGreen[BLEND_LEVEL_COUNT][BLEND_CHANNEL_VALUE_COUNT][BLEND_CHANNEL_VALUE_COUNT];
extern u16 g_BlendBlue[BLEND_LEVEL_COUNT][BLEND_CHANNEL_VALUE_COUNT][BLEND_CHANNEL_VALUE_COUNT];
extern u16 g_BlendRed[BLEND_LEVEL_COUNT][BLEND_CHANNEL_VALUE_COUNT][BLEND_CHANNEL_VALUE_COUNT];

#endif // DDRAWMGR_BLENDTABLE_H
