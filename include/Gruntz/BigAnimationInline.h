#ifndef GRUNTZ_BIGANIMATIONINLINE_H
#define GRUNTZ_BIGANIMATIONINLINE_H

#include <ButeMgr/ButeMgr.h>
#include <DDrawMgr/LogicRecord.h>
#include <DDrawMgr/LogicRecordFlags.h>
#include <Gruntz/ObjectCoordInline.h>
#include <Gruntz/UserLogic.h>
#include <Wwd/WwdGameObjectFamily.h>
#include <Wwd/WwdGameObjectFlags.h>

template<class Logic> inline void CheckLargeAnimation(Logic* logic) {
    if (logic->GetSpriteObject()->GetFrameImage() == NULL) {
        return;
    }
    if (FrameSize(logic->GetSpriteObject()->GetFrameImage()).m_x
            < g_buteMgr.GetInt("World", "BigActHeight")
        && FrameSize(logic->GetSpriteObject()->GetFrameImage()).m_y
               < g_buteMgr.GetInt("World", "BigActHeight")) {
        return;
    }

    CLogicRecord* record = logic->GetSpriteObject()->GetLogicRecord();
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
