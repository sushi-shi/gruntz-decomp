#ifndef GRUNTZ_BOOTYSTATEACTIVATE_H
#define GRUNTZ_BOOTYSTATEACTIVATE_H

#include <rva.h>

#include <DDrawMgr/DDrawSurfaceMgr.h>
#include <DDrawMgr/DynamicMgr.h>
#include <Enums.h>
#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/GlyphStringDraw.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/SoundInline.h>
#include <Gruntz/SoundMgr.h>
#include <Gruntz/String.h>
#include <Gruntz/WarpLetter.h>
#include <Ints.h>
#include <Wwd/WwdGameObjectFlags.h>

class CWap;

GZ_ENUM_CONST_BEGIN(BootyCheatConstants)
    BOOTY_CHEATS_PER_AREA = 3,
    BOOTY_CHEAT_GAME_PERFECT = 24,
    BOOTY_CHEAT_COUNT = 25,
    CHEAT_CODE_SHIFT = 61
GZ_ENUM_CONST_END(BootyCheatConstants)

GZ_ENUM_CONST_BEGIN(BootyScreenConstants)
    BOOTY_FRAME_MS = 33,
    PERFECT_MARGIN_PX = 130,
    WARPLETTER_Y = 220,
    WARPLETTER_START_Y = 500
GZ_ENUM_CONST_END(BootyScreenConstants)

struct BootyCheatInfo {
    char m_encodedCode[32];
    char m_description[128];
};

#define STAT(getter, field)                                                                        \
    ((m_showAreaSummary && g_gameReg->GetGameStats()->IsCurrentAreaComplete())                     \
         ? g_gameReg->GetGameStats()->getter()                                                     \
         : g_gameReg->GetGameStats()->field)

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

inline void PlayCueAtVolume(CSoundMgr* registry, const char* key, i32 volumePercent, b32 looping) {
    if (!registry->IsSilent()) {
        CSound* cue = registry->FindCue(key);
        if (cue != NULL) {
            PlaySoundCueIfElapsed(cue, volumePercent, 0, 0, looping);
        }
    }
}

inline void DecodeCheatCode(CString* code) {
    for (i32 i = 0; i < code->GetLength(); i++) {
        code->SetAt(i, static_cast<char>((*code)[i] - CHEAT_CODE_SHIFT));
    }
}

inline void GetWarpLetterName(CString* letter, i32 index) {
    switch (static_cast<WarpLetter>(index)) {
        case WARPLETTER_W:
            *letter = "W";
            break;
        case WARPLETTER_A:
            *letter = "A";
            break;
        case WARPLETTER_R:
            *letter = "R";
            break;
        case WARPLETTER_P:
            *letter = "P";
            break;
    }
}

inline i32 SumCounts(const i32* counts, i32 size) {
    i32 sum = 0;
    for (i32 i = 0; i < size; i++) {
        sum += counts[i];
    }
    return sum;
}

#endif // GRUNTZ_BOOTYSTATEACTIVATE_H
