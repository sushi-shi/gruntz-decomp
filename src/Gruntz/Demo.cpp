#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/Demo.h>

#include <ButeMgr/ButeMgr.h>
#include <DDrawMgr/DDrawChildGroup.h>
#include <DDrawMgr/DDrawSurfaceMgr.h>
#include <DinMgr2/DirectInputMgr2.h>
#include <Gruntz/DemoMoverState.h>
#include <Gruntz/ExitTrigger.h>
#include <Gruntz/FortressFlag.h>
#include <Gruntz/FrameCountdown.h>
#include <Gruntz/GameLevel.h>
#include <Gruntz/GameObjectLogicTypes.h>
#include <Gruntz/GameRand.h>
#include <Gruntz/Grunt.h>
#include <Gruntz/GruntCreationPoint.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntPuddle.h>
#include <Gruntz/GruntStartingPoint.h>
#include <Gruntz/GruntzCommandId.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/InputDeviceGroup.h>
#include <Gruntz/LogicEventDispatch.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SecretLevelTrigger.h>
#include <Gruntz/SecretTeleporterTrigger.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/SerialRecords.h>
#include <Gruntz/Teleporter.h>
#include <Gruntz/UserLogic.h>
#include <Gruntz/Warlord.h>
#include <Gruntz/Wormhole.h>
#include <Ints.h>
#include <Io/FileMem.h>
#include <RezMgr/rezmgr.h>
#include <RezMgr/RezTypeTag.h>
#include <Wwd/LogicRecordEvent.h>

#include <fstream.h>
#include <stdlib.h>
#include <string.h>

RVA(0x0003bfa0, 0x42)
b32 CDemo::LoadGameAssetNamespaces(CGruntzMgr* gameManager, i32 levelIndex, i32 previousStateId) {
    gameManager->m_strWorldFile.Empty();
    if (!CPlay::LoadGameAssetNamespaces(gameManager, levelIndex, previousStateId)) {
        return false;
    }
    m_demoCountdownMs = 1200000;
    return true;
}

RVA(0x0003c010, 0x5)
void CDemo::ReleaseResources() {
    CPlay::ReleaseResources();
}

RVA(0x0003c030, 0x22)
b32 CDemo::CompleteLevel() {
    PostMessageA(m_mgr->GetGameWindow()->GetHwnd(), WM_COMMAND, IDX(CMD_ATTRACT), 0);
    return true;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0003c070, 0x47)
b32 CDemo::SetupDemoActors() {
    m_world->ChildGroup()
        ->CreateSprite(1, 0, 0, 0, "DemoMover", WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE);
    m_world->ChildGroup()
        ->CreateSprite(1, 0, 0, 9999, "DemoSign", WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE);
    return true;
}

RVA(0x0003c0e0, 0xfb)
b32 CDemo::LoadLevelWorld(b32 reload) {
    m_world->GetLevel()->ReleaseChildren();
    CString key;
    key.Format("WORLDZ\\LEVEL%i", 1);
    CRezItm* node = m_levelResources->GetRezFromPath(key, REZ_TAG_WWD);
    if (node == NULL) {
        return false;
    }
    if (m_world->GetLevel()->LoadFromSource(node) == 0) {
        return false;
    }
    m_world->GetLevel()->NotifyAllPlanes();
    m_world->GetLevel()->AddFlags(4);
    return true;
}

RVA(0x0003c220, 0xa4)
b32 CDemo::Render() {
    CPlay::Render();
    CInputDeviceGroup* devices = g_joystickDevices;
    i32 n = devices->m_count;
    for (i32 i = 0; i < n; i++) {
        if (devices->m_items[i]->GetPressedButtons() & IDX(INPUT_BUTTON8)) {
            PostMessageA(m_mgr->GetGameWindow()->GetHwnd(), WM_COMMAND, IDX(CMD_MAIN_MENU), 0);
            break;
        }
    }
    CountDown(m_demoCountdownMs, g_frameDelta);
    if (m_demoCountdownMs == 0) {
        PostMessageA(m_mgr->GetGameWindow()->GetHwnd(), WM_COMMAND, IDX(CMD_ATTRACT), 0);
    }
    return true;
}

RVA(0x0003c300, 0x183)
i32 DispatchDemoMoverLogic(CGameObject* owner) {
    CLogicRecord* record = owner->GetLogicRecord();
    switch (static_cast<DemoMoverState>(record->EventCode())) {
        case DEMO_MOVER_SCROLL_TO_TARGET: {
            i32 cameraX = record->GetWorld()->GetLevel()->m_mainPlane->GetScrollPixelX();
            i32 cameraY = record->GetWorld()->GetLevel()->m_mainPlane->GetScrollPixelY();
            if (cameraX < record->m_scrollTargetX) {
                cameraX++;
            } else if (cameraX > record->m_scrollTargetX) {
                cameraX--;
            }
            if (cameraY < record->m_scrollTargetY) {
                cameraY++;
            } else if (cameraY > record->m_scrollTargetY) {
                cameraY--;
            }

            CGameLevel* level = record->GetWorld()->GetLevel();
            CLevelPlane* mainPlane = level->m_mainPlane;
            mainPlane->SetScrollPosition(cameraX, cameraY);

            i32 scrollX = level->m_mainPlane->GetScrollPixelX();
            i32 scrollY = level->m_mainPlane->GetScrollPixelY();
            for (i32 i = 0; i < level->m_planes.GetSize(); i++) {
                if (i != level->m_mainIndex) {
                    CLevelPlane* plane = static_cast<CLevelPlane*>(level->m_planes[i]);
                    plane->SetScrollPosition(scrollX, scrollY);
                }
            }

            if (record->m_scrollTargetX == cameraX && record->m_scrollTargetY == cameraY) {
                record->SetEventCode(IDX(DEMO_MOVER_CHOOSE_TARGET));
            }
            return 1;
        }
        case DEMO_MOVER_CHOOSE_TARGET: {
            record->m_scrollTargetX =
                GetRandom(record->GetWorld()->GetLevel()->m_mainPlane->GetPlanePixelWidth());
            record->m_scrollTargetY =
                GetRandom(record->GetWorld()->GetLevel()->m_mainPlane->GetPlanePixelHeight());
            record->SetEventCode(IDX(DEMO_MOVER_SCROLL_TO_TARGET));
            break;
        }
    }
    return 1;
}

RVA(0x0003c500, 0x6)
i32 DispatchDemoSignLogic(CGameObject* owner) {
    return 1;
}
