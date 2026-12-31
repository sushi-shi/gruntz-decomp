#ifndef GRUNTZ_DDRAWMGR_PALETTECOLORINLINE_H
#define GRUNTZ_DDRAWMGR_PALETTECOLORINLINE_H

#include <DDrawMgr/PaletteSize.h>
#include <Lith/BDefs.h>

static inline i32 FindNearestColor(PALETTEENTRY* pal, u8 red, u8 green, u8 blue) {
    i32 best = 0;
    i32 bestDist = SQR(red - pal->peRed) + SQR(green - pal->peGreen) + SQR(blue - pal->peBlue);
    for (i32 i = 1; i < PALETTE_ENTRY_COUNT; i++) {
        i32 dist =
            SQR(red - pal[i].peRed) + SQR(green - pal[i].peGreen) + SQR(blue - pal[i].peBlue);
        if (dist < bestDist) {
            best = i;
            bestDist = dist;
            if (dist == 0) {
                return best;
            }
        }
    }
    return best;
}

static inline u8
WeightedPaletteChannel(u8 row, u8 column, i32 rowWeight, i32 columnWeight, i32 divisor) {
    return static_cast<u8>((column * columnWeight / 100 + row * rowWeight / 100) / divisor);
}

#endif // GRUNTZ_DDRAWMGR_PALETTECOLORINLINE_H
