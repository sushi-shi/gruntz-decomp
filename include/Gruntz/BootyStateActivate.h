#ifndef GRUNTZ_BOOTYSTATEACTIVATE_H
#define GRUNTZ_BOOTYSTATEACTIVATE_H

#include <rva.h>

#include <DDrawMgr/DDrawSurfaceMgr.h>
#include <DDrawMgr/DynamicMgr.h>
#include <Enums.h>
#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/GlyphStringDraw.h>
#include <Gruntz/GruntzMgr.h>
#include <Ints.h>
#include <Wwd/WwdGameObjectFlags.h>

class CWap;

GZ_ENUM_BEGIN(SecretBonusTier)
    SECRET_BONUS_TIER_ONE = 1,
    SECRET_BONUS_TIER_TWO = 2,
    SECRET_BONUS_TIER_THREE = 3
GZ_ENUM_END(SecretBonusTier)

GZ_ENUM_CONST_BEGIN(BootyEffectCount)
    BOOTY_EXPLOSION_COUNT = 8
GZ_ENUM_CONST_END(BootyEffectCount)

inline CSprite* CreateSimpleAnimationSprite(i32 sortKey) {
    return g_gameReg->World()->ChildGroup()->CreateSprite(
        0,
        0,
        0,
        sortKey,
        "SimpleAnimation",
        WWD_GAME_OBJECT_FLAGS_NO_HIT_ALWAYS_ACTIVE
    );
}

inline i32 GetScreenX(const CDynamic* object) {
    return object->m_screenX;
}

inline i32 GetScreenY(const CDynamic* object) {
    return object->m_screenY;
}

inline void SetScreenX(CDynamic* object, i32 x) {
    object->m_screenX = x;
}

inline void SetScreenY(CDynamic* object, i32 y) {
    object->m_screenY = y;
}

#endif // GRUNTZ_BOOTYSTATEACTIVATE_H
