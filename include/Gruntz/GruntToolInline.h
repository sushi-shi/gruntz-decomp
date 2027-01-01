#ifndef GRUNTZ_GRUNTTOOLINLINE_H
#define GRUNTZ_GRUNTTOOLINLINE_H

#include <Gruntz/Grunt.h>
#include <Wap32/TileGeometry.h>

static inline i32 TileCenterPixel(i32 tile) {
    return tile * TILE_SIZE_PX + TILE_HALF_PX;
}

#endif // GRUNTZ_GRUNTTOOLINLINE_H
