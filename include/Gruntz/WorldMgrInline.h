#ifndef GRUNTZ_GRUNTZ_WORLDMGRINLINE_H
#define GRUNTZ_GRUNTZ_WORLDMGRINLINE_H

#include <Gruntz/WorldMgr.h>
#include <RectMacros.h>
#include <Wap/Dynamic.h>

static inline void SetLevelViewport(LevelCoordRect* rect, i32 w, i32 h) {
    SET_RECT_COMPONENTS(*rect, 0, 0, w - 1, h - 1);
}

#endif // GRUNTZ_GRUNTZ_WORLDMGRINLINE_H
