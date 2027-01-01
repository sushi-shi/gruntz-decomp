#ifndef GRUNTZ_GRUNTZ_GAMELEVELINLINE_H
#define GRUNTZ_GRUNTZ_GAMELEVELINLINE_H

#include <Gruntz/GameLevel.h>
#include <RectMacros.h>
#include <Wwd/WwdGameObjectFamily.h>

static inline void SetLevelViewport(LevelCoordRect* rect, i32 w, i32 h) {
    SET_RECT_COMPONENTS(*rect, 0, 0, w - 1, h - 1);
}

#endif // GRUNTZ_GRUNTZ_GAMELEVELINLINE_H
