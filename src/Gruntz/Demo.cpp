#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/Demo.h>

#include <ButeMgr/ButeMgr.h>
#include <DinMgr2/DirectInputMgr.h>
#include <Gruntz/DemoMoverState.h>
#include <Gruntz/FortressLogic.h>
#include <Gruntz/FrameCountdown.h>
#include <Gruntz/GameRand.h>
#include <Gruntz/Grunt.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntzCommandId.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/InputDeviceGroup.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/SerialRecords.h>
#include <Ints.h>
#include <Logic/LogicEventDispatch.h>
#include <Logic/UserLogic.h>
#include <RezMgr/rezmgr.h>
#include <RezMgr/RezTypeTag.h>
#include <Wap/Wap.h>
#include <Wwd/Archiver.h>
#include <Wwd/DynamicMgr.h>
#include <Wwd/LogicState.h>
#include <Wwd/WorldMgr.h>
#include <Wwd/WwdFlags.h>

#include <fstream.h>
#include <stdlib.h>
#include <string.h>

RVA(0x0003bfa0, 0x42)
b32 CDemo::Init(CGruntzMgr* gameManager, i32 levelIndex, i32 previousStateId) {
    gameManager->m_strWorldFile.Empty();
    if (!CPlay::Init(gameManager, levelIndex, previousStateId)) {
        return false;
    }
    m_demoCountdownMs = 1200000;
    return true;
}

RVA(0x0003c010, 0x5)
void CDemo::Term() {
    CPlay::Term();
}

RVA(0x0003c030, 0x22)
b32 CDemo::OnNextLevel() {
    PostMessageA(m_mgr->GetGameWindow()->GetHwnd(), WM_COMMAND, IDX(CMD_ATTRACT), 0);
    return true;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0003c070, 0x47)
b32 CDemo::SetupDemoActors() {
    m_world->GetDynamicMgr()
        ->CreateSprite(1, 0, 0, 0, "DemoMover", WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE);
    m_world->GetDynamicMgr()
        ->CreateSprite(1, 0, 0, 9999, "DemoSign", WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE);
    return true;
}

RVA(0x0003c0e0, 0xfb)
b32 CDemo::LoadWorld(b32 reload) {
    m_world->GetLevel()->ReleaseChildren();
    CString key;
    key.Format("WORLDZ\\LEVEL%i", 1);
    CRezItm* node = m_levelResources->GetRezFromPath(key, REZ_TAG_WWD);
    if (node == NULL) {
        return false;
    }
    if (m_world->GetLevel()->LoadFromSource(node) == false) {
        return false;
    }
    m_world->GetLevel()->ResolveFillColors();
    m_world->GetLevel()->AddFlags(IDX(WWD_FLAG_NO_GRAVITY));
    return true;
}

RVA(0x0003c220, 0xa4)
b32 CDemo::OnUpdate() {
    CPlay::OnUpdate();
    if (g_joystickDevices->IsPressed(IDX(INPUT_BUTTON8))) {
        PostMessageA(m_mgr->GetGameWindow()->GetHwnd(), WM_COMMAND, IDX(CMD_MAIN_MENU), 0);
    }
    CountDown(m_demoCountdownMs, g_frameDelta);
    if (m_demoCountdownMs == 0) {
        PostMessageA(m_mgr->GetGameWindow()->GetHwnd(), WM_COMMAND, IDX(CMD_ATTRACT), 0);
    }
    return true;
}

RVA(0x0003c300, 0x183)
i32 DemoMover(CDynamic* owner) {
    CLogic* record = owner->GetLogicRecord();
    switch (static_cast<DemoMoverState>(record->GetState())) {
        case DEMO_MOVER_SCROLL_TO_TARGET: {
            i32 cameraX = record->GetWorld()->GetLevel()->m_mainPlane->GetScrollPixelX();
            i32 cameraY = record->GetWorld()->GetLevel()->m_mainPlane->GetScrollPixelY();
            if (cameraX < record->GetScrollTargetX()) {
                cameraX++;
            } else if (cameraX > record->GetScrollTargetX()) {
                cameraX--;
            }
            if (cameraY < record->GetScrollTargetY()) {
                cameraY++;
            } else if (cameraY > record->GetScrollTargetY()) {
                cameraY--;
            }

            CWorldMgr* level = record->GetWorld()->GetLevel();
            CPlane* mainPlane = level->m_mainPlane;
            mainPlane->SetScrollPosition(cameraX, cameraY);

            i32 scrollX = level->m_mainPlane->GetScrollPixelX();
            i32 scrollY = level->m_mainPlane->GetScrollPixelY();
            for (i32 i = 0; i < level->m_planes.GetSize(); i++) {
                if (i != level->m_mainIndex) {
                    CPlane* plane = static_cast<CPlane*>(level->m_planes[i]);
                    plane->SetScrollPosition(scrollX, scrollY);
                }
            }

            if (record->GetScrollTargetX() == cameraX && record->GetScrollTargetY() == cameraY) {
                record->SetState(IDX(DEMO_MOVER_CHOOSE_TARGET));
            }
            return 1;
        }
        case DEMO_MOVER_CHOOSE_TARGET: {
            record->SetScrollTargetX(
                GetRandom(record->GetWorld()->GetLevel()->m_mainPlane->GetPlanePixelWidth())
            );
            record->SetScrollTargetY(
                GetRandom(record->GetWorld()->GetLevel()->m_mainPlane->GetPlanePixelHeight())
            );
            record->SetState(IDX(DEMO_MOVER_SCROLL_TO_TARGET));
            break;
        }
    }
    return 1;
}

RVA(0x0003c500, 0x6)
i32 DemoSign(CDynamic* owner) {
    return 1;
}
