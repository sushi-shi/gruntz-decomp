#ifndef GRUNTZ_BIGANIMATIONINLINE_H
#define GRUNTZ_BIGANIMATIONINLINE_H

#include <ButeMgr/ButeMgr.h>
#include <DDrawMgr/Logic.h>
#include <DDrawMgr/LogicFlags.h>
#include <Gruntz/ObjectCoordInline.h>
#include <Gruntz/UserLogic.h>
#include <Wap/Dynamic.h>
#include <Wwd/WwdGameObjectFlags.h>

template<class Logic> inline void CheckLargeAnimation(Logic* logic) {
    if (logic->GetSpriteObject()->GetFrameImage() == NULL) {
        return;
    }
    // Retail bug: the width of the image is held against the limit for the height, too; a limit
    // for the width is never read.
    if (FrameSize(logic->GetSpriteObject()->GetFrameImage()).x
            < g_ButeMgr.GetInt("World", "BigActHeight")
        && FrameSize(logic->GetSpriteObject()->GetFrameImage()).y
               < g_ButeMgr.GetInt("World", "BigActHeight")) {
        return;
    }

    CLogic* record = logic->GetSpriteObject()->GetLogicRecord();
    if (record != NULL) {
        record->ClearFlags(
            IDX(LOGIC_RECORD_FLAG_SMALL_ACTIVE_REGION) | IDX(LOGIC_RECORD_FLAG_KEEP_ACTIVE)
        );
        logic->GetSpriteObject()->GetLogicRecord()->AddFlags(
            IDX(LOGIC_RECORD_FLAG_LARGE_ACTIVE_REGION)
        );
        logic->m_wwdObject->ClearFlags(
            IDX(WWD_GAME_OBJECT_FLAG_SMALL_ACTIVE_REGION) | IDX(WWD_GAME_OBJECT_FLAG_ALWAYS_ACTIVE)
        );
        logic->SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_LARGE_ACTIVE_REGION));
    }
}

#endif // GRUNTZ_BIGANIMATIONINLINE_H
