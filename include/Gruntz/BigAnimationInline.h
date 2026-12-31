#ifndef GRUNTZ_BIGANIMATIONINLINE_H
#define GRUNTZ_BIGANIMATIONINLINE_H

#include <ButeMgr/ButeMgr.h>
#include <DDrawMgr/LogicRecord.h>
#include <DDrawMgr/LogicRecordFlags.h>
#include <Gruntz/UserLogic.h>
#include <Image/CImage.h>
#include <Wwd/WwdGameObjectFamily.h>
#include <Wwd/WwdGameObjectFlags.h>

template<class Logic> inline void CheckLargeAnimation(Logic* logic) {
    CImage* frame = logic->GetSpriteObject()->GetFrameImage();
    if (frame == NULL) {
        return;
    }

    i32 width = frame->GetWidth();
    if (width < g_buteMgr.GetInt("World", "BigActHeight")) {
        frame = logic->GetSpriteObject()->GetFrameImage();
        i32 height = frame->GetHeight();
        if (height < g_buteMgr.GetInt("World", "BigActHeight")) {
            return;
        }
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
