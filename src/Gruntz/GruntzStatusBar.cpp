#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/GruntzStatusBar.h>

#include <DDrawMgr/DDSurface.h>
#include <DDrawMgr/DynamicMgr.h>
#include <Dsndmgr/DirectSoundBuffer.h>
#include <Dsndmgr/StreamFeeder.h>
#include <Enums.h>
#include <Globals.h>
#include <Gruntz/ChatBox.h>
#include <Gruntz/ConveyorBeltState.h>
#include <Gruntz/CoordPool.h>
#include <Gruntz/FlyingWarpStone.h>
#include <Gruntz/GameModeId.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/Grunt.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntMachineState.h>
#include <Gruntz/GruntMgr.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/GruntzStatusBarBuilders.h>
#include <Gruntz/GruntzStatusBarInline.h>
#include <Gruntz/LevelTimer.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/NextItemState.h>
#include <Gruntz/PickupType.h>
#include <Gruntz/Play.h>
#include <Gruntz/PlayerSlot.h>
#include <Gruntz/PlayHudLayoutPx.h>
#include <Gruntz/SBI_ImageSet.h>
#include <Gruntz/SBI_ImageSetAni.h>
#include <Gruntz/SBI_MenuItem.h>
#include <Gruntz/SBI_SideTab.h>
#include <Gruntz/SbiCommandId.h>
#include <Gruntz/SbiMenuItemState.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/SerialCounter.h>
#include <Gruntz/SerialRecordMacros.h>
#include <Gruntz/SerialRecords.h>
#include <Gruntz/SerialRefLookup.h>
#include <Gruntz/SerialWorkerRefMacros.h>
#include <Gruntz/SortKeyLayer.h>
#include <Gruntz/Sound.h>
#include <Gruntz/SoundMgr.h>
#include <Gruntz/SoundState.h>
#include <Gruntz/Sprite.h>
#include <Gruntz/SpriteRefTable.h>
#include <Gruntz/SpriteStateFlags.h>
#include <Gruntz/StatusBarDock.h>
#include <Gruntz/StatusBarItem.h>
#include <Gruntz/StatusBarSerialMacros.h>
#include <Gruntz/StatusBarTab.h>
#include <Gruntz/StatusBarTabWidgets.h>
#include <Gruntz/TileTriggerSwitchLogic.h>
#include <Gruntz/TriggerMgr.h>
#include <Gruntz/UserLogic.h>
#include <Gruntz/WarlordHeadState.h>
#include <Gruntz/WorldMgr.h>
#include <Image/CImage.h>
#include <Ints.h>
#include <Io/FileMem.h>
#include <MakeRect.h>
#include <RectMacros.h>
#include <RegMgr/RegMgr.h>
#include <RezMgr/rezmgr.h>
#include <SafeDelete.h>
#include <Utils/MapTyped.h>
#include <Wap/ImageSet.h>
#include <Wap/ImageSetMgr.h>
#include <Wap/Wap.h>
#include <Wap/WapFindInline.h>
#include <Wap32/ScreenGeometry.h>
#include <Wap32/TileGeometry.h>
#include <Wwd/PageMgr.h>
#include <Wwd/VirtPage.h>

#include <limits.h>
#include <math.h>
#include <new>
#include <stddef.h>
#include <string.h>

RVA(0x000fdc00, 0x5c2)
b32 CGruntzStatusBar::Init(CWap* world) {
    m_world = world;
    m_restorePosition = STATUSBAR_DOCK_RIGHT;
    m_position = STATUSBAR_DOCK_RIGHT;
    tagSIZE screenSize = g_pGruntzMgr->m_modeSize;
    SetRect(&m_barRect, screenSize.cx - STATUSBAR_WIDTH_PX, 0, screenSize.cx, SCREEN_H_PX);
    m_redrawFrames = 0;
    m_collapsedSpriteX = screenSize.cx - 0x45;
    m_collapsedSpriteY = screenSize.cy - 0x30;
    m_gameTabContent = GAME_TAB_MENU;
    m_multiplayerPlayerIndex = g_curPlayer;
    Reset();
    if (AddAllItems() == false) {
        return false;
    }
    m_selectedGruntOvenSlot = GRUNT_OVEN_NONE;
    m_selectedResourceRow = RESOURCE_ROW_NONE;
    m_gruntMachineRunning = false;
    m_pendingItemCount = 0;
    m_dialogActive = false;
    m_quitDialogActive = false;
    i32 percent = g_ButeMgr.GetInt("Multiplayer", "ToolzPercent");
    m_categoryThresholds[0] = percent;
    percent = g_ButeMgr.GetInt("Multiplayer", "ToyzPercent");
    m_categoryThresholds[1] = m_categoryThresholds[0] + percent;
    percent = g_ButeMgr.GetInt("Multiplayer", "BrickzPercent");
    m_categoryThresholds[2] = m_categoryThresholds[1] + percent;
    percent = g_ButeMgr.GetInt("Multiplayer", "RedBrick");
    m_brickThresholds[0] = percent;
    percent = g_ButeMgr.GetInt("Multiplayer", "BlueBrick");
    m_brickThresholds[1] = m_brickThresholds[0] + percent;
    percent = g_ButeMgr.GetInt("Multiplayer", "GoldBrick");
    m_brickThresholds[2] = m_brickThresholds[1] + percent;
    percent = g_ButeMgr.GetInt("Multiplayer", "BlackBrick");
    m_brickThresholds[3] = m_brickThresholds[2] + percent;
    percent = g_ButeMgr.GetInt("Multiplayer", "BabyWalkerz");
    m_toyThresholds[0] = percent;
    percent = g_ButeMgr.GetInt("Multiplayer", "BeachBallz");
    m_toyThresholds[1] = m_toyThresholds[0] + percent;
    percent = g_ButeMgr.GetInt("Multiplayer", "BigWheelz");
    m_toyThresholds[2] = m_toyThresholds[1] + percent;
    percent = g_ButeMgr.GetInt("Multiplayer", "GoKartz");
    m_toyThresholds[3] = m_toyThresholds[2] + percent;
    percent = g_ButeMgr.GetInt("Multiplayer", "JackInTheBoxz");
    m_toyThresholds[4] = m_toyThresholds[3] + percent;
    percent = g_ButeMgr.GetInt("Multiplayer", "JumpRopez");
    m_toyThresholds[5] = m_toyThresholds[4] + percent;
    percent = g_ButeMgr.GetInt("Multiplayer", "PogoStickz");
    m_toyThresholds[6] = m_toyThresholds[5] + percent;
    percent = g_ButeMgr.GetInt("Multiplayer", "Scrollz");
    m_toyThresholds[7] = m_toyThresholds[6] + percent;
    percent = g_ButeMgr.GetInt("Multiplayer", "SqueakToyz");
    m_toyThresholds[8] = m_toyThresholds[7] + percent;
    percent = g_ButeMgr.GetInt("Multiplayer", "Yoyoz");
    m_toyThresholds[9] = m_toyThresholds[8] + percent;
    percent = g_ButeMgr.GetInt("Multiplayer", "Bombz");
    m_toolThresholds[0] = percent;
    percent = g_ButeMgr.GetInt("Multiplayer", "Boomerangz");
    m_toolThresholds[1] = m_toolThresholds[0] + percent;
    percent = g_ButeMgr.GetInt("Multiplayer", "Brickz");
    m_toolThresholds[2] = m_toolThresholds[1] + percent;
    percent = g_ButeMgr.GetInt("Multiplayer", "Clubz");
    m_toolThresholds[3] = m_toolThresholds[2] + percent;
    percent = g_ButeMgr.GetInt("Multiplayer", "Gauntletz");
    m_toolThresholds[4] = m_toolThresholds[3] + percent;
    percent = g_ButeMgr.GetInt("Multiplayer", "Glovez");
    m_toolThresholds[5] = m_toolThresholds[4] + percent;
    percent = g_ButeMgr.GetInt("Multiplayer", "Gooberz");
    m_toolThresholds[6] = m_toolThresholds[5] + percent;
    percent = g_ButeMgr.GetInt("Multiplayer", "GravityBootz");
    m_toolThresholds[7] = m_toolThresholds[6] + percent;
    percent = g_ButeMgr.GetInt("Multiplayer", "GunHatz");
    m_toolThresholds[8] = m_toolThresholds[7] + percent;
    percent = g_ButeMgr.GetInt("Multiplayer", "NerfGunz");
    m_toolThresholds[9] = m_toolThresholds[8] + percent;
    percent = g_ButeMgr.GetInt("Multiplayer", "Rockz");
    m_toolThresholds[10] = m_toolThresholds[9] + percent;
    percent = g_ButeMgr.GetInt("Multiplayer", "Shieldz");
    m_toolThresholds[11] = m_toolThresholds[10] + percent;
    percent = g_ButeMgr.GetInt("Multiplayer", "Shovelz");
    m_toolThresholds[12] = m_toolThresholds[11] + percent;
    percent = g_ButeMgr.GetInt("Multiplayer", "Springz");
    m_toolThresholds[13] = m_toolThresholds[12] + percent;
    percent = g_ButeMgr.GetInt("Multiplayer", "Spyz");
    m_toolThresholds[14] = m_toolThresholds[13] + percent;
    percent = g_ButeMgr.GetInt("Multiplayer", "Swordz");
    m_toolThresholds[15] = m_toolThresholds[14] + percent;
    percent = g_ButeMgr.GetInt("Multiplayer", "TimeBombz");
    m_toolThresholds[16] = m_toolThresholds[15] + percent;
    percent = g_ButeMgr.GetInt("Multiplayer", "Toobz");
    m_toolThresholds[17] = m_toolThresholds[16] + percent;
    percent = g_ButeMgr.GetInt("Multiplayer", "Wandz");
    m_toolThresholds[18] = m_toolThresholds[17] + percent;
    percent = g_ButeMgr.GetInt("Multiplayer", "Welderz");
    m_toolThresholds[19] = m_toolThresholds[18] + percent;
    percent = g_ButeMgr.GetInt("Multiplayer", "Wingz");
    m_toolThresholds[20] = m_toolThresholds[19] + percent;
    SetMenuItemState(SBICMD_TAB_GAME, MENUITEM_SELECTED);
    if ((static_cast<CRegMgr*>(g_pGruntzMgr->m_settings))
            ->Get("StatusBar Position", IDX(STATUSBAR_DOCK_RIGHT))
        == IDX(STATUSBAR_DOCK_LEFT)) {
        GoLeft();
    }
    return true;
}

RVA(0x000fe350, 0x6d)
void CGruntzStatusBar::Term() {
    (static_cast<CRegMgr*>(g_pGruntzMgr->m_settings))->Set("StatusBar Position", IDX(m_position));
    RemoveAllItems(false);
    ClearRewardQueue();
}

RVA(0x000fe3e0, 0x55)
b32 CGruntzStatusBar::SetPos(i32 state) {
    if (m_layoutLocked != false) {
        return true;
    }
    if (m_position == state) {
        return true;
    }
    if (state == STATUSBAR_HIDDEN) {
        if (AddStatusBarSprite() == false) {
            return false;
        }
        m_restorePosition = m_position;
    } else {
        Redraw();
    }
    StatusBarDock oldPosition = m_position;
    m_position = static_cast<StatusBarDock>(state);
    (static_cast<CPlay*>(g_pGruntzMgr->GetCurrentState()))->OnStatusBarMove(state, oldPosition);
    return true;
}

RVA(0x000fe460, 0x83)
b32 CGruntzStatusBar::GoLeft() {
    if (m_layoutLocked == false && m_position != STATUSBAR_DOCK_LEFT) {
        RemoveAllItems(true);
        SetRect(&m_barRect, 0, 0, STATUSBAR_WIDTH_PX, SCREEN_H_PX);
        SetPos(STATUSBAR_DOCK_LEFT);
        (static_cast<CPlay*>(g_pGruntzMgr->GetCurrentState()))->RestoreViewport();
        if (AddAllItems() == false) {
            g_pGruntzMgr->ReportError(IDS_ADD_STATUS_BAR_ITEMS, 0x448);
            return false;
        }
        SetMenuItemState(IDX(m_activeTab), MENUITEM_SELECTED);
    }
    return true;
}

RVA(0x000fe520, 0xa9)
b32 CGruntzStatusBar::GoRight() {
    if (m_layoutLocked != false) {
        return true;
    }
    if (m_position == STATUSBAR_DOCK_RIGHT) {
        return true;
    }
    RemoveAllItems(true);

    tagSIZE screenSize = g_pGruntzMgr->m_modeSize;
    SetRect(&m_barRect, screenSize.cx - STATUSBAR_WIDTH_PX, 0, screenSize.cx, SCREEN_H_PX);
    SetPos(STATUSBAR_DOCK_RIGHT);
    (static_cast<CPlay*>(g_pGruntzMgr->GetCurrentState()))->RestoreViewport();
    if (AddAllItems() == false) {
        g_pGruntzMgr->ReportError(IDS_ADD_STATUS_BAR_ITEMS, 0x449);
        return false;
    }
    SetMenuItemState(IDX(m_activeTab), MENUITEM_SELECTED);
    return true;
}

RVA(0x000fe600, 0x49)
b32 CGruntzStatusBar::Minimize() {
    if (m_layoutLocked == false && m_position != STATUSBAR_HIDDEN) {
        RemoveAllItems(true);
        SetRect(&m_barRect, -1, -1, -1, -1);
        SetPos(STATUSBAR_HIDDEN);
        (static_cast<CPlay*>(g_pGruntzMgr->GetCurrentState()))->RestoreViewport();
    }
    return true;
}

RVA(0x000fe670, 0x2b)
b32 CGruntzStatusBar::Restore() {
    if (m_layoutLocked != false) {
        return true;
    }
    if (m_position != STATUSBAR_HIDDEN) {
        return true;
    }
    if (m_restorePosition == STATUSBAR_DOCK_LEFT) {
        return GoLeft();
    }
    return GoRight();
}

// @early-stop
RVA(0x000fe6b0, 0x145)
b32 CGruntzStatusBar::Draw() {
    if (m_position != STATUSBAR_HIDDEN) {
        if (m_redrawFrames > 0) {
            m_redrawFrames--;
            if (m_displayHeight > SCREEN_H_PX) {
                CDirectDrawSurface* backSurface =
                    g_pGruntzMgr->World()->GetPageMgr()->GetBackPage()->GetSurface();
                RECT below;
                below.left = m_barRect.left;
                below.top = m_barRect.bottom;
                below.right = m_barRect.right;
                below.bottom = m_displayHeight;
                backSurface->FillRect(&below, 0);
            }
            CImageSet* mainBar = m_world->FindImageSet("GAME_STATUSBAR_MAINBAR");
            if (mainBar) {
                CImage* mainBarImage =
                    IMAGE_SET_FRAME_AT_UNCHECKED(mainBar, mainBar->GetMinIndex());
                if (mainBarImage) {
                    CPageMgr* displayBuffers = g_pGruntzMgr->World()->GetPageMgr();
                    mainBarImage->RenderFrame(
                        displayBuffers->GetBackPage(),
                        mainBarImage->GetAnchorX() + m_barRect.left,
                        mainBarImage->GetAnchorY() + m_barRect.top,
                        0
                    );
                }
            }
        }

        POSITION pos = m_tabLists[IDX(TAB_CONTROLS)].GetHeadPosition();
        while (pos) {
            CStatusBarItem* item =
                static_cast<CStatusBarItem*>(m_tabLists[IDX(TAB_CONTROLS)].GetNext(pos));
            if (item) {
                item->Draw();
            }
        }
        CPtrList& tab = m_tabLists[IDX(m_activeTab)];
        pos = tab.GetHeadPosition();
        while (pos) {
            CStatusBarItem* item = static_cast<CStatusBarItem*>(tab.GetNext(pos));
            if (item) {
                item->Draw();
            }
        }
        if (m_warpStoneFly) {
            m_warpStoneFly->Draw();
        }
    }

    POSITION pos = m_tabLists[IDX(TAB_DIALOG)].GetHeadPosition();
    while (pos) {
        CStatusBarItem* item =
            static_cast<CStatusBarItem*>(m_tabLists[IDX(TAB_DIALOG)].GetNext(pos));
        if (item) {
            item->RedrawItem();
            item->Draw();
        }
    }
    return true;
}

RVA(0x000fe860, 0x2d)
b32 CGruntzStatusBar::SetSpritePos(i32 x, i32 y) {
    if (m_collapsedSprite == NULL) {
        return false;
    }
    m_collapsedSprite->SetScreenX(x);
    m_collapsedSprite->SetScreenY(y);
    m_collapsedSpriteX = x;
    m_collapsedSpriteY = y;
    return true;
}

RVA(0x000fe8a0, 0x4e)
b32 CGruntzStatusBar::HitTestCollapsedSprite(i32 screenX, i32 screenY) {
    CSprite* collapsedSprite = m_collapsedSprite;
    CImage* frame = collapsedSprite->GetFrameImage();
    i32 imageLeft = collapsedSprite->m_screenX - frame->GetAnchorX();
    i32 imageTop = collapsedSprite->m_screenY - frame->GetAnchorY();
    i32 imageRight = frame->GetWidth() + imageLeft;
    i32 imageBottom = frame->GetHeight() + imageTop;
    if (screenX >= imageRight || screenX < imageLeft || screenY >= imageBottom
        || screenY < imageTop) {
        return false;
    }
    return true;
}

// @early-stop
RVA(0x000fe910, 0xc30)
b32 CGruntzStatusBar::OnLButtonDown(u16 keyFlags, i32 screenX, i32 screenY) {
    CStatusBarItem* item = GetItemByPoint(screenX, screenY);
    if (item == NULL) {
        return true;
    }
    item->OnLButtonDown(keyFlags, screenX, screenY);
    SbiCommandId command = item->GetCommandId();
    switch (item->GetTab()) {
        case TAB_CONTROLS:
            if (m_gameplayControlsDisabled != false) {
                break;
            }
            if (g_pGruntzMgr->GetGruntMgr()->IsPlayerControlEnabled() == false) {
                break;
            }
            switch (command) {
                case SBICMD_TAB_STATZ:
                case SBICMD_TAB_GRUNTZ:
                case SBICMD_TAB_RESOURCE:
                case SBICMD_TAB_MULTIPLAYER:
                case SBICMD_TAB_GAME:
                    g_pGruntzMgr->World()->GetSoundMgr()->PlaySound("GAME_TABHIGHLIGHT1");
                    SetMenuItemState(command, MENUITEM_SELECTED);
                    return true;
                case SBICMD_DOCK_LEFT:
                    g_pGruntzMgr->World()->GetSoundMgr()->PlaySound("GAME_TABHIGHLIGHT1");
                    GoLeft();
                    return true;
                case SBICMD_DOCK_RIGHT:
                    g_pGruntzMgr->World()->GetSoundMgr()->PlaySound("GAME_TABHIGHLIGHT1");
                    GoRight();
                    return true;
                case SBICMD_HIDE:
                    g_pGruntzMgr->World()->GetSoundMgr()->PlaySound("GAME_TABHIGHLIGHT1");
                    Minimize();
                    return true;
                default:
                    return false;
            }

        case TAB_GAME:
            if (m_dialogActive != false) {
                break;
            }
            switch (command) {
                case SBICMD_PAUSE:
                    g_pGruntzMgr->World()->GetSoundMgr()->PlaySound("GAME_TABHIGHLIGHT1");
                    PostMessageA(
                        g_pGruntzMgr->GetGameWindow()->GetHwnd(),
                        WM_COMMAND,
                        IDX(CMD_PAUSE),
                        0
                    );
                    return true;
                case SBICMD_LOAD_GAME:
                    g_pGruntzMgr->World()->GetSoundMgr()->PlaySound("GAME_TABHIGHLIGHT1");
                    PostMessageA(
                        g_pGruntzMgr->GetGameWindow()->GetHwnd(),
                        WM_COMMAND,
                        IDX(CMD_LOAD_GAME),
                        0
                    );
                    return true;
                case SBICMD_SAVE_GAME:
                    g_pGruntzMgr->World()->GetSoundMgr()->PlaySound("GAME_TABHIGHLIGHT1");
                    PostMessageA(
                        g_pGruntzMgr->GetGameWindow()->GetHwnd(),
                        WM_COMMAND,
                        IDX(CMD_SAVE_GAME),
                        0
                    );
                    return true;
                case SBICMD_BOOTY_STATE:
                    g_pGruntzMgr->World()->GetSoundMgr()->PlaySound("GAME_TABHIGHLIGHT1");
                    PostMessageA(
                        g_pGruntzMgr->GetGameWindow()->GetHwnd(),
                        WM_COMMAND,
                        IDX(CMD_HELP),
                        0
                    );
                    return true;
                case SBICMD_SETTINGS:
                    g_pGruntzMgr->World()->GetSoundMgr()->PlaySound("GAME_TABHIGHLIGHT1");
                    PostMessageA(
                        g_pGruntzMgr->GetGameWindow()->GetHwnd(),
                        WM_COMMAND,
                        IDX(CMD_OPTIONS),
                        0
                    );
                    return true;
                case SBICMD_QUIT:
                    g_pGruntzMgr->World()->GetSoundMgr()->PlaySound("GAME_TABHIGHLIGHT1");
                    if (g_pGruntzMgr->IsPaused() != false) {
                        g_pGruntzMgr->Pause(g_pGruntzMgr->TogglePause(), true);
                    }
                    (static_cast<CPlay*>(g_pGruntzMgr->m_curState))->OpenLevelOverlay(true);
                    return true;
                case SBICMD_GAME_TAB:
                    g_pGruntzMgr->World()->GetSoundMgr()->PlaySound("GAME_TABHIGHLIGHT1");
                    SetGameTabContent(GAME_TAB_MENU, false);
                    return true;
                case SBICMD_DESTRUCT:
                    if (g_pGruntzMgr->GetGameMode() != GAMEMODE_QUESTZ) {
                        break;
                    }
                    if (m_destructButtonLocked != false) {
                        break;
                    }
                    if (m_gameplayControlsDisabled != false) {
                        break;
                    }
                    g_pGruntzMgr->World()->GetSoundMgr()->PlaySound("GAME_TABHIGHLIGHT1");
                    {
                        CPlay* playState = static_cast<CPlay*>(g_pGruntzMgr->m_curState);
                        if (m_destructWarningState == DESTRUCT_WARNING_INACTIVE) {
                            m_destructWarningState = DESTRUCT_WARNING_FORWARD;
                            m_destructButtonFrame = DESTRUCT_FRAME_WARNING_FIRST;
                            m_destructWarningClock.Start(
                                g_ButeMgr.GetDword("StatusBar", "DestructButtonWarningDelay", 50)
                            );
                            playState->SetDefeatCountdown(true, 2999);
                        } else {
                            m_destructWarningState = DESTRUCT_WARNING_INACTIVE;
                            m_destructButtonFrame = DESTRUCT_FRAME_IDLE;
                            if (m_destructButtonImage) {
                                m_destructButtonImage->SetFrameIndex(IDX(DESTRUCT_FRAME_IDLE));
                            }
                            playState->SetDefeatCountdown(false, 2999);
                        }
                    }
                    return true;
                default:
                    return false;
            }
            break;

        case TAB_STATZ:
            if (m_gameplayControlsDisabled != false) {
                break;
            }
            if (g_pGruntzMgr->GetGruntMgr()->IsPlayerControlEnabled() == false) {
                break;
            }
            switch (command) {
                case SBICMD_CURSOR_TARGET_FIRST + 0x0:
                case SBICMD_CURSOR_TARGET_FIRST + 0x1:
                case SBICMD_CURSOR_TARGET_FIRST + 0x2:
                case SBICMD_CURSOR_TARGET_FIRST + 0x3:
                case SBICMD_CURSOR_TARGET_FIRST + 0x4:
                case SBICMD_CURSOR_TARGET_FIRST + 0x5:
                case SBICMD_CURSOR_TARGET_FIRST + 0x6:
                case SBICMD_CURSOR_TARGET_FIRST + 0x7:
                case SBICMD_CURSOR_TARGET_FIRST + 0x8:
                case SBICMD_CURSOR_TARGET_FIRST + 0x9:
                case SBICMD_CURSOR_TARGET_FIRST + 0xa:
                case SBICMD_CURSOR_TARGET_FIRST + 0xb:
                case SBICMD_CURSOR_TARGET_FIRST + 0xc:
                case SBICMD_CURSOR_TARGET_FIRST + 0xd:
                case SBICMD_CURSOR_TARGET_FIRST + 0xe:
                    g_pGruntzMgr->World()->GetSoundMgr()->PlaySound("GAME_TABHIGHLIGHT1");
                    SelectUnitAndCenterCamera(
                        IDX(command) - IDX(SBICMD_CURSOR_TARGET_FIRST),
                        false
                    );
                    return true;
                case SBICMD_STAT_TOGGLE_FIRST + 0x0:
                case SBICMD_STAT_TOGGLE_FIRST + 0x1:
                case SBICMD_STAT_TOGGLE_FIRST + 0x2:
                case SBICMD_STAT_TOGGLE_FIRST + 0x3:
                case SBICMD_STAT_TOGGLE_FIRST + 0x4:
                case SBICMD_STAT_TOGGLE_FIRST + 0x5:
                case SBICMD_STAT_TOGGLE_FIRST + 0x6:
                case SBICMD_STAT_TOGGLE_FIRST + 0x7:
                case SBICMD_STAT_TOGGLE_FIRST + 0x8:
                case SBICMD_STAT_TOGGLE_FIRST + 0x9:
                case SBICMD_STAT_TOGGLE_FIRST + 0xa:
                case SBICMD_STAT_TOGGLE_FIRST + 0xb:
                case SBICMD_STAT_TOGGLE_FIRST + 0xc:
                case SBICMD_STAT_TOGGLE_FIRST + 0xd:
                case SBICMD_STAT_TOGGLE_FIRST + 0xe:
                    g_pGruntzMgr->World()->GetSoundMgr()->PlaySound("GAME_TABHIGHLIGHT1");
                    ToggleSideTab(IDX(command) - IDX(SBICMD_STAT_TOGGLE_FIRST));
                    return true;
                default:
                    return false;
            }

        case TAB_MULTIPLAYER:
            if (m_gameplayControlsDisabled != false) {
                break;
            }
            if (g_pGruntzMgr->GetGruntMgr()->IsPlayerControlEnabled() == false) {
                break;
            }
            if (command < SBICMD_MULTIPLAYER_HEAD_FIRST || command > SBICMD_MULTIPLAYER_HEAD_LAST) {
                return false;
            }
            g_pGruntzMgr->World()->GetSoundMgr()->PlaySound("GAME_TABHIGHLIGHT1");
            m_multiplayerPlayerIndex = IDX(command) - IDX(SBICMD_MULTIPLAYER_HEAD_FIRST);
            RemoveAllItems(false);
            RestoreAllItems();
            Redraw();
            return true;

        case TAB_GRUNTZ:
            if (m_gameplayControlsDisabled != false) {
                break;
            }
            if (g_pGruntzMgr->GetGruntMgr()->IsPlayerControlEnabled() == false) {
                break;
            }
            if (command < SBICMD_GRUNT_SLOT_FIRST || command > SBICMD_GRUNT_SLOT_LAST) {
                return false;
            }
            GrabGrunt(IDX(command) - IDX(SBICMD_GRUNT_SLOT_FIRST));
            return true;

        case TAB_RESOURCE:
            if (m_gameplayControlsDisabled != false) {
                break;
            }
            if (g_pGruntzMgr->GetGruntMgr()->IsPlayerControlEnabled() == false) {
                break;
            }
            switch (command) {
                case SBICMD_TOOL_RESOURCE_TOP:
                case SBICMD_TOOL_RESOURCE_UPPER_MIDDLE:
                case SBICMD_TOOL_RESOURCE_LOWER_MIDDLE:
                case SBICMD_TOOL_RESOURCE_BOTTOM:
                    GrabToolChip(IDX(command) - IDX(SBICMD_TOOL_RESOURCE_FIRST));
                    return true;
                case SBICMD_TOY_RESOURCE_TOP:
                case SBICMD_TOY_RESOURCE_UPPER_MIDDLE:
                case SBICMD_TOY_RESOURCE_LOWER_MIDDLE:
                case SBICMD_TOY_RESOURCE_BOTTOM:
                    GrabToyChip(IDX(command) - IDX(SBICMD_TOY_RESOURCE_FIRST));
                    return true;
                case SBICMD_BRICK_RESOURCE_TOP:
                case SBICMD_BRICK_RESOURCE_UPPER_MIDDLE:
                case SBICMD_BRICK_RESOURCE_LOWER_MIDDLE:
                case SBICMD_BRICK_RESOURCE_BOTTOM:
                    GrabBrickChip(IDX(command) - IDX(SBICMD_BRICK_RESOURCE_FIRST));
                    return true;
            }
            break;

        case TAB_DIALOG:
            switch (command) {
                case SBICMD_DIALOG_PRIMARY:
                    if (g_pGruntzMgr->GetGruntMgr()->GetFinishState() == FINISH_STATE_VICTORY) {
                        g_pGruntzMgr->World()->GetSoundMgr()->PlaySound("GAME_TABHIGHLIGHT1");
                        g_pGruntzMgr->FinalizeLevelAndShowResults();
                    } else if (g_pGruntzMgr->GetGameMode() == GAMEMODE_QUESTZ) {
                        g_pGruntzMgr->World()->GetSoundMgr()->PlaySound("GAME_TABHIGHLIGHT1");
                        PostMessageA(
                            g_pGruntzMgr->GetGameWindow()->GetHwnd(),
                            WM_COMMAND,
                            IDX(CMD_RELOAD_LEVEL),
                            0
                        );
                    } else {
                        g_pGruntzMgr->World()->GetSoundMgr()->PlaySound("GAME_TABHIGHLIGHT1");
                        (static_cast<CPlay*>(g_pGruntzMgr->m_curState))->CloseLevelOverlay(0);
                    }
                    break;
                case SBICMD_DIALOG_SECONDARY:
                    if (g_pGruntzMgr->GetGameMode() == GAMEMODE_QUESTZ) {
                        if (g_pGruntzMgr->GetGruntMgr()->GetFinishState() == FINISH_STATE_VICTORY) {
                            g_pGruntzMgr->UpdateStats();
                        }
                        g_pGruntzMgr->World()->GetSoundMgr()->PlaySound("GAME_TABHIGHLIGHT1");
                        PostMessageA(
                            g_pGruntzMgr->GetGameWindow()->GetHwnd(),
                            WM_COMMAND,
                            IDX(CMD_MAIN_MENU),
                            0
                        );
                    } else {
                        g_pGruntzMgr->World()->GetSoundMgr()->PlaySound("GAME_TABHIGHLIGHT1");
                        g_pGruntzMgr->FinalizeLevelAndShowResults();
                    }
                    break;
                case SBICMD_DIALOG_YES:
                    if (g_pGruntzMgr->GetGameMode() == GAMEMODE_QUESTZ) {
                        if (g_pGruntzMgr->GetGruntMgr()->GetFinishState() == FINISH_STATE_VICTORY) {
                            g_pGruntzMgr->UpdateStats();
                        }
                        g_pGruntzMgr->World()->GetSoundMgr()->PlaySound("GAME_TABHIGHLIGHT1");
                        PostMessageA(
                            g_pGruntzMgr->GetGameWindow()->GetHwnd(),
                            WM_COMMAND,
                            IDX(CMD_MAIN_MENU),
                            0
                        );
                    } else {
                        g_pGruntzMgr->World()->GetSoundMgr()->PlaySound("GAME_TABHIGHLIGHT1");
                        g_pGruntzMgr->FinalizeLevelAndShowResults();
                    }
                    break;
                case SBICMD_DIALOG_NO:
                    g_pGruntzMgr->World()->GetSoundMgr()->PlaySound("GAME_TABHIGHLIGHT1");
                    (static_cast<CPlay*>(g_pGruntzMgr->m_curState))->CloseLevelOverlay(0);
                    break;
                default:
                    return false;
            }
            break;

        default:
            return false;
    }
    return true;
}

RVA(0x000ff850, 0x121)
b32 CGruntzStatusBar::OnLButtonDblClick(u16 keyFlags, i32 screenX, i32 screenY) {
    CStatusBarItem* item = GetItemByPoint(screenX, screenY);
    if (item == NULL) {
        return true;
    }
    item->OnLButtonDblClick(keyFlags, screenX, screenY);
    SbiCommandId command = item->GetCommandId();
    switch (item->GetTab()) {
        case TAB_STATZ:
            if (m_gameplayControlsDisabled == false
                && g_pGruntzMgr->GetGruntMgr()->IsPlayerControlEnabled() != false
                && command >= SBICMD_CURSOR_TARGET_FIRST && command <= SBICMD_CURSOR_TARGET_LAST) {
                g_pGruntzMgr->World()->GetSoundMgr()->PlaySound("GAME_TABHIGHLIGHT1");
                SelectUnitAndCenterCamera(IDX(command) - IDX(SBICMD_CURSOR_TARGET_FIRST), true);
                return true;
            }
            break;
    }

    return OnLButtonDown(keyFlags, screenX, screenY);
}

RVA(0x000ff9d0, 0x8)
b32 CGruntzStatusBar::OnLButtonUp(u16, i32, i32) {
    return true;
}

RVA(0x000ff9f0, 0xe4)
b32 CGruntzStatusBar::OnMouseMove(u16 keyFlags, i32 screenX, i32 screenY) {
    CStatusBarItem* item = GetItemByPoint(screenX, screenY);
    if (item == NULL) {
        UnhighlightAllMenuItems(TAB_ALL);
        return true;
    }
    item->OnMouseMove(keyFlags, screenX, screenY);
    if (item->GetKind() != SBI_KIND_MENU_ITEM) {
        UnhighlightAllMenuItems(TAB_ALL);
        return true;
    }
    SbiCommandId command = item->GetCommandId();
    if (m_gameplayControlsDisabled == false) {
        if (command >= SBICMD_TAB_FIRST && command <= SBICMD_TAB_LAST) {
            SetMenuItemState(command, MENUITEM_HIGHLIGHT);
        } else {
            UnhighlightAllMenuItems(TAB_CONTROLS);
        }
    }
    if (m_activeTab == TAB_GAME) {
        if (item->GetTab() == TAB_GAME) {
            SetMenuItemState(command, MENUITEM_HIGHLIGHT);
        } else {
            UnhighlightAllMenuItems(TAB_GAME);
        }
    }
    if (m_dialogActive) {
        if (item->GetTab() == TAB_DIALOG) {
            SetMenuItemState(command, MENUITEM_HIGHLIGHT);
            return true;
        }
        // Retail bug: this names the game tab a second time, so a dialog button stays lit when the
        // pointer goes straight to a button outside the dialog. It should be TAB_DIALOG.
        UnhighlightAllMenuItems(TAB_GAME);
    }
    return true;
}

RVA(0x000ffb20, 0x13a)
b32 CGruntzStatusBar::Update(unsigned long deltaMs) {
    if (g_pGruntzMgr->IsSoundEnabled() != false) {
        if (m_destructWarningState != DESTRUCT_WARNING_INACTIVE
            && m_destructButtonLocked == false) {
            if (m_destructWarningSound == NULL) {
                CSoundMgr* soundMgr = g_pGruntzMgr->World()->GetSoundMgr();
                CSound* cue = soundMgr->GetSound("GAME_DESTRUCT");
                if (cue) {
                    SoundSample* sample = cue->GetSound();
                    if (sample) {
                        m_destructWarningSound = sample->AcquireInstance();
                        if (m_destructWarningSound) {
                            m_destructWarningSound
                                ->ApplyAndPlay(g_pGruntzMgr->GetSoundVolume(), 0, 0, true);
                        }
                    }
                }
            }
        } else {
            if (m_destructWarningSound) {
                m_destructWarningSound->Stop();
                m_destructWarningSound = NULL;
            }
        }
    }
    UpdateStatusSystems();

    POSITION pos = m_tabLists[IDX(TAB_CONTROLS)].GetHeadPosition();
    while (pos) {
        CStatusBarItem* item =
            static_cast<CStatusBarItem*>(m_tabLists[IDX(TAB_CONTROLS)].GetNext(pos));
        if (item) {
            item->Update(deltaMs);
        }
    }
    CPtrList& tab = m_tabLists[IDX(m_activeTab)];
    pos = tab.GetHeadPosition();
    while (pos) {
        CStatusBarItem* item = static_cast<CStatusBarItem*>(tab.GetNext(pos));
        if (item) {
            item->Update(deltaMs);
        }
    }
    pos = m_tabLists[IDX(TAB_DIALOG)].GetHeadPosition();
    while (pos) {
        CStatusBarItem* item =
            static_cast<CStatusBarItem*>(m_tabLists[IDX(TAB_DIALOG)].GetNext(pos));
        if (item) {
            item->Update(deltaMs);
        }
    }
    if (m_warpStoneFly) {
        m_warpStoneFly->Update(deltaMs);
        Redraw();
    }
    return true;
}

RVA(0x000ffcb0, 0xe2)
CStatusBarItem* CGruntzStatusBar::GetItemByPoint(i32 screenX, i32 screenY) {
    POSITION itemPosition = m_tabLists[IDX(TAB_CONTROLS)].GetHeadPosition();
    while (itemPosition) {
        CStatusBarItem* item =
            static_cast<CStatusBarItem*>(m_tabLists[IDX(TAB_CONTROLS)].GetNext(itemPosition));
        if (item) {
            b32 hit = item->IsEnabled();
            if (hit) {
                hit = item->ContainsPoint(screenX, screenY);
            }
            if (hit) {
                return item;
            }
        }
    }
    CPtrList& activeTabItems = m_tabLists[IDX(m_activeTab)];
    itemPosition = activeTabItems.GetHeadPosition();
    while (itemPosition) {
        CStatusBarItem* item = static_cast<CStatusBarItem*>(activeTabItems.GetNext(itemPosition));
        if (item) {
            b32 hit = item->IsEnabled();
            if (hit) {
                hit = item->ContainsPoint(screenX, screenY);
            }
            if (hit) {
                return item;
            }
        }
    }
    itemPosition = m_tabLists[IDX(TAB_DIALOG)].GetHeadPosition();
    while (itemPosition) {
        CStatusBarItem* item =
            static_cast<CStatusBarItem*>(m_tabLists[IDX(TAB_DIALOG)].GetNext(itemPosition));
        if (item) {
            b32 hit = item->IsEnabled();
            if (hit) {
                hit = item->ContainsPoint(screenX, screenY);
            }
            if (hit) {
                return item;
            }
        }
    }
    return NULL;
}

RVA(0x000ffde0, 0x5b1)
b32 CGruntzStatusBar::AddAllItems() {
    if (m_tabsBuilt != false) {
        return true;
    }
    if (m_world == NULL) {
        return false;
    }
    i32 barLeft = m_barRect.left;
    i32 barTop = m_barRect.top;
    CWap* world = m_world;

    CSBI_RectOnly* dockLeftButton = new CSBI_RectOnly;
    if (!dockLeftButton->Init(
            this,
            world,
            SBICMD_DOCK_LEFT,
            TAB_CONTROLS,
            CRect(barLeft + 0x7c, barTop + 0xad, barLeft + 0x88, barTop + 0xb9),
            NULL,
            SBI_DEFAULT
        )) {
        delete dockLeftButton;
        return false;
    }
    AddTabItem(TAB_CONTROLS, dockLeftButton);

    CSBI_RectOnly* dockRightButton = new CSBI_RectOnly;
    if (!dockRightButton->Init(
            this,
            world,
            SBICMD_DOCK_RIGHT,
            TAB_CONTROLS,
            CRect(barLeft + 0x8a, barTop + 0xad, barLeft + 0x96, barTop + 0xb9),
            NULL,
            SBI_DEFAULT
        )) {
        delete dockRightButton;
        return false;
    }
    AddTabItem(TAB_CONTROLS, dockRightButton);

    CSBI_RectOnly* hideButton = new CSBI_RectOnly;
    if (!hideButton->Init(
            this,
            world,
            SBICMD_HIDE,
            TAB_CONTROLS,
            CRect(barLeft + 0x83, barTop + 0xbb, barLeft + 0x8f, barTop + 0xc7),
            NULL,
            SBI_DEFAULT
        )) {
        delete hideButton;
        return false;
    }
    AddTabItem(TAB_CONTROLS, hideButton);

    CSBI_MenuItem* statzTabButton;
    NEW_STATUS_BAR_ITEM(
        statzTabButton,
        CSBI_MenuItem,
        world,
        SBICMD_TAB_STATZ,
        TAB_CONTROLS,
        CRect(barLeft + 0x42, barTop + 0x82, barLeft + 0x62, barTop + 0xad),
        "GAME_STATUSBAR_TABZ_STATZTAB",
        SBI_DEFAULT,
        0
    );
    AddTabItem(TAB_CONTROLS, statzTabButton);
    m_statzTabButton = statzTabButton;

    CSBI_MenuItem* gruntzTabButton;
    NEW_STATUS_BAR_ITEM(
        gruntzTabButton,
        CSBI_MenuItem,
        world,
        SBICMD_TAB_GRUNTZ,
        TAB_CONTROLS,
        CRect(barLeft + 0x04, barTop + 0x82, barLeft + 0x24, barTop + 0xad),
        "GAME_STATUSBAR_TABZ_GRUNTZTAB",
        SBI_DEFAULT,
        0
    );
    AddTabItem(TAB_CONTROLS, gruntzTabButton);
    m_gruntzTabButton = gruntzTabButton;

    CSBI_MenuItem* resourceTabButton;
    NEW_STATUS_BAR_ITEM(
        resourceTabButton,
        CSBI_MenuItem,
        world,
        SBICMD_TAB_RESOURCE,
        TAB_CONTROLS,
        CRect(barLeft + 0x24, barTop + 0x82, barLeft + 0x44, barTop + 0xad),
        "GAME_STATUSBAR_TABZ_RESOURCETAB",
        SBI_DEFAULT,
        0
    );
    AddTabItem(TAB_CONTROLS, resourceTabButton);
    m_resourceTabButton = resourceTabButton;

    CSBI_MenuItem* multiplayerTabButton;
    NEW_STATUS_BAR_ITEM(
        multiplayerTabButton,
        CSBI_MenuItem,
        world,
        SBICMD_TAB_MULTIPLAYER,
        TAB_CONTROLS,
        CRect(barLeft + 0x60, barTop + 0x82, barLeft + 0x80, barTop + 0xad),
        "GAME_STATUSBAR_TABZ_MULTIPLAYERTAB",
        SBI_DEFAULT,
        0
    );
    AddTabItem(TAB_CONTROLS, multiplayerTabButton);
    m_multiTabButton = multiplayerTabButton;
    if (g_pGruntzMgr->m_gameMode == GAMEMODE_QUESTZ) {
        multiplayerTabButton->m_state = MENUITEM_DISABLED;
        CImageSet* stateFrames = multiplayerTabButton->m_stateFrames;
        if (stateFrames != NULL) {
            multiplayerTabButton->SetFrame(stateFrames->GetAt(IDX(MENUITEM_DISABLED)));
        }
        multiplayerTabButton->SetEnabled(false);
        multiplayerTabButton->RedrawItem();
    }

    CSBI_MenuItem* gameTabButton;
    NEW_STATUS_BAR_ITEM(
        gameTabButton,
        CSBI_MenuItem,
        world,
        SBICMD_TAB_GAME,
        TAB_CONTROLS,
        CRect(barLeft + 0x7e, barTop + 0x82, barLeft + 0x9e, barTop + 0xad),
        "GAME_STATUSBAR_TABZ_GAMETAB",
        SBI_DEFAULT,
        0
    );
    AddTabItem(TAB_CONTROLS, gameTabButton);
    m_gameTabButton = gameTabButton;

    if (AddAllSideTabs() == false) {
        return false;
    }
    if (AddSelectedTabItems() == false) {
        return false;
    }
    if (AddDialogItems() == false) {
        return false;
    }
    m_tabsBuilt = true;
    return true;
}

RVA_COMPGEN(0x00100620, 0x24, ??_GCStatusBarItem@@UAEPAXI@Z)
RVA_COMPGEN(0x001006d0, 0x1e, ??_GCSBI_RectOnly@@UAEPAXI@Z)
RVA_COMPGEN(0x001007a0, 0x1e, ??_GCSBI_MenuItem@@UAEPAXI@Z)
RVA_COMPGEN(0x00100900, 0x1e, ??_GCSBI_Image@@UAEPAXI@Z)
RVA(0x00100930, 0x16c)
void CGruntzStatusBar::RemoveAllItems(b32 deleteCollapsedSprite) {
    for (i32 i = 0; i < STATUSBAR_TAB_LIST_COUNT; i++) {
        DELETE_STATUS_ITEMS(m_tabLists[i])
    }
    if (deleteCollapsedSprite) {
        if (m_collapsedSprite) {
            m_collapsedSprite->Hide();
            m_collapsedSprite->AddFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
        }
    }
    m_statzTabButton = NULL;
    m_resourceTabButton = NULL;
    m_gruntzTabButton = NULL;
    m_multiTabButton = NULL;
    m_gameTabButton = NULL;
    m_gameResumePauseButton = NULL;
    m_gameLoadButton = NULL;
    m_gameSaveButton = NULL;
    m_gameSettingsButton = NULL;
    m_gameHelpButton = NULL;
    m_gameQuitButton = NULL;
    m_endPrimaryButton = NULL;
    m_endSecondaryButton = NULL;
    m_confirmYesButton = NULL;
    m_confirmNoButton = NULL;
    m_collapsedSprite = NULL;
    memset(m_sideTabs, 0, sizeof(m_sideTabs));
    memset(m_statzTabArrows, 0, sizeof(m_statzTabArrows));
    memset(m_gruntOvenImages, 0, sizeof(m_gruntOvenImages));
    memset(m_conveyorBeltImages, 0, sizeof(m_conveyorBeltImages));
    memset(m_resourceChipImages, 0, sizeof(m_resourceChipImages));
    memset(m_warlordHeads, 0, sizeof(m_warlordHeads));
    m_nextItemImage = NULL;
    m_fallingItemImage = NULL;
    m_destructButtonImage = NULL;
    m_resourceMainBackground = NULL;
    m_resourceUpperBackground = NULL;
    m_resourceWindowBackground = NULL;
    m_resourceMachineFramework = NULL;
    m_gruntMachine = NULL;
    m_gruntWellBackground = NULL;
    m_gruntWellGoo = NULL;
    m_tabsBuilt = false;
}

RVA(0x00100b00, 0x150)
void CGruntzStatusBar::RemoveSelectedTabItems() {
    if (m_activeTab == TAB_NONE) {
        return;
    }
    DELETE_STATUS_ITEMS(m_tabLists[IDX(m_activeTab)])
    switch (m_activeTab) {
        case TAB_GAME:
            m_gameResumePauseButton = NULL;
            m_gameLoadButton = NULL;
            m_gameSaveButton = NULL;
            m_gameSettingsButton = NULL;
            m_gameHelpButton = NULL;
            m_gameQuitButton = NULL;
            m_destructButtonImage = NULL;
            break;
        case TAB_STATZ:
            memset(m_statzTabArrows, 0, sizeof(m_statzTabArrows));
            break;
        case TAB_MULTIPLAYER:
            memset(m_warlordHeads, 0, sizeof(m_warlordHeads));
            break;
        case TAB_GRUNTZ: {
            memset(m_gruntOvenImages, 0, sizeof(m_gruntOvenImages));
            m_gruntWellBackground = NULL;
            m_gruntWellGoo = NULL;
            break;
        }
        case TAB_RESOURCE: {
            memset(m_conveyorBeltImages, 0, sizeof(m_conveyorBeltImages));
            m_gruntMachine = NULL;

            memset(m_resourceChipImages, 0, sizeof(m_resourceChipImages));
            m_resourceMainBackground = NULL;
            m_resourceUpperBackground = NULL;
            m_resourceWindowBackground = NULL;
            m_resourceMachineFramework = NULL;
            m_nextItemImage = NULL;
            m_fallingItemImage = NULL;
            break;
        }
    }
}

RVA(0x00100cb0, 0x8b)
b32 CGruntzStatusBar::Redraw() {
    if (m_position == STATUSBAR_HIDDEN) {
        tagSIZE screenSize = g_pGruntzMgr->m_modeSize;
        m_collapsedSpriteX = screenSize.cx - 0x45;
        m_collapsedSpriteY = screenSize.cy - 0x30;
        SetSpritePos(m_collapsedSpriteX, m_collapsedSpriteY);
    }

    POSITION pos = m_tabLists[IDX(TAB_CONTROLS)].GetHeadPosition();
    while (pos) {
        CStatusBarItem* item =
            static_cast<CStatusBarItem*>(m_tabLists[IDX(TAB_CONTROLS)].GetNext(pos));
        if (item) {
            item->RedrawItem();
        }
    }

    CPtrList& tab = m_tabLists[IDX(m_activeTab)];
    pos = tab.GetHeadPosition();
    while (pos) {
        CStatusBarItem* item = static_cast<CStatusBarItem*>(tab.GetNext(pos));
        if (item) {
            item->RedrawItem();
        }
    }

    UnhighlightAllMenuItems(TAB_ALL);
    m_redrawFrames = SBI_REDRAW_FRAMES;
    return true;
}

RVA(0x00100d70, 0x548)
b32 CGruntzStatusBar::SetMenuItemState(i32 cmd, i32 state) {
    if (m_statzTabButton == NULL || m_resourceTabButton == NULL || m_gruntzTabButton == NULL
        || m_multiTabButton == NULL || m_gameTabButton == NULL) {
        return false;
    }
    SbiMenuItemState itemState = static_cast<SbiMenuItemState>(state);
    switch (cmd) {
        case SBICMD_TAB_STATZ:
            if (m_layoutLocked) {
                return true;
            }
            m_statzTabButton->SetState(itemState, true);
            m_gruntzTabButton->ClearMatchingState(itemState);
            m_resourceTabButton->ClearMatchingState(itemState);
            m_multiTabButton->ClearMatchingState(itemState);
            m_gameTabButton->ClearMatchingState(itemState);
            break;
        case SBICMD_TAB_GRUNTZ:
            if (m_layoutLocked) {
                return true;
            }
            m_statzTabButton->ClearMatchingState(itemState);
            m_gruntzTabButton->SetState(itemState, true);
            m_resourceTabButton->ClearMatchingState(itemState);
            m_multiTabButton->ClearMatchingState(itemState);
            m_gameTabButton->ClearMatchingState(itemState);
            break;
        case SBICMD_TAB_RESOURCE:
            if (m_layoutLocked) {
                return true;
            }
            m_statzTabButton->ClearMatchingState(itemState);
            m_gruntzTabButton->ClearMatchingState(itemState);
            m_resourceTabButton->SetState(itemState, true);
            m_multiTabButton->ClearMatchingState(itemState);
            m_gameTabButton->ClearMatchingState(itemState);
            break;
        case SBICMD_TAB_MULTIPLAYER:
            if (m_layoutLocked) {
                return true;
            }
            m_statzTabButton->ClearMatchingState(itemState);
            m_gruntzTabButton->ClearMatchingState(itemState);
            m_resourceTabButton->ClearMatchingState(itemState);
            m_multiTabButton->SetState(itemState, true);
            m_gameTabButton->ClearMatchingState(itemState);
            break;
        case SBICMD_TAB_GAME:
            if (m_layoutLocked) {
                return true;
            }
            m_statzTabButton->ClearMatchingState(itemState);
            m_gruntzTabButton->ClearMatchingState(itemState);
            m_resourceTabButton->ClearMatchingState(itemState);
            m_multiTabButton->ClearMatchingState(itemState);
            m_gameTabButton->SetState(itemState, true);
            break;
        case SBICMD_PAUSE:
            if (m_layoutLocked) {
                return true;
            }
            m_gameResumePauseButton->SetState(itemState, true);
            m_gameLoadButton->ClearMatchingState(itemState);
            m_gameSaveButton->ClearMatchingState(itemState);
            m_gameSettingsButton->ClearMatchingState(itemState);
            m_gameHelpButton->ClearMatchingState(itemState);
            m_gameQuitButton->ClearMatchingState(itemState);
            break;
        case SBICMD_LOAD_GAME:
            if (m_layoutLocked) {
                return true;
            }
            m_gameResumePauseButton->ClearMatchingState(itemState);
            m_gameLoadButton->SetState(itemState, true);
            m_gameSaveButton->ClearMatchingState(itemState);
            m_gameSettingsButton->ClearMatchingState(itemState);
            m_gameHelpButton->ClearMatchingState(itemState);
            m_gameQuitButton->ClearMatchingState(itemState);
            break;
        case SBICMD_SAVE_GAME:
            if (m_layoutLocked) {
                return true;
            }
            m_gameResumePauseButton->ClearMatchingState(itemState);
            m_gameLoadButton->ClearMatchingState(itemState);
            m_gameSaveButton->SetState(itemState, true);
            m_gameSettingsButton->ClearMatchingState(itemState);
            m_gameHelpButton->ClearMatchingState(itemState);
            m_gameQuitButton->ClearMatchingState(itemState);
            break;
        case SBICMD_SETTINGS:
            if (m_layoutLocked) {
                return true;
            }
            m_gameResumePauseButton->ClearMatchingState(itemState);
            m_gameLoadButton->ClearMatchingState(itemState);
            m_gameSaveButton->ClearMatchingState(itemState);
            m_gameSettingsButton->SetState(itemState, true);
            m_gameHelpButton->ClearMatchingState(itemState);
            m_gameQuitButton->ClearMatchingState(itemState);
            break;
        case SBICMD_BOOTY_STATE:
            if (m_layoutLocked) {
                return true;
            }
            m_gameResumePauseButton->ClearMatchingState(itemState);
            m_gameLoadButton->ClearMatchingState(itemState);
            m_gameSaveButton->ClearMatchingState(itemState);
            m_gameSettingsButton->ClearMatchingState(itemState);
            m_gameHelpButton->SetState(itemState, true);
            m_gameQuitButton->ClearMatchingState(itemState);
            break;
        case SBICMD_QUIT:
            if (m_layoutLocked) {
                return true;
            }
            m_gameResumePauseButton->ClearMatchingState(itemState);
            m_gameLoadButton->ClearMatchingState(itemState);
            m_gameSaveButton->ClearMatchingState(itemState);
            m_gameSettingsButton->ClearMatchingState(itemState);
            m_gameHelpButton->ClearMatchingState(itemState);
            m_gameQuitButton->SetState(itemState, true);
            break;
        case SBICMD_GAME_TAB:
            if (m_layoutLocked) {
                return true;
            }
            m_gameQuitButton->SetState(itemState, true);
            break;
        case SBICMD_DIALOG_PRIMARY:
            if (m_endPrimaryButton) {
                m_endPrimaryButton->SetState(itemState, true);
            }
            m_endSecondaryButton->ClearMatchingState(itemState);
            break;
        case SBICMD_DIALOG_SECONDARY:
            if (m_endPrimaryButton) {
                m_endPrimaryButton->ClearMatchingState(itemState);
            }
            m_endSecondaryButton->SetState(itemState, true);
            break;
        case SBICMD_DIALOG_YES:
            m_confirmYesButton->SetState(itemState, true);
            m_confirmNoButton->ClearMatchingState(itemState);
            break;
        case SBICMD_DIALOG_NO:
            m_confirmYesButton->ClearMatchingState(itemState);
            m_confirmNoButton->SetState(itemState, true);
            break;
    }
    return true;
}

RVA(0x00101420, 0x110)
b32 CGruntzStatusBar::UnhighlightAllMenuItems(GZ_ENUM_PARAM(StatusBarTab, i32) tab) {
    if (tab == TAB_ALL || tab == TAB_CONTROLS) {
        if (m_statzTabButton) {
            m_statzTabButton->Unhighlight();
        }
        if (m_gruntzTabButton) {
            m_gruntzTabButton->Unhighlight();
        }
        if (m_resourceTabButton) {
            m_resourceTabButton->Unhighlight();
        }
        if (m_multiTabButton) {
            m_multiTabButton->Unhighlight();
        }
        if (m_gameTabButton) {
            m_gameTabButton->Unhighlight();
        }
    }
    if (tab == TAB_GAME || tab == TAB_ALL) {
        if (m_gameResumePauseButton) {
            m_gameResumePauseButton->Unhighlight();
        }
        if (m_gameLoadButton) {
            m_gameLoadButton->Unhighlight();
        }
        if (m_gameSaveButton) {
            m_gameSaveButton->Unhighlight();
        }
        if (m_gameSettingsButton) {
            m_gameSettingsButton->Unhighlight();
        }
        if (m_gameHelpButton) {
            m_gameHelpButton->Unhighlight();
        }
        if (m_gameQuitButton) {
            m_gameQuitButton->Unhighlight();
        }
    }
    if (tab == TAB_DIALOG || tab == TAB_ALL) {
        if (m_endPrimaryButton) {
            m_endPrimaryButton->Unhighlight();
        }
        if (m_endSecondaryButton) {
            m_endSecondaryButton->Unhighlight();
        }
        if (m_confirmYesButton) {
            m_confirmYesButton->Unhighlight();
        }
        if (m_confirmNoButton) {
            m_confirmNoButton->Unhighlight();
        }
    }
    return true;
}

RVA(0x00101580, 0x806)
b32 CGruntzStatusBar::AddGameTabItems() {
    CWap* world = m_world;
    i32 barLeft = m_barRect.left;
    i32 barTop = m_barRect.top;

    switch (m_gameTabContent) {
        case GAME_TAB_MISSION_STATUS: {
            CSBI_ImageSet* missionStatusImage;
            if (g_pGruntzMgr->GetGruntMgr()->GetFinishState() == FINISH_STATE_VICTORY) {
                NEW_STATUS_BAR_ITEM(
                    missionStatusImage,
                    CSBI_ImageSet,
                    world,
                    SBICMD_MISSION_STATUS,
                    TAB_GAME,
                    CRect(barLeft, barTop + 0xd7, barLeft + 0x9f, barTop + 0x118),
                    "GAME_STATUSBAR_TABZ_GAMETAB_MISSIONSTATUS",
                    1,
                    0
                );
                AddTabItem(TAB_GAME, missionStatusImage);
            } else {
                NEW_STATUS_BAR_ITEM(
                    missionStatusImage,
                    CSBI_ImageSet,
                    world,
                    SBICMD_MISSION_STATUS,
                    TAB_GAME,
                    CRect(barLeft, barTop + 0xd7, barLeft + 0x9f, barTop + 0x118),
                    "GAME_STATUSBAR_TABZ_GAMETAB_MISSIONSTATUS",
                    2,
                    0
                );
                AddTabItem(TAB_GAME, missionStatusImage);
            }
            break;
        }
        default: {
            CSBI_MenuItem* gateButton;
            if (m_gameplayControlsDisabled != false && g_pGruntzMgr->IsPaused() != false) {
                CSBI_MenuItem* resumeButton;
                NEW_STATUS_BAR_ITEM(
                    resumeButton,
                    CSBI_MenuItem,
                    world,
                    SBICMD_PAUSE,
                    TAB_GAME,
                    CRect(barLeft, barTop + 0xd5, barLeft + 0x9f, barTop + 0xec),
                    "GAME_STATUSBAR_TABZ_GAMETAB_RESUME",
                    SBI_DEFAULT,
                    0
                );
                AddTabItem(TAB_GAME, resumeButton);
                gateButton = resumeButton;
            } else {
                CSBI_MenuItem* pauseButton;
                NEW_STATUS_BAR_ITEM(
                    pauseButton,
                    CSBI_MenuItem,
                    world,
                    SBICMD_PAUSE,
                    TAB_GAME,
                    CRect(barLeft, barTop + 0xd5, barLeft + 0x9f, barTop + 0xec),
                    "GAME_STATUSBAR_TABZ_GAMETAB_PAUSE",
                    SBI_DEFAULT,
                    0
                );
                AddTabItem(TAB_GAME, pauseButton);
                gateButton = pauseButton;
            }
            m_gameResumePauseButton = gateButton;

            CSBI_MenuItem* loadButton;
            NEW_STATUS_BAR_ITEM(
                loadButton,
                CSBI_MenuItem,
                world,
                SBICMD_LOAD_GAME,
                TAB_GAME,
                CRect(barLeft, barTop + 0x125, barLeft + 0x9f, barTop + 0x13c),
                "GAME_STATUSBAR_TABZ_GAMETAB_LOAD",
                SBI_DEFAULT,
                0
            );
            AddTabItem(TAB_GAME, loadButton);
            m_gameLoadButton = loadButton;
            if (g_pGruntzMgr->m_gameMode == GAMEMODE_MULTIPLAYER) {
                loadButton->SetEnabled(false);
            }

            CSBI_MenuItem* saveButton;
            NEW_STATUS_BAR_ITEM(
                saveButton,
                CSBI_MenuItem,
                world,
                SBICMD_SAVE_GAME,
                TAB_GAME,
                CRect(barLeft, barTop + 0xfd, barLeft + 0x9f, barTop + 0x114),
                "GAME_STATUSBAR_TABZ_GAMETAB_SAVE",
                SBI_DEFAULT,
                0
            );
            AddTabItem(TAB_GAME, saveButton);
            m_gameSaveButton = saveButton;
            if (g_pGruntzMgr->m_gameMode == GAMEMODE_MULTIPLAYER) {
                saveButton->SetEnabled(false);
            }

            CSBI_MenuItem* settingsButton;
            NEW_STATUS_BAR_ITEM(
                settingsButton,
                CSBI_MenuItem,
                world,
                SBICMD_SETTINGS,
                TAB_GAME,
                CRect(barLeft, barTop + 0x14d, barLeft + 0x9f, barTop + 0x164),
                "GAME_STATUSBAR_TABZ_GAMETAB_SETTINGS",
                SBI_DEFAULT,
                0
            );
            AddTabItem(TAB_GAME, settingsButton);
            m_gameSettingsButton = settingsButton;

            CSBI_MenuItem* helpButton;
            NEW_STATUS_BAR_ITEM(
                helpButton,
                CSBI_MenuItem,
                world,
                SBICMD_BOOTY_STATE,
                TAB_GAME,
                CRect(barLeft, barTop + 0x175, barLeft + 0x9f, barTop + 0x18c),
                "GAME_STATUSBAR_TABZ_GAMETAB_HELP",
                SBI_DEFAULT,
                0
            );
            AddTabItem(TAB_GAME, helpButton);
            m_gameHelpButton = helpButton;
            if (g_pGruntzMgr->m_gameMode == GAMEMODE_MULTIPLAYER) {
                helpButton->SetEnabled(false);
            }

            CSBI_MenuItem* quitButton;
            NEW_STATUS_BAR_ITEM(
                quitButton,
                CSBI_MenuItem,
                world,
                SBICMD_QUIT,
                TAB_GAME,
                CRect(barLeft, barTop + 0x19d, barLeft + 0x9f, barTop + 0x1b4),
                "GAME_STATUSBAR_TABZ_GAMETAB_QUIT",
                SBI_DEFAULT,
                0
            );
            AddTabItem(TAB_GAME, quitButton);
            m_gameQuitButton = quitButton;

            CSBI_ImageSet* destructButtonImage;
            NEW_STATUS_BAR_ITEM(
                destructButtonImage,
                CSBI_ImageSet,
                world,
                SBICMD_DESTRUCT,
                TAB_GAME,
                CRect(barLeft + 0x22, barTop + 0x1be, barLeft + 0x7d, barTop + 0x1d6),
                "GAME_STATUSBAR_TABZ_GAMETAB_DESTRUCT",
                IDX(m_destructButtonFrame),
                0
            );
            AddTabItem(TAB_GAME, destructButtonImage);
            m_destructButtonImage = destructButtonImage;
            if (g_pGruntzMgr->m_gameMode != GAMEMODE_QUESTZ) {
                destructButtonImage->SetEnabled(false);
                m_destructButtonFrame = DESTRUCT_FRAME_DISABLED;
                m_destructWarningState = DESTRUCT_WARNING_INACTIVE;
                m_destructButtonImage->SetFrameIndex(IDX(DESTRUCT_FRAME_DISABLED));
            }
            break;
        }
    }
    return true;
}

RVA_COMPGEN(0x00101fd0, 0x1e, ??_GCSBI_ImageSet@@UAEPAXI@Z)

RVA(0x001020a0, 0xae)
b32 CGruntzStatusBar::SetGameTabContent(GameTabContent content, b32 forceReload) {
    if (content == m_gameTabContent && forceReload == false) {
        return true;
    }
    DELETE_STATUS_ITEMS(m_tabLists[IDX(TAB_GAME)])
    m_gameResumePauseButton = NULL;
    m_gameLoadButton = NULL;
    m_gameSaveButton = NULL;
    m_gameSettingsButton = NULL;
    m_gameHelpButton = NULL;
    m_gameQuitButton = NULL;
    m_gameTabContent = content;

    if (!AddSelectedTabItems()) {
        g_pGruntzMgr->ReportError(IDS_ADD_STATUS_BAR_ITEMS, 0x44a);
        return false;
    }
    Redraw();
    return true;
}

RVA(0x00102180, 0x5f)
void CGruntzStatusBar::Pause(b32 show) {
    if (m_position == STATUSBAR_HIDDEN) {
        Restore();
    }
    if (show && m_activeTab != TAB_GAME) {
        SetMenuItemState(SBICMD_TAB_GAME, MENUITEM_SELECTED);
    }
    if (m_gameResumePauseButton) {
        m_gameResumePauseButton->SetImage(
            "GAME_STATUSBAR_TABZ_GAMETAB_RESUME",
            IDX(MENUITEM_NORMAL)
        );
        Redraw();
        m_gameResumePauseButton->RedrawItem();
    }
    m_gameplayControlsDisabled = true;
}

RVA(0x00102200, 0x37)
void CGruntzStatusBar::UnPause() {
    if (m_gameResumePauseButton) {
        m_gameResumePauseButton->SetImage(
            "GAME_STATUSBAR_TABZ_GAMETAB_PAUSE",
            IDX(MENUITEM_NORMAL)
        );
        Redraw();
        m_gameResumePauseButton->RedrawItem();
    }
    m_gameplayControlsDisabled = false;
}

RVA(0x00102250, 0x1de4)
b32 CGruntzStatusBar::AddSelectedTabItems() {
    CWap* world = m_world;
    i32 barLeft = m_barRect.left;
    i32 barTop = m_barRect.top;

    switch (m_activeTab) {
        case TAB_GRUNTZ: {
            CSBI_Image* imageItem;
            CSBI_WellGoo* wellGoo;
            NEW_STATUS_BAR_ITEM(
                imageItem,
                CSBI_Image,
                world,
                SBICMD_TAB_TITLE_TEXT,
                TAB_GRUNTZ,
                CRect(barLeft + 0x18, barTop + 0xaf, barLeft + 0x70, barTop + 0xbe),
                "GAME_STATUSBAR_TABZ_GRUNTZTAB_TITLETEXT",
                SBI_DEFAULT,
                0
            );
            AddTabItem(TAB_GRUNTZ, imageItem);

            for (i32 i = 0; i < GRUNT_OVEN_COUNT; i++) {
                CSBI_ImageSet* ovenImage;
                NEW_STATUS_BAR_ITEM(
                    ovenImage,
                    CSBI_ImageSet,
                    world,
                    IDX(SBICMD_GRUNT_SLOT_FIRST) + i,
                    TAB_GRUNTZ,
                    CRect(
                        barLeft + 0xe,
                        barTop + 0xcc + i * 0x36,
                        barLeft + 0x39,
                        barTop + 0xfe + i * 0x36
                    ),
                    "GAME_STATUSBAR_TABZ_GRUNTZTAB_GRUNTOVEN",
                    m_gruntOvenSlots[i].m_frameIndex,
                    0
                );
                AddTabItem(TAB_GRUNTZ, ovenImage);
                m_gruntOvenImages[i] = ovenImage;
                CShadeTable* shadeTable = g_pGruntzMgr->GruntPalettes()->GetShadeTable(
                    IDX(g_pGruntzMgr->m_players[g_curPlayer].GetColor()),
                    0
                );
                if (shadeTable == NULL) {
                    shadeTable = g_pGruntzMgr->GruntPalettes()->GetShadeTable(IDX(TINT_GREEN), 0);
                }
                m_gruntOvenImages[i]->GetFrameSet()->SetAllShadeModes(SHADE_PAL_16);
                m_gruntOvenImages[i]->GetFrameSet()->SetAllShadeTables(shadeTable);
            }
            NEW_STATUS_BAR_ITEM(
                imageItem,
                CSBI_Image,
                world,
                SBICMD_GRUNT_WELL,
                TAB_GRUNTZ,
                CRect(barLeft + 0x4c, barTop + 0xc8, barLeft + 0x97, barTop + 0x1cd),
                "GAME_STATUSBAR_TABZ_GRUNTZTAB_WELL",
                SBI_DEFAULT,
                0
            );
            AddTabItem(TAB_GRUNTZ, imageItem);
            m_gruntWellBackground = imageItem;
            imageItem->SetEnabled(true);
            NEW_STATUS_BAR_ITEM(
                imageItem,
                CSBI_Image,
                world,
                SBICMD_GRUNT_OVENS_TEXT,
                TAB_GRUNTZ,
                CRect(barLeft + 0x1e, barTop + 0xc4, barLeft + 0x3d, barTop + 0xcd),
                "GAME_STATUSBAR_TABZ_GRUNTZTAB_OVENZTEXT",
                SBI_DEFAULT,
                0
            );
            AddTabItem(TAB_GRUNTZ, imageItem);
            NEW_STATUS_BAR_ITEM(
                imageItem,
                CSBI_Image,
                world,
                SBICMD_GRUNT_WELL_TEXT,
                TAB_GRUNTZ,
                CRect(barLeft + 0x68, barTop + 0x1cf, barLeft + 0x87, barTop + 0x1d8),
                "GAME_STATUSBAR_TABZ_GRUNTZTAB_WELLTEXT",
                SBI_DEFAULT,
                0
            );
            AddTabItem(TAB_GRUNTZ, imageItem);
            wellGoo = new CSBI_WellGoo;
            if (!wellGoo->Init(
                    this,
                    world,
                    SBICMD_GRUNT_WELL_GOO,
                    TAB_GRUNTZ,
                    CRect(barLeft + 0x6e, barTop + 0xf8, barLeft + 0x81, barTop + 0x1b3),
                    "GAME_STATUSBAR_TABZ_GRUNTZTAB_WELLGOO",
                    m_gruntWellLevel
                )) {
                delete wellGoo;
                return false;
            }
            m_gruntWellGoo = wellGoo;
            AddTabItem(TAB_GRUNTZ, wellGoo);
            break;
        }

        case TAB_RESOURCE: {
            CSBI_Image* imageItem;
            CSBI_ImageSet* imageSetItem;
            CSBI_ImageSetAni* shredderAnimation;
            CSBI_GruntMachine* gruntMachine;
            NEW_STATUS_BAR_ITEM(
                imageItem,
                CSBI_Image,
                world,
                SBICMD_TAB_TITLE_TEXT,
                TAB_RESOURCE,
                CRect(barLeft + 0x18, barTop + 0xaf, barLeft + 0x70, barTop + 0xbe),
                "GAME_STATUSBAR_TABZ_RESOURCETAB_TITLETEXT",
                SBI_DEFAULT,
                0
            );
            AddTabItem(TAB_RESOURCE, imageItem);
            NEW_STATUS_BAR_ITEM(
                imageItem,
                CSBI_Image,
                world,
                SBICMD_RESOURCE_MAIN_BACKGROUND,
                TAB_RESOURCE,
                CRect(barLeft, barTop + 0x135, barLeft + 0x9f, barTop + 0x1be),
                "GAME_STATUSBAR_TABZ_RESOURCETAB_MAINBACKGROUND",
                SBI_DEFAULT,
                0
            );
            AddTabItem(TAB_RESOURCE, imageItem);
            m_resourceMainBackground = imageItem;
            NEW_STATUS_BAR_ITEM(
                imageItem,
                CSBI_Image,
                world,
                SBICMD_RESOURCE_UPPER_BACKGROUND,
                TAB_RESOURCE,
                CRect(barLeft, barTop + 0xfb, barLeft + 0x9f, barTop + 0x134),
                "GAME_STATUSBAR_TABZ_RESOURCETAB_UPPERBACKGROUND",
                SBI_DEFAULT,
                0
            );
            AddTabItem(TAB_RESOURCE, imageItem);
            m_resourceUpperBackground = imageItem;
            NEW_STATUS_BAR_ITEM(
                imageItem,
                CSBI_Image,
                world,
                SBICMD_RESOURCE_WINDOW_BACKGROUND,
                TAB_RESOURCE,
                CRect(barLeft + 0x48, barTop + 0xd3, barLeft + 0x67, barTop + 0xf3),
                "GAME_STATUSBAR_TABZ_RESOURCETAB_WINDOWBACKGROUND",
                SBI_DEFAULT,
                0
            );
            AddTabItem(TAB_RESOURCE, imageItem);
            m_resourceWindowBackground = imageItem;
            // This trace is inferred from the inline budget; its words and arguments are ours.
            TRACE("resource belts %d %d\n", imageItem->GetCommandId(), imageItem->GetTab());

            NEW_STATUS_BAR_ITEM(
                imageSetItem,
                CSBI_ImageSet,
                world,
                SBICMD_RESOURCE_BELT_TOOLS,
                TAB_RESOURCE,
                CRect(barLeft + 0x19, barTop + 0x11c, barLeft + 0x3c, barTop + 0x130),
                "GAME_STATUSBAR_TABZ_RESOURCETAB_BELT",
                m_conveyorBelts[RESOURCE_TOOLZ].m_frameIndex,
                0
            );
            AddTabItem(TAB_RESOURCE, imageSetItem);
            m_conveyorBeltImages[RESOURCE_TOOLZ] = imageSetItem;
            NEW_STATUS_BAR_ITEM(
                imageSetItem,
                CSBI_ImageSet,
                world,
                SBICMD_RESOURCE_BELT_TOYS,
                TAB_RESOURCE,
                CRect(barLeft + 0x40, barTop + 0x11c, barLeft + 0x63, barTop + 0x130),
                "GAME_STATUSBAR_TABZ_RESOURCETAB_BELT",
                m_conveyorBelts[RESOURCE_TOYZ].m_frameIndex,
                0
            );
            AddTabItem(TAB_RESOURCE, imageSetItem);
            m_conveyorBeltImages[RESOURCE_TOYZ] = imageSetItem;
            NEW_STATUS_BAR_ITEM(
                imageSetItem,
                CSBI_ImageSet,
                world,
                SBICMD_RESOURCE_BELT_BRICKS,
                TAB_RESOURCE,
                CRect(barLeft + 0x68, barTop + 0x11c, barLeft + 0x8b, barTop + 0x130),
                "GAME_STATUSBAR_TABZ_RESOURCETAB_BELT",
                m_conveyorBelts[RESOURCE_BRICKZ].m_frameIndex,
                0
            );
            AddTabItem(TAB_RESOURCE, imageSetItem);
            m_conveyorBeltImages[RESOURCE_BRICKZ] = imageSetItem;

            NEW_STATUS_BAR_ITEM(
                imageSetItem,
                CSBI_ImageSet,
                world,
                SBICMD_RESOURCE_CURRENT_ITEM,
                TAB_RESOURCE,
                CRect(
                    m_nextItemRect.left + barLeft,
                    m_nextItemRect.top + barTop,
                    m_nextItemRect.right + barLeft,
                    m_nextItemRect.bottom + barTop
                ),
                "GAME_INGAMEICONZ_GREYCHIPZ",
                IDX(m_nextItem),
                0
            );
            AddTabItem(TAB_RESOURCE, imageSetItem);
            m_nextItemImage = imageSetItem;
            imageSetItem->SetEnabled(false);

            for (i32 i = 0; i < RESOURCE_ROW_COUNT; i++) {
                CSBI_ImageSet* toolIcon;
                NEW_STATUS_BAR_ITEM(
                    toolIcon,
                    CSBI_ImageSet,
                    world,
                    IDX(SBICMD_TOOL_RESOURCE_FIRST) + i,
                    TAB_RESOURCE,
                    CRect(
                        barLeft + 0x1d,
                        barTop + 0x13e + i * 0x20,
                        barLeft + 0x34,
                        barTop + 0x155 + i * 0x20
                    ),
                    "GAME_INGAMEICONZ_NORMCHIPZ",
                    m_resourceChips[RESOURCE_TOOLZ][i].m_frameIndex,
                    0
                );
                AddTabItem(TAB_RESOURCE, toolIcon);
                m_resourceChipImages[RESOURCE_TOOLZ][i] = toolIcon;
                CSBI_ImageSet* toyIcon;
                NEW_STATUS_BAR_ITEM(
                    toyIcon,
                    CSBI_ImageSet,
                    world,
                    IDX(SBICMD_TOY_RESOURCE_FIRST) + i,
                    TAB_RESOURCE,
                    CRect(
                        barLeft + 0x45,
                        barTop + 0x13e + i * 0x20,
                        barLeft + 0x5c,
                        barTop + 0x155 + i * 0x20
                    ),
                    "GAME_INGAMEICONZ_NORMCHIPZ",
                    m_resourceChips[RESOURCE_TOYZ][i].m_frameIndex,
                    0
                );
                AddTabItem(TAB_RESOURCE, toyIcon);
                m_resourceChipImages[RESOURCE_TOYZ][i] = toyIcon;
                CSBI_ImageSet* brickIcon;
                NEW_STATUS_BAR_ITEM(
                    brickIcon,
                    CSBI_ImageSet,
                    world,
                    IDX(SBICMD_BRICK_RESOURCE_FIRST) + i,
                    TAB_RESOURCE,
                    CRect(
                        barLeft + 0x6d,
                        barTop + 0x13e + i * 0x20,
                        barLeft + 0x84,
                        barTop + 0x155 + i * 0x20
                    ),
                    "GAME_INGAMEICONZ_NORMCHIPZ",
                    m_resourceChips[RESOURCE_BRICKZ][i].m_frameIndex,
                    0
                );
                AddTabItem(TAB_RESOURCE, brickIcon);
                m_resourceChipImages[RESOURCE_BRICKZ][i] = brickIcon;
            }

            gruntMachine = new CSBI_GruntMachine;
            if (!gruntMachine->Init(
                    this,
                    world,
                    SBICMD_RESOURCE_MACHINE_BACKGROUND,
                    TAB_RESOURCE,
                    CRect(barLeft, barTop + 0xc8, barLeft + 0x9f, barTop + 0xfa),
                    "GAME_STATUSBAR_TABZ_RESOURCETAB_MACHINE",
                    m_leftMachine.m_frameIndex,
                    m_rightMachine.m_frameIndex
                )) {
                delete gruntMachine;
                return false;
            }
            m_gruntMachine = gruntMachine;
            AddTabItem(TAB_RESOURCE, gruntMachine);

            NEW_STATUS_BAR_ITEM(
                imageItem,
                CSBI_Image,
                world,
                SBICMD_RESOURCE_MACHINE_FOREGROUND,
                TAB_RESOURCE,
                CRect(barLeft, barTop + 0x135, barLeft + 0x9f, barTop + 0x1df),
                "GAME_STATUSBAR_TABZ_RESOURCETAB_FRAMEWORK",
                SBI_DEFAULT,
                0
            );
            AddTabItem(TAB_RESOURCE, imageItem);
            m_resourceMachineFramework = imageItem;

            shredderAnimation = new CSBI_ImageSetAni;
            if (!shredderAnimation->Init(
                    this,
                    world,
                    SBICMD_CONVEYOR_TOP,
                    TAB_RESOURCE,
                    CRect(barLeft, barTop + 0x1bf, barLeft + 0x9f, barTop + 0x1cc),
                    "GAME_STATUSBAR_TABZ_RESOURCETAB_TOPSHREDDER",
                    SBI_DEFAULT,
                    SBI_DEFAULT,
                    0x64,
                    1,
                    1
                )) {
                delete shredderAnimation;
                return false;
            }
            AddTabItem(TAB_RESOURCE, shredderAnimation);

            NEW_STATUS_BAR_ITEM(
                imageSetItem,
                CSBI_ImageSet,
                world,
                SBICMD_RESOURCE_FALLING_ITEM,
                TAB_RESOURCE,
                CRect(
                    m_fallingItemRect.left + barLeft,
                    m_fallingItemRect.top + barTop,
                    m_fallingItemRect.right + barLeft,
                    m_fallingItemRect.bottom + barTop
                ),
                "GAME_INGAMEICONZ_NORMCHIPZ",
                IDX(m_fallingItem),
                0
            );
            AddTabItem(TAB_RESOURCE, imageSetItem);
            m_fallingItemImage = imageSetItem;
            imageSetItem->SetEnabled(false);

            shredderAnimation = new CSBI_ImageSetAni;
            if (!shredderAnimation->Init(
                    this,
                    world,
                    SBICMD_CONVEYOR_BOTTOM,
                    TAB_RESOURCE,
                    CRect(barLeft, barTop + 0x1c7, barLeft + 0x9f, barTop + 0x1df),
                    "GAME_STATUSBAR_TABZ_RESOURCETAB_BOTTOMSHREDDER",
                    SBI_DEFAULT,
                    SBI_DEFAULT,
                    0x64,
                    1,
                    1
                )) {
                delete shredderAnimation;
                return false;
            }
            AddTabItem(TAB_RESOURCE, shredderAnimation);
            break;
        }

        case TAB_MULTIPLAYER: {
            CSBI_Image* imageItem;
            CSBI_WarlordHead* warlordHead;
            CSBI_StatzTabGruntBar* gruntBar;
            NEW_STATUS_BAR_ITEM(
                imageItem,
                CSBI_Image,
                world,
                SBICMD_TAB_TITLE_TEXT,
                TAB_MULTIPLAYER,
                CRect(barLeft + 0x18, barTop + 0xaf, barLeft + 0x70, barTop + 0xbe),
                "GAME_STATUSBAR_TABZ_MULTIPLAYERTAB_TITLETEXT",
                SBI_DEFAULT,
                0
            );
            AddTabItem(TAB_MULTIPLAYER, imageItem);

            NEW_STATUS_BAR_ITEM(
                warlordHead,
                CSBI_WarlordHead,
                world,
                SBICMD_MULTIPLAYER_HEAD1,
                TAB_MULTIPLAYER,
                CRect(barLeft + 0x53, barTop + 0xcf, barLeft + 0x8e, barTop + 0x10a),
                "GAME_STATUSBAR_TABZ_MULTIPLAYERTAB_HEAD1",
                1,
                0
            );
            m_warlordHeads[0] = warlordHead;
            AddTabItem(TAB_MULTIPLAYER, warlordHead);
            NEW_STATUS_BAR_ITEM(
                warlordHead,
                CSBI_WarlordHead,
                world,
                SBICMD_MULTIPLAYER_HEAD2,
                TAB_MULTIPLAYER,
                CRect(barLeft + 0x53, barTop + 0x112, barLeft + 0x8e, barTop + 0x14d),
                "GAME_STATUSBAR_TABZ_MULTIPLAYERTAB_HEAD2",
                1,
                0
            );
            m_warlordHeads[1] = warlordHead;
            AddTabItem(TAB_MULTIPLAYER, warlordHead);
            NEW_STATUS_BAR_ITEM(
                warlordHead,
                CSBI_WarlordHead,
                world,
                SBICMD_MULTIPLAYER_HEAD3,
                TAB_MULTIPLAYER,
                CRect(barLeft + 0x53, barTop + 0x155, barLeft + 0x8e, barTop + 0x190),
                "GAME_STATUSBAR_TABZ_MULTIPLAYERTAB_HEAD3",
                1,
                0
            );
            m_warlordHeads[2] = warlordHead;
            AddTabItem(TAB_MULTIPLAYER, warlordHead);
            NEW_STATUS_BAR_ITEM(
                warlordHead,
                CSBI_WarlordHead,
                world,
                SBICMD_MULTIPLAYER_HEAD4,
                TAB_MULTIPLAYER,
                CRect(barLeft + 0x53, barTop + 0x197, barLeft + 0x8e, barTop + 0x1d2),
                "GAME_STATUSBAR_TABZ_MULTIPLAYERTAB_HEAD4",
                1,
                0
            );
            m_warlordHeads[3] = warlordHead;
            AddTabItem(TAB_MULTIPLAYER, warlordHead);

            for (i32 playerIndex = 0; playerIndex < 4; playerIndex++) {
                CPlayerSlot* player = &g_pGruntzMgr->m_players[playerIndex];
                CShadeTable* shadeTable;
                if (player->HasJoinedRound() != false && player->HasDropped() == false) {
                    shadeTable =
                        g_pGruntzMgr->GruntPalettes()->GetShadeTable(IDX(player->GetColor()), 0);
                    if (playerIndex == m_multiplayerPlayerIndex) {
                        m_warlordHeads[playerIndex]->SetState(IDX(WARLORD_HEAD_VIEWED));
                    }
                } else {
                    shadeTable = g_pGruntzMgr->GruntPalettes()->GetShadeTable(IDX(TINT_GREEN), 0);
                    m_warlordHeads[playerIndex]->SetState(IDX(WARLORD_HEAD_OUT));
                }

                m_warlordHeads[playerIndex]->SetHeadShading(SHADE_PAL_16, shadeTable);
            }

            for (i32 i = 0; i < TM_UNITS_PER_PLAYER; i++) {
                gruntBar = new CSBI_StatzTabGruntBar;
                if (!gruntBar->Init(
                        this,
                        world,
                        IDX(SBICMD_CURSOR_TARGET_FIRST) + i,
                        TAB_MULTIPLAYER,
                        CRect(
                            barLeft + 0x17,
                            barTop + 0xc8 + i * 0x12,
                            barLeft + 0x52,
                            barTop + 0xd9 + i * 0x12
                        ),
                        "GAME_STATUSBAR_TABZ_STATZTAB_SMALLICONZ",
                        m_multiplayerPlayerIndex,
                        i,
                        0
                    )) {
                    delete gruntBar;
                    return false;
                }
                AddTabItem(TAB_MULTIPLAYER, gruntBar);
            }
            break;
        }

        case TAB_STATZ: {
            CSBI_Image* imageItem;
            CSBI_StatzTabArrow* sampleArrow;
            CSBI_StatzTabGruntBar* gruntBar;
            NEW_STATUS_BAR_ITEM(
                imageItem,
                CSBI_Image,
                world,
                SBICMD_TAB_TITLE_TEXT,
                TAB_STATZ,
                CRect(barLeft + 0x18, barTop + 0xaf, barLeft + 0x70, barTop + 0xbe),
                "GAME_STATUSBAR_TABZ_STATZTAB_TITLETEXT",
                SBI_DEFAULT,
                0
            );
            AddTabItem(TAB_STATZ, imageItem);

            i32 arrowLeftOffset = 0xa;
            i32 arrowRightOffset = 0x21;
            if (m_position == STATUSBAR_DOCK_LEFT) {
                arrowLeftOffset = 0x7d;
                arrowRightOffset = 0x95;
            }
            for (i32 i = 0; i < TM_UNITS_PER_PLAYER; i++) {
                sampleArrow = new CSBI_StatzTabArrow;
                if (!sampleArrow->Init(
                        this,
                        world,
                        IDX(SBICMD_STAT_TOGGLE_FIRST) + i,
                        TAB_STATZ,
                        CRect(
                            barLeft + arrowLeftOffset,
                            barTop + 0xc8 + i * 0x12,
                            barLeft + arrowRightOffset,
                            barTop + 0xd9 + i * 0x12
                        ),
                        "GAME_STATUSBAR_TABZ_STATZTAB_ARROW",
                        SBI_DEFAULT,
                        SBI_DEFAULT,
                        0x64,
                        0,
                        0
                    )) {
                    delete sampleArrow;
                    return false;
                }
                m_statzTabArrows[i] = sampleArrow;
                AddTabItem(TAB_STATZ, sampleArrow);
                if (m_sideTabModes[i] != STATUS_SAMPLE_NONE) {
                    sampleArrow->SetOut(m_position, false);
                } else {
                    sampleArrow->SetIn(m_position, false);
                }
                gruntBar = new CSBI_StatzTabGruntBar;
                if (!gruntBar->Init(
                        this,
                        world,
                        IDX(SBICMD_CURSOR_TARGET_FIRST) + i,
                        TAB_STATZ,
                        CRect(
                            barLeft + 0x28,
                            barTop + 0xc8 + i * 0x12,
                            barLeft + 0x77,
                            barTop + 0xd9 + i * 0x12
                        ),
                        "GAME_STATUSBAR_TABZ_STATZTAB_SMALLICONZ",
                        g_curPlayer,
                        i,
                        1
                    )) {
                    delete gruntBar;
                    return false;
                }
                AddTabItem(TAB_STATZ, gruntBar);
            }
            break;
        }

        case TAB_GAME: {
            CSBI_Image* imageItem;
            NEW_STATUS_BAR_ITEM(
                imageItem,
                CSBI_Image,
                world,
                SBICMD_TAB_TITLE_TEXT,
                TAB_GAME,
                CRect(barLeft + 0x18, barTop + 0xaf, barLeft + 0x70, barTop + 0xbe),
                "GAME_STATUSBAR_TABZ_GAMETAB_TITLETEXT",
                SBI_DEFAULT,
                0
            );
            AddTabItem(TAB_GAME, imageItem);

            NEW_STATUS_BAR_ITEM(
                imageItem,
                CSBI_ImageSet,
                world,
                SBICMD_WARPSTONE_BASE,
                TAB_GAME,
                CRect(barLeft, barTop, barLeft + 0x9f, barTop + 0x7f),
                "GAME_STATUSBAR_TABZ_GAMETAB_WARPSTONE",
                1,
                0
            );
            AddTabItem(TAB_GAME, imageItem);
            if (g_pGruntzMgr->GetGruntMgr()->HasWarpStone(WARPSTONE_FRAGMENT_FIRST)) {
                NEW_STATUS_BAR_ITEM(
                    imageItem,
                    CSBI_ImageSet,
                    world,
                    SBICMD_WARPSTONE_FRAGMENT1,
                    TAB_GAME,
                    CRect(barLeft + 0x17, barTop + 0xe, barLeft + 0x52, barTop + 0x44),
                    "GAME_STATUSBAR_TABZ_GAMETAB_WARPSTONE",
                    2,
                    0
                );
                AddTabItem(TAB_GAME, imageItem);
            }
            if (g_pGruntzMgr->GetGruntMgr()->HasWarpStone(WARPSTONE_FRAGMENT_SECOND)) {
                NEW_STATUS_BAR_ITEM(
                    imageItem,
                    CSBI_ImageSet,
                    world,
                    SBICMD_WARPSTONE_FRAGMENT2,
                    TAB_GAME,
                    CRect(barLeft + 0x4c, barTop + 0xf, barLeft + 0x87, barTop + 0x3e),
                    "GAME_STATUSBAR_TABZ_GAMETAB_WARPSTONE",
                    3,
                    0
                );
                AddTabItem(TAB_GAME, imageItem);
            }
            if (g_pGruntzMgr->GetGruntMgr()->HasWarpStone(WARPSTONE_FRAGMENT_THIRD)) {
                NEW_STATUS_BAR_ITEM(
                    imageItem,
                    CSBI_ImageSet,
                    world,
                    SBICMD_WARPSTONE_FRAGMENT3,
                    TAB_GAME,
                    CRect(barLeft + 0x1b, barTop + 0x3b, barLeft + 0x52, barTop + 0x71),
                    "GAME_STATUSBAR_TABZ_GAMETAB_WARPSTONE",
                    4,
                    0
                );
                AddTabItem(TAB_GAME, imageItem);
            }
            if (g_pGruntzMgr->GetGruntMgr()->HasWarpStone(WARPSTONE_FRAGMENT_FOURTH)) {
                NEW_STATUS_BAR_ITEM(
                    imageItem,
                    CSBI_ImageSet,
                    world,
                    SBICMD_WARPSTONE_FRAGMENT4,
                    TAB_GAME,
                    CRect(barLeft + 0x4a, barTop + 0x35, barLeft + 0x89, barTop + 0x74),
                    "GAME_STATUSBAR_TABZ_GAMETAB_WARPSTONE",
                    5,
                    0
                );
                AddTabItem(TAB_GAME, imageItem);
            }
            AddGameTabItems();
            break;
        }
    }
    return true;
}

RVA_COMPGEN(0x001047c0, 0x1e, ??_GCSBI_ImageSetAni@@UAEPAXI@Z)
RVA_COMPGEN(0x001048c0, 0x1e, ??_GCSBI_StatzTabArrow@@UAEPAXI@Z)
RVA_COMPGEN(0x001049d0, 0x1e, ??_GCSBI_WarlordHead@@UAEPAXI@Z)
RVA_COMPGEN(0x00104ad0, 0x1e, ??_GCSBI_StatzTabGruntBar@@UAEPAXI@Z)
RVA_COMPGEN(0x00104b80, 0x1e, ??_GCSBI_WellGoo@@UAEPAXI@Z)
RVA_COMPGEN(0x00104cb0, 0x1e, ??_GCSBI_GruntMachine@@UAEPAXI@Z)

RVA(0x00104d60, 0x48)
b32 CGruntzStatusBar::RestoreAllItems() {
    if (m_position == STATUSBAR_HIDDEN) {
        return AddStatusBarSprite();
    }
    if (!AddAllItems()) {
        g_pGruntzMgr->ReportError(IDS_ADD_STATUS_BAR_ITEMS, 0x44b);
        return false;
    }
    SetMenuItemState(IDX(m_activeTab), MENUITEM_SELECTED);
    return true;
}

RVA(0x00104dd0, 0x6b)
b32 CGruntzStatusBar::AddStatusBarSprite() {
    if (m_collapsedSprite != NULL) {
        return false;
    }
    tagSIZE screenSize = g_pGruntzMgr->m_modeSize;
    CLAMP_UPPER_INPLACE(m_collapsedSpriteX, screenSize.cx - 0x22);
    if (m_collapsedSpriteY > screenSize.cy - 9) {
        m_collapsedSpriteY = screenSize.cy - 0x22;
    }
    m_collapsedSprite = m_world->GetDynamicMgr()->CreateSprite(
        0,
        m_collapsedSpriteX,
        m_collapsedSpriteY,
        SORTKEY_OVERLAY,
        "StatusBarSprite",
        IDX(WWD_GAME_OBJECT_FLAG_NO_HIT)
    );
    return m_collapsedSprite != NULL;
}

RVA(0x00104e60, 0xed)
b32 CGruntzStatusBar::AddSideTab(i32 unitIndex, i32 sampleMode) {
    if (m_sideTabModes[unitIndex] == sampleMode) {
        return true;
    }

    if (g_pGruntzMgr->GetGruntMgr()->UnitAt(g_curPlayer, unitIndex) == NULL) {
        return false;
    }

    CSBI_SideTab* sideTab = m_sideTabs[unitIndex];
    if (sideTab != NULL) {
        sideTab->m_sampleMode = static_cast<StatusSampleMode>(sampleMode);
        sideTab->SetEnabled(true);
        if (m_activeTab == TAB_STATZ) {
            m_statzTabArrows[unitIndex]->SetOut(m_position, true);
            g_pGruntzMgr->World()->GetSoundMgr()->PlaySound("GAME_STATZTABTOGGLE");
        }
    }
    m_sideTabModes[unitIndex] = static_cast<StatusSampleMode>(sampleMode);
    return true;
}

RVA(0x00104f90, 0xa8)
b32 CGruntzStatusBar::HideSideTab(i32 unitIndex) {
    CSBI_SideTab* sideTab = m_sideTabs[unitIndex];
    if (sideTab != NULL) {
        sideTab->m_sampleMode = STATUS_SAMPLE_NONE;
        sideTab->SetEnabled(false);
        if (m_activeTab == TAB_STATZ) {
            m_statzTabArrows[unitIndex]->SetIn(m_position, true);
            g_pGruntzMgr->World()->GetSoundMgr()->PlaySound("GAME_STATZTABTOGGLE");
        }
    }
    m_sideTabModes[unitIndex] = STATUS_SAMPLE_NONE;
    return true;
}

RVA(0x00105070, 0x10e)
b32 CGruntzStatusBar::AddAllSideTabs() {
    for (i32 i = 0; i < TM_UNITS_PER_PLAYER; i++) {
        CRect tabRect;
        if (m_position == STATUSBAR_DOCK_RIGHT) {
            tabRect.left = m_barRect.left - 0x1c;
            tabRect.right = m_barRect.left;
        } else {
            tabRect.left = m_barRect.right;
            tabRect.right = m_barRect.right + 0x1c;
        }
        tabRect.top = 0xc8 + i * 0x12;
        tabRect.bottom = 0xd9 + i * 0x12;
        CSBI_SideTab* sideTab = new CSBI_SideTab;
        if (sideTab->Init(
                this,
                g_pGruntzMgr->World(),
                IDX(SBICMD_SIDE_TAB_FIRST) + i,
                TAB_CONTROLS,
                tabRect,
                "GAME_STATUSBAR_TABZ_STATZTAB_TABONLEFT",
                g_curPlayer,
                i,
                m_sideTabModes[i],
                m_position == STATUSBAR_DOCK_RIGHT
            )
            == false) {
            delete sideTab;
            return false;
        }
        AddTabItem(TAB_CONTROLS, sideTab);
        m_sideTabs[i] = sideTab;
    }
    return true;
}

RVA_COMPGEN(0x001051d0, 0x1e, ??_GCSBI_SideTab@@UAEPAXI@Z)

RVA(0x00105280, 0x61)
i32 CGruntzStatusBar::HitTestSideTabs(i32 screenX, i32 screenY) {
    if (m_gameplayControlsDisabled == false) {
        for (i32 unitIndex = 0; unitIndex < TM_UNITS_PER_PLAYER; unitIndex++) {
            if (m_sideTabs[unitIndex] && m_sideTabs[unitIndex]->IsEnabled()) {
                CSBI_SideTab* sideTab = m_sideTabs[unitIndex];
                b32 containsPoint =
                    sideTab->IsEnabled() ? sideTab->ContainsPoint(screenX, screenY) : false;
                if (containsPoint) {
                    return unitIndex;
                }
            }
        }
    }
    return -1;
}

RVA(0x00105310, 0x11a)
void CGruntzStatusBar::UpdateOvens() {
    for (i32 i = 0; i < GRUNT_OVEN_COUNT; i++) {
        if (m_gruntOvenSlots[i].m_state == GRUNT_OVEN_COOKING) {
            i32 frameIndex = m_gruntOvenSlots[i].m_cookingClock.Elapsed()
                                 / g_ButeMgr.GetDword("StatusBar", "GruntOvenDelay", 200)
                             + 1;
            if (frameIndex >= GRUNT_OVEN_FRAME_READY) {
                m_gruntOvenSlots[i].m_state = GRUNT_OVEN_READY;
                frameIndex = GRUNT_OVEN_FRAME_READY;
                g_pGruntzMgr->World()->GetSoundMgr()->PlaySound("GAME_COOKINGCOMPLETE");
            }
            if (frameIndex != m_gruntOvenSlots[i].m_frameIndex) {
                m_gruntOvenSlots[i].m_frameIndex = frameIndex;
                if (m_gruntOvenImages[i]) {
                    m_gruntOvenImages[i]->SetFrameIndex(frameIndex);
                }
            }
        }
    }
}

RVA(0x00105480, 0x7d)
void CGruntzStatusBar::UpdateWell() {
    b32 changed = false;
    if (m_gruntWellLevel < m_gruntWellTargetLevel) {
        m_gruntWellLevel++;
        changed = true;
    } else if (m_gruntWellLevel > m_gruntWellTargetLevel) {
        m_gruntWellLevel--;
        changed = true;
    }
    if (m_gruntWellLevel == GRUNT_WELL_FULL) {
        if (StartNextOven()) {
            changed = true;
            ForceWellGooLevel(GRUNT_WELL_EMPTY);
        }
    }
    if (changed) {
        if (m_gruntWellGoo && m_gruntWellBackground) {
            m_gruntWellBackground->RedrawItem();
            i32 fill = m_gruntWellLevel;
            CSBI_WellGoo* wellGoo = m_gruntWellGoo;
            wellGoo->m_fillPercent = fill;
            wellGoo->RedrawItem();
        }
    }
}

RVA(0x00105520, 0x21)
void CGruntzStatusBar::ResetOvens() {
    for (i32 i = 0; i < GRUNT_OVEN_COUNT; i++) {
        ResetOven(i);
    }
    m_selectedGruntOvenSlot = GRUNT_OVEN_NONE;
}

RVA(0x00105560, 0x33)
void CGruntzStatusBar::ResetOven(i32 idx) {
    m_gruntOvenSlots[idx].m_state = GRUNT_OVEN_EMPTY;
    m_gruntOvenSlots[idx].m_frameIndex = GRUNT_OVEN_FRAME_EMPTY;
    if (m_gruntOvenImages[idx]) {
        m_gruntOvenImages[idx]->SetFrameIndex(GRUNT_OVEN_FRAME_EMPTY);
    }
}

RVA(0x001055b0, 0x109)
b32 CGruntzStatusBar::StartOven(i32 idx) {
    GruntOvenSlot* oven = &m_gruntOvenSlots[idx];
    if (oven->m_state != GRUNT_OVEN_EMPTY) {
        return false;
    }
    if (g_pGruntzMgr->GetGameMode() == GAMEMODE_QUESTZ && m_layoutLocked == false) {
        if (m_position == STATUSBAR_HIDDEN) {
            Restore();
        }
        if (m_activeTab != TAB_GRUNTZ) {
            SetMenuItemState(SBICMD_TAB_GRUNTZ, MENUITEM_SELECTED);
        }
        Redraw();
    }
    oven->m_state = GRUNT_OVEN_COOKING;

    m_gruntOvenSlots[idx].m_cookingClock.Start(INT_MAX);
    PLAY_TAB_SOUND(TAB_GRUNTZ, "GAME_GOOCOOKING1");
    return true;
}

RVA(0x00105710, 0x23)
b32 CGruntzStatusBar::StartNextOven() {
    for (i32 i = 0; i < GRUNT_OVEN_COUNT; i++) {
        if (StartOven(i)) {
            return true;
        }
    }
    return false;
}

RVA(0x00105750, 0x1f)
void CGruntzStatusBar::AddWellGoo(i32 delta) {
    // Retail bug: the goo is added to the level the well shows now and not to the one it is rising
    // to, so what is still flowing in is lost. It should start from m_gruntWellTargetLevel.
    i32 level = m_gruntWellLevel + delta;
    level = min(level, GRUNT_WELL_FULL);
    m_gruntWellTargetLevel = level;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00105780, 0x1f)
void CGruntzStatusBar::SubtractWellGoo(i32 delta) {
    m_gruntWellTargetLevel = max(m_gruntWellLevel - delta, GRUNT_WELL_EMPTY);
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x001057b0, 0xd)
void CGruntzStatusBar::SetWellGooLevel(i32 value) {
    m_gruntWellTargetLevel = value;
}

RVA(0x001057d0, 0x13)
void CGruntzStatusBar::ForceWellGooLevel(i32 value) {
    m_gruntWellTargetLevel = value;
    m_gruntWellLevel = value;
}

RVA(0x00105800, 0x9e)
b32 CGruntzStatusBar::SelectUnitAndCenterCamera(i32 unitIndex, b32 trackUnit) {
    i32 playerIndex = g_curPlayer;
    if (g_pGruntzMgr->GetGruntMgr()->SelectGrunt(playerIndex, unitIndex, 0, 0)) {
        CGrunt* grunt = g_pGruntzMgr->GetGruntMgr()->UnitAt(playerIndex, unitIndex);
        if (grunt != NULL) {
            (static_cast<CPlay*>(g_pGruntzMgr->GetCurrentState()))
                ->SetViewCenter(
                    grunt->GetSpriteObject()->m_screenX,
                    grunt->GetSpriteObject()->m_screenY
                );
            if (trackUnit) {
                CGruntMgr* triggerMgr = g_pGruntzMgr->GetGruntMgr();
                if (triggerMgr->IsGruntSelected(playerIndex, unitIndex)) {
                    triggerMgr->SetCameraTarget(playerIndex, unitIndex);
                }
            }
            return true;
        }
    }
    return false;
}

RVA(0x001058d0, 0x34)
void CGruntzStatusBar::UpdateStatusSystems() {
    UpdateOvens();
    UpdateWell();
    UpdateConveyorBelts();
    UpdateGruntMachine();
    UpdateNextItem();
    UpdateFallingItem();
    UpdateDestructButton();
}

RVA(0x00105920, 0x47)
void CGruntzStatusBar::Reset() {
    ResetOvens();
    m_gruntWellTargetLevel = GRUNT_WELL_EMPTY;
    m_gruntWellLevel = GRUNT_WELL_EMPTY;
    ResetConveyorBelts();
    ResetGruntMachine();
    ResetResourceChipz();
    m_destructButtonFrame = DESTRUCT_FRAME_IDLE;
    m_destructWarningState = DESTRUCT_WARNING_INACTIVE;
}

RVA(0x00105990, 0x3b4)
void CGruntzStatusBar::UpdateConveyorBelts() {
    for (i32 i = 0; i < RESOURCE_CATEGORY_COUNT; i++) {
        switch (m_conveyorBelts[i].m_state) {
            case BELT_RUNNING:
                if (++m_conveyorBelts[i].m_frameIndex > BELT_RUNNING_LAST) {
                    m_conveyorBelts[i].m_frameIndex = BELT_RUNNING_FIRST;
                }
                break;
            case BELT_DROPPING:
                if (m_conveyorBelts[i].m_clock.Expired()) {
                    if (++m_conveyorBelts[i].m_frameIndex >= BELT_DROP_LAST) {
                        m_conveyorBelts[i].m_frameIndex = BELT_DROP_LAST;
                        m_conveyorBelts[i].m_state = IDX(BELT_DROPPED);
                        m_conveyorBelts[i].m_clock.Start(
                            g_ButeMgr.GetDword("StatusBar", "ConveyorBeltHoldDelay", 500)
                        );
                        SetFallingItem(
                            IDX(m_nextItem),
                            m_nextItemRect.left + 0xc,
                            m_nextItemRect.top + 0xc
                        );
                        SetNextItem();
                    }
                }
                break;
            case BELT_BACKING_UP:
                if (m_conveyorBelts[i].m_clock.Expired()) {
                    if (--m_conveyorBelts[i].m_frameIndex < BELT_DROP_FIRST) {
                        m_conveyorBelts[i].m_state = IDX(BELT_STOPPED);
                        m_conveyorBelts[i].m_frameIndex = BELT_RUNNING_FIRST;
                    }
                }
                break;
            case BELT_RETRACTING:
                if (m_conveyorBelts[i].m_clock.Expired()) {
                    if (++m_conveyorBelts[i].m_frameIndex >= BELT_RETRACT_LAST) {
                        m_conveyorBelts[i].m_frameIndex = BELT_RETRACT_LAST;
                        m_conveyorBelts[i].m_state = IDX(BELT_RETRACTED);
                        m_conveyorBelts[i].m_clock.Start(
                            g_ButeMgr.GetDword("StatusBar", "ConveyorBeltHoldInDelay", 500)
                        );
                        m_nextItemState = NEXT_ITEM_DROPPING;
                        m_nextItemClock.Start(
                            g_ButeMgr.GetDword("StatusBar", "FallingItemDelay", 50)
                        );
                    }
                }
                break;
            case BELT_RETURNING:
                if (m_conveyorBelts[i].m_clock.Expired()) {
                    if (--m_conveyorBelts[i].m_frameIndex < BELT_RETRACT_FIRST) {
                        m_conveyorBelts[i].m_state = IDX(BELT_STOPPED);
                        m_conveyorBelts[i].m_frameIndex = BELT_RUNNING_FIRST;
                    }
                }
                break;
            case BELT_RETRACTED:
                if (m_conveyorBelts[i].m_clock.Expired()) {
                    PLAY_TAB_SOUND(TAB_RESOURCE, "GAME_REZBELTRETURN");
                    m_conveyorBelts[i].m_state = IDX(BELT_RETURNING);
                }
                break;
            case BELT_DROPPED:
                if (m_conveyorBelts[i].m_clock.Expired()) {
                    PLAY_TAB_SOUND(TAB_RESOURCE, "GAME_REZBELTBACKUP");
                    m_conveyorBelts[i].m_state = IDX(BELT_BACKING_UP);
                }
                break;
        }
        if (m_conveyorBeltImages[i]) {
            m_conveyorBeltImages[i]->SetFrameIndex(m_conveyorBelts[i].m_frameIndex);
        }
    }
}

RVA(0x00105e40, 0x63c)
void CGruntzStatusBar::UpdateGruntMachine() {
    switch (m_rightMachine.m_state) {
        case MACHINE_RIGHT_RUNNING:
            if (m_rightMachine.m_clock.Expired()) {
                if (++m_rightMachine.m_frameIndex > RIGHT_MACHINE_RUNNING_LAST) {
                    SetRightMachine(
                        RIGHT_MACHINE_RUNNING_FIRST,
                        MACHINE_RIGHT_RUNNING,
                        g_ButeMgr.GetDword("StatusBar", "RightMachineRunningDelay", 125)
                    );
                } else {
                    m_rightMachine.m_clock.Start(
                        g_ButeMgr.GetDword("StatusBar", "RightMachineRunningDelay", 125)
                    );
                }
            }
            break;
        case MACHINE_RIGHT_SPEWING:
            if (m_rightMachine.m_clock.Expired()) {
                if (++m_rightMachine.m_frameIndex > RIGHT_MACHINE_SPEWING_LAST) {
                    SetRightMachine(RIGHT_MACHINE_RUNNING_FIRST, MACHINE_STOPPED, INT_MAX);
                } else {
                    m_rightMachine.m_clock.Start(
                        g_ButeMgr.GetDword("StatusBar", "RightMachineSpewingDelay", 125)
                    );
                }
            }
            break;
    }

    switch (m_leftMachine.m_state) {
        case MACHINE_SNOOZING:
            if (m_leftMachine.m_clock.Expired()) {
                if (++m_leftMachine.m_frameIndex > LEFT_MACHINE_SNOOZING_LAST) {
                    SetLeftMachine(
                        LEFT_MACHINE_SNOOZING_FIRST,
                        MACHINE_SNOOZING,
                        g_ButeMgr.GetDword("StatusBar", "LeftMachineSnoozingDelay", 100)
                    );
                } else {
                    m_leftMachine.m_clock.Start(
                        g_ButeMgr.GetDword("StatusBar", "LeftMachineSnoozingDelay", 100)
                    );
                }
            }
            break;
        case MACHINE_WAKING:
            if (m_leftMachine.m_clock.Expired()) {
                if (++m_leftMachine.m_frameIndex > LEFT_MACHINE_WAKING_LAST) {
                    SetLeftMachine(
                        LEFT_MACHINE_WHEEL_FIRST,
                        MACHINE_TURNING_WHEEL,
                        g_ButeMgr.GetDword("StatusBar", "LeftMachineTurningWheelDelay", 100)
                    );
                    SetRightMachine(
                        RIGHT_MACHINE_RUNNING_FIRST,
                        MACHINE_RIGHT_RUNNING,
                        g_ButeMgr.GetDword("StatusBar", "RightMachineRunningDelay", 125)
                    );
                    for (i32 i = 0; i < RESOURCE_CATEGORY_COUNT; i++) {
                        m_conveyorBelts[i].m_state = IDX(BELT_RUNNING);
                        m_conveyorBelts[i].m_frameIndex = BELT_RUNNING_FIRST;
                    }
                    m_nextItemState = NEXT_ITEM_ENTERING;
                    m_nextItemClock.Start(g_ButeMgr.GetDword("StatusBar", "NextItemDelay", 100));
                    PLAY_TAB_SOUND(TAB_RESOURCE, "GAME_REZMACHINE");
                } else {
                    m_leftMachine.m_clock.Start(
                        g_ButeMgr.GetDword("StatusBar", "LeftMachineWakingDelay", 100)
                    );
                }
            }
            break;
        case MACHINE_TURNING_WHEEL:
            if (m_leftMachine.m_clock.Expired()) {
                if (++m_leftMachine.m_frameIndex > LEFT_MACHINE_WHEEL_LAST) {
                    SetLeftMachine(
                        LEFT_MACHINE_WHEEL_FIRST,
                        MACHINE_TURNING_WHEEL,
                        g_ButeMgr.GetDword("StatusBar", "LeftMachineTurningWheelDelay", 100)
                    );
                } else {
                    m_leftMachine.m_clock.Start(
                        g_ButeMgr.GetDword("StatusBar", "LeftMachineTurningWheelDelay", 100)
                    );
                }
            }
            break;
        case MACHINE_LEVER:
            if (m_leftMachine.m_clock.Expired()) {
                if (++m_leftMachine.m_frameIndex == LEFT_MACHINE_LEVER_RELEASE) {
                    b32 found = false;
                    i32 row = RESOURCE_ROW_COUNT - 1;
                    i32 category = GetResourceCategory(IDX(m_nextItem));
                    while (!found && row >= 0) {
                        if (m_resourceChips[category][row].m_state == RESOURCE_CHIP_EMPTY) {
                            found = true;
                        } else {
                            row--;
                        }
                    }
                    if (found) {
                        m_conveyorBelts[category].m_state = IDX(BELT_RETRACTING);
                        m_conveyorBelts[category].m_frameIndex = BELT_RETRACT_FIRST;
                        PLAY_TAB_SOUND(TAB_RESOURCE, "GAME_REZBELTRETRACT");
                    } else {
                        m_conveyorBelts[category].m_state = IDX(BELT_DROPPING);
                        m_conveyorBelts[category].m_frameIndex = BELT_DROP_FIRST;
                        PLAY_TAB_SOUND(TAB_RESOURCE, "GAME_REZBELTDROP");
                    }
                    m_conveyorBelts[category].m_clock.Start(
                        g_ButeMgr.GetDword("StatusBar", "ConveyorBeltDelay", 100)
                    );
                }
                if (m_leftMachine.m_frameIndex > LEFT_MACHINE_LEVER_LAST) {
                    SetLeftMachine(
                        LEFT_MACHINE_SNOOZING_FIRST,
                        MACHINE_SNOOZING,
                        g_ButeMgr.GetDword("StatusBar", "LeftMachineSnoozingDelay", 100)
                    );
                } else {
                    m_leftMachine.m_clock.Start(
                        g_ButeMgr.GetDword("StatusBar", "LeftMachineLeverDelay", 100)
                    );
                }
            }
            break;
    }

    if (m_gruntMachine) {
        m_gruntMachine->SetFrames(m_leftMachine.m_frameIndex, m_rightMachine.m_frameIndex);
    }
}

RVA(0x00106610, 0x3b)
void CGruntzStatusBar::ResetConveyorBelts() {
    for (i32 i = 0; i < RESOURCE_CATEGORY_COUNT; i++) {
        m_conveyorBelts[i].m_state = IDX(BELT_STOPPED);
        m_conveyorBelts[i].m_frameIndex = BELT_RUNNING_FIRST;
        if (m_conveyorBeltImages[i]) {
            m_conveyorBeltImages[i]->SetFrameIndex(SBI_DEFAULT);
        }
    }
}

RVA(0x00106660, 0x68)
void CGruntzStatusBar::ResetGruntMachine() {
    SetLeftMachine(
        LEFT_MACHINE_SNOOZING_FIRST,
        MACHINE_SNOOZING,
        g_ButeMgr.GetDword("StatusBar", "LeftMachineSnoozingDelay", 100)
    );
    SetRightMachine(RIGHT_MACHINE_RUNNING_FIRST, MACHINE_STOPPED, INT_MAX);
    if (m_gruntMachine) {
        m_gruntMachine->SetFrames(m_leftMachine.m_frameIndex, m_rightMachine.m_frameIndex);
    }
    m_gruntMachineRunning = false;
    m_pendingItemCount = 0;
}

RVA(0x001066f0, 0x3b)
void CGruntzStatusBar::SetLeftMachine(i32 frameIndex, i32 state, unsigned long frameDelayMs) {
    m_leftMachine.m_frameIndex = frameIndex;
    m_leftMachine.m_state = static_cast<GruntMachineState>(state);
    m_leftMachine.m_clock.Start(frameDelayMs);
}

RVA(0x00106740, 0x3b)
void CGruntzStatusBar::SetRightMachine(i32 frameIndex, i32 state, unsigned long frameDelayMs) {
    m_rightMachine.m_frameIndex = frameIndex;
    m_rightMachine.m_state = static_cast<GruntMachineState>(state);
    m_rightMachine.m_clock.Start(frameDelayMs);
}

RVA(0x00106790, 0x62)
void CGruntzStatusBar::FinishGruntPlacement(b32 placed) {
    if (placed) {
        ResetOven(m_selectedGruntOvenSlot);
        m_selectedGruntOvenSlot = GRUNT_OVEN_NONE;
    } else {
        m_gruntOvenSlots[m_selectedGruntOvenSlot].m_frameIndex = GRUNT_OVEN_FRAME_READY;
        if (m_gruntOvenImages[m_selectedGruntOvenSlot]) {
            m_gruntOvenImages[m_selectedGruntOvenSlot]->SetFrameIndex(
                m_gruntOvenSlots[m_selectedGruntOvenSlot].m_frameIndex
            );
        }
        m_selectedGruntOvenSlot = GRUNT_OVEN_NONE;
    }
}

RVA(0x00106820, 0xa8)
void CGruntzStatusBar::FinishResourcePlacement(b32 consumed, i32 pickup) {
    if (m_selectedResourceRow == RESOURCE_ROW_NONE) {
        return;
    }
    i32 category = GetResourceCategory(pickup);
    if (consumed) {
        ResetResourceChip(category, IDX(m_selectedResourceRow));
        for (i32 row = IDX(m_selectedResourceRow) - 1; row >= 0; row--) {
            if (m_resourceChips[category][row].m_state == RESOURCE_CHIP_STORED) {
                m_resourceChips[category][row + 1].m_state = RESOURCE_CHIP_STORED;
                m_resourceChips[category][row + 1].m_frameIndex =
                    m_resourceChips[category][row].m_frameIndex;
                m_resourceChips[category][row].m_state = RESOURCE_CHIP_EMPTY;
                m_resourceChips[category][row].m_frameIndex = IDX(PICKUP_NONE);
            }
        }
    } else {
        m_resourceChips[category][IDX(m_selectedResourceRow)].m_frameIndex = pickup;
    }
    RefreshResourceImages();
    m_selectedResourceRow = RESOURCE_ROW_NONE;
}

RVA(0x00106900, 0x8d)
void CGruntzStatusBar::ResetResourceChipz() {
    for (i32 i = 0; i < RESOURCE_ROW_COUNT; i++) {
        ResetResourceChip(RESOURCE_TOOLZ, i);
        ResetResourceChip(RESOURCE_TOYZ, i);
        ResetResourceChip(RESOURCE_BRICKZ, i);
    }
    m_nextItemState = NEXT_ITEM_IDLE;
    m_nextItem = PICKUP_NONE;
    m_fallingItemState = FALLING_ITEM_INACTIVE;
    m_fallingItem = PICKUP_NONE;
    SetRect(&m_fallingItemRect, 0, 0, 1, 1);
    SetRect(&m_nextItemRect, 0x49, 0xd7, 0x61, 0xef);
    m_selectedResourceRow = RESOURCE_ROW_NONE;
}

RVA(0x001069c0, 0x2e)
void CGruntzStatusBar::ResetResourceChip(i32 category, i32 row) {
    m_resourceChips[category][row].m_state = RESOURCE_CHIP_EMPTY;
    m_resourceChips[category][row].m_frameIndex = IDX(PICKUP_NONE);
    RefreshResourceImages();
}

RVA(0x00106a00, 0xbf)
void CGruntzStatusBar::RefreshResourceImages() {
    if (m_resourceMainBackground) {
        m_resourceMainBackground->RedrawItem();
    }
    if (m_resourceUpperBackground) {
        m_resourceUpperBackground->RedrawItem();
    }
    if (m_resourceWindowBackground) {
        m_resourceWindowBackground->RedrawItem();
    }
    if (m_nextItemImage && m_nextItem != PICKUP_NONE) {
        m_nextItemImage->SetFrameIndex(IDX(m_nextItem));
    }

    for (i32 row = 0; row < RESOURCE_ROW_COUNT; row++) {
        if (m_resourceChipImages[RESOURCE_TOOLZ][row]) {
            m_resourceChipImages[RESOURCE_TOOLZ][row]->SetFrameIndex(
                m_resourceChips[RESOURCE_TOOLZ][row].m_frameIndex
            );
        }
        if (m_resourceChipImages[RESOURCE_TOYZ][row]) {
            m_resourceChipImages[RESOURCE_TOYZ][row]->SetFrameIndex(
                m_resourceChips[RESOURCE_TOYZ][row].m_frameIndex
            );
        }
        if (m_resourceChipImages[RESOURCE_BRICKZ][row]) {
            m_resourceChipImages[RESOURCE_BRICKZ][row]->SetFrameIndex(
                m_resourceChips[RESOURCE_BRICKZ][row].m_frameIndex
            );
        }
    }

    if (m_resourceMachineFramework) {
        m_resourceMachineFramework->RedrawItem();
    }
    if (m_fallingItemImage) {
        m_fallingItemImage->SetFrameIndex(IDX(m_fallingItem));
    }
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00106af0, 0x37)
b32 CGruntzStatusBar::AddResourceChip(i32 pickup, i32 row) {
    i32 category = GetResourceCategory(pickup);
    return AddResourceChip(category, pickup, row);
}

RVA(0x00106b40, 0x44)
b32 CGruntzStatusBar::AddResourceChip(i32 category, i32 pickup, i32 row) {
    if (m_resourceChips[category][row].m_state != RESOURCE_CHIP_EMPTY) {
        return false;
    }
    m_resourceChips[category][row].m_frameIndex = pickup;
    m_resourceChips[category][row].m_state = RESOURCE_CHIP_STORED;
    RefreshResourceImages();
    return true;
}

RVA(0x00106bb0, 0x7d8)
void CGruntzStatusBar::UpdateNextItem() {
    b32 redraw = false;
    b32 moved = false;
    switch (m_nextItemState) {
        case NEXT_ITEM_ENTERING:
            if (m_nextItemClock.Expired()) {
                OFFSET_RECT_X_EDGES(
                    m_nextItemRect,
                    g_ButeMgr.GetInt("StatusBar", "NextItemSpeed", 2),
                    g_ButeMgr.GetInt("StatusBar", "NextItemSpeed", 2)
                );
                moved = true;
                m_nextItemClock.Start(g_ButeMgr.GetDword("StatusBar", "NextItemDelay", 100));
            }
            if (m_nextItemRect.left >= 0x6d) {
                m_nextItemRect.left = 0x6d;
                m_nextItemRect.right = 0x84;
                moved = true;
                m_nextItemState = NEXT_ITEM_IN_MACHINE;
                m_nextItemClock.Start(
                    g_ButeMgr.GetDword("StatusBar", "NextItemInMachineTime", 2000)
                );
            }
            redraw = true;
            break;
        case NEXT_ITEM_IN_MACHINE:
            if (m_nextItemClock.Expired()) {
                SetRightMachine(
                    RIGHT_MACHINE_SPEWING_FIRST,
                    MACHINE_RIGHT_SPEWING,
                    g_ButeMgr.GetDword("StatusBar", "RightMachineSpewingDelay", 125)
                );
                m_nextItemState = NEXT_ITEM_WAITING;
                m_nextItemClock.Start(g_ButeMgr.GetDword("StatusBar", "NextItemWaitTime", 500));
            }
            break;
        case NEXT_ITEM_WAITING:
            if (m_nextItemClock.Expired()) {
                m_nextItemState = NEXT_ITEM_FALLING;
                PLAY_TAB_SOUND(TAB_RESOURCE, "GAME_CHIPFALLOUT");
                m_nextItemClock.Start(g_ButeMgr.GetDword("StatusBar", "FallingItemDelay", 50));
            }
            break;
        case NEXT_ITEM_FALLING:
            if (m_nextItemClock.Expired()) {
                OFFSET_RECT_Y_EDGES(
                    m_nextItemRect,
                    g_ButeMgr.GetInt("StatusBar", "FallingItemSpeed", 2),
                    g_ButeMgr.GetInt("StatusBar", "FallingItemSpeed", 2)
                );
                moved = true;
                m_nextItemClock.Start(g_ButeMgr.GetDword("StatusBar", "FallingItemDelay", 50));
            }
            if (m_nextItemRect.bottom >= 0x11c) {
                m_nextItemRect.bottom = 0x11c;
                m_nextItemRect.top = 0x104;
                moved = true;
                PLAY_TAB_SOUND(TAB_RESOURCE, "GAME_CHIPLAND");
                m_nextItemState = NEXT_ITEM_TRAVELLING;
                m_nextItemClock.Start(g_ButeMgr.GetDword("StatusBar", "NextItemDelay", 100));
                if (m_nextItem >= PICKUP_BRICKZ_FIRST) {
                    m_nextItemTargetX = 0x6d;
                } else if (m_nextItem >= PICKUP_TOYZ_FIRST) {
                    m_nextItemTargetX = 0x45;
                } else {
                    m_nextItemTargetX = 0x1d;
                }
            }
            redraw = true;
            break;
        case NEXT_ITEM_TRAVELLING:
            if (m_nextItemClock.Expired()) {
                OFFSET_RECT_X_EDGES(
                    m_nextItemRect,
                    -g_ButeMgr.GetInt("StatusBar", "NextItemSpeed", 2),
                    -g_ButeMgr.GetInt("StatusBar", "NextItemSpeed", 2)
                );
                moved = true;
                m_nextItemClock.Start(g_ButeMgr.GetDword("StatusBar", "NextItemDelay", 100));
            }
            if (m_nextItemRect.left <= m_nextItemTargetX) {
                m_nextItemRect.left = m_nextItemTargetX;
                m_nextItemRect.right = m_nextItemTargetX + 0x17;
                moved = true;
                ResetConveyorBelts();
                SetLeftMachine(
                    LEFT_MACHINE_LEVER_FIRST,
                    MACHINE_LEVER,
                    g_ButeMgr.GetDword("StatusBar", "LeftMachineLeverDelay", 100)
                );
                m_nextItemState = NEXT_ITEM_IDLE;
            }
            redraw = true;
            break;
        case NEXT_ITEM_DROPPING: {
            if (m_nextItemClock.Expired()) {
                // Retail bug: the second key has a stray parenthesis and is never found, so the
                // lower edge, which decides when the chip has landed, falls 2 pixels at every
                // speed.
                OFFSET_RECT_Y_EDGES(
                    m_nextItemRect,
                    g_ButeMgr.GetInt("StatusBar", "FallingItemSpeed", 2),
                    g_ButeMgr.GetInt("StatusBar", "(FallingItemSpeed", 2)
                );
                moved = true;
                m_nextItemClock.Start(g_ButeMgr.GetDword("StatusBar", "FallingItemDelay", 50));
            }
            i32 category = GetResourceCategory(IDX(m_nextItem));
            i32 row;
            for (row = RESOURCE_ROW_COUNT - 1; row >= 0; row--) {
                if (m_resourceChips[category][row].m_state != RESOURCE_CHIP_STORED) {
                    break;
                }
            }
            if (m_nextItemRect.top >= row * 0x20 + 0x13e) {
                PLAY_TAB_SOUND(TAB_RESOURCE, "GAME_CHIPLAND");
                AddResourceChip(category, IDX(m_nextItem), row);
                SetNextItem();
            }
            redraw = true;
            break;
        }
    }

    if (m_nextItemImage) {
        if (moved) {
            m_nextItemImage->SetRect(CRect(
                m_nextItemRect.left + m_barRect.left,
                m_nextItemRect.top + m_barRect.top,
                m_nextItemRect.right + m_barRect.left,
                m_nextItemRect.bottom + m_barRect.top
            ));
        }
        if (redraw) {
            RefreshResourceImages();
        }
    }
}

RVA(0x00107590, 0xc4)
b32 CGruntzStatusBar::SetFallingItem(i32 pickup, i32 barX, i32 barY) {
    m_fallingItem = static_cast<PickupType>(pickup);
    m_fallingItemState = FALLING_ITEM_DESCENDING;
    m_fallingItemClock.Start(g_ButeMgr.GetDword("StatusBar", "FallingItemDelay", 50));
    m_fallingItemRect.left = barX - 0xc;
    m_fallingItemRect.top = barY - 0xc;
    m_fallingItemRect.right = barX + 0xc;
    m_fallingItemRect.bottom = barY + 0xc;
    if (m_fallingItemImage) {
        m_fallingItemImage->SetRect(CRect(
            m_fallingItemRect.left + m_barRect.left,
            m_fallingItemRect.top + m_barRect.top,
            m_fallingItemRect.right + m_barRect.left,
            m_fallingItemRect.bottom + m_barRect.top
        ));
    }
    RefreshResourceImages();
    return true;
}

RVA(0x001076a0, 0x1f3)
void CGruntzStatusBar::UpdateFallingItem() {
    if (m_fallingItemState == FALLING_ITEM_INACTIVE) {
        return;
    }

    b32 redraw = false;
    if (m_fallingItemState == FALLING_ITEM_DESCENDING
        || m_fallingItemState == FALLING_ITEM_GRINDING) {
        u32 frameDelayMs = g_ButeMgr.GetDword("StatusBar", "FallingItemDelay", 50);
        i32 pixelsPerStep = g_ButeMgr.GetInt("StatusBar", "FallingItemSpeed", 4);

        if (m_fallingItemRect.top >= 0x1c7) {
            m_fallingItemState = FALLING_ITEM_INACTIVE;
            m_fallingItem = PICKUP_NONE;
        } else if (m_fallingItemRect.bottom >= 0x1bf) {
            if (m_fallingItemState != FALLING_ITEM_GRINDING) {
                PLAY_TAB_SOUND(TAB_RESOURCE, "GAME_REZGRINDING");
                m_fallingItemState = FALLING_ITEM_GRINDING;
            }
            frameDelayMs = g_ButeMgr.GetDword("StatusBar", "FallingItemShredderDelay", 100);
            pixelsPerStep = g_ButeMgr.GetInt("StatusBar", "FallingItemShredderSpeed", 2);
        }

        if (m_fallingItemClock.Expired()) {
            OFFSET_RECT_Y_EDGES(m_fallingItemRect, pixelsPerStep, pixelsPerStep);
            if (m_fallingItemImage) {
                m_fallingItemImage->SetRect(CRect(
                    m_fallingItemRect.left + m_barRect.left,
                    m_fallingItemRect.top + m_barRect.top,
                    m_fallingItemRect.right + m_barRect.left,
                    m_fallingItemRect.bottom + m_barRect.top
                ));
            }
            m_fallingItemClock.Start(frameDelayMs);
        }
        redraw = true;
    }

    if (m_fallingItemImage != NULL && redraw) {
        RefreshResourceImages();
    }
}

RVA(0x00107920, 0xb7)
b32 CGruntzStatusBar::ShredChip(i32 screenX, i32 screenY, i32 pickup) {
    if (m_selectedResourceRow == RESOURCE_ROW_NONE) {
        return false;
    }
    CStatusBarItem* conveyorItem = GetItemByPoint(screenX, screenY);
    if (conveyorItem == NULL) {
        return false;
    }
    SbiCommandId command = conveyorItem->GetCommandId();
    if (command != SBICMD_CONVEYOR_TOP && command != SBICMD_CONVEYOR_BOTTOM) {
        return false;
    }

    i32 clampedScreenX = screenX;
    RECT conveyorRect = conveyorItem->GetRect();
    i32 minScreenX = conveyorRect.left + 0x1b;
    i32 conveyorRight = conveyorRect.right;
    if (screenX < minScreenX) {
        clampedScreenX = minScreenX;
    } else if (screenX > conveyorRight - 0x1a) {
        clampedScreenX = conveyorRight - 0x1a;
    }
    i32 barX = clampedScreenX - m_barRect.left;
    i32 barY = 0x1b3 - m_barRect.top;
    SetFallingItem(pickup, barX, barY);
    FinishResourcePlacement(true, pickup);
    return true;
}

RVA(0x00107a10, 0x62)
b32 CGruntzStatusBar::StartGruntMachine() {
    if (m_gruntMachineRunning == false) {
        if (m_nextItem == PICKUP_NONE) {
            return false;
        }
        SetLeftMachine(
            LEFT_MACHINE_WAKING_FIRST,
            MACHINE_WAKING,
            g_ButeMgr.GetDword("StatusBar", "LeftMachineWakingDelay", 100)
        );
        m_gruntMachineRunning = true;
    } else {
        m_pendingItemCount++;
    }
    return true;
}

RVA(0x00107aa0, 0x23)
void CGruntzStatusBar::ToggleSideTab(i32 unitIndex) {
    if (m_sideTabModes[unitIndex] != STATUS_SAMPLE_NONE) {
        HideSideTab(unitIndex);
    } else {
        AddSideTab(unitIndex, STATUS_SAMPLE_HEALTH);
    }
}

RVA(0x00107ae0, 0x1aa)
void CGruntzStatusBar::ResetForLevel(i32) {
    UnPause();
    if (m_position == STATUSBAR_HIDDEN) {
        Restore();
    }
    if (m_activeTab != TAB_GAME) {
        RemoveSelectedTabItems();
        m_activeTab = TAB_GAME;
    }
    SetGameTabContent(GAME_TAB_MENU, true);
    memset(m_sideTabModes, 0, sizeof(m_sideTabModes));
    Reset();

    GameModeId mode = g_pGruntzMgr->GetGameMode();
    if (mode == GAMEMODE_MULTIPLAYER) {
        for (i32 i = 0; i < g_ButeMgr.GetInt("Multiplayer", "StartingGruntz", 0); i++) {
            m_gruntOvenSlots[i].m_frameIndex = GRUNT_OVEN_FRAME_READY;
            m_gruntOvenSlots[i].m_state = GRUNT_OVEN_READY;
        }
    } else if (mode == GAMEMODE_BATTLEZ) {
        for (i32 i = 0; i < g_ButeMgr.GetInt("Battlez", "StartingGruntz", 0); i++) {
            m_gruntOvenSlots[i].m_frameIndex = GRUNT_OVEN_FRAME_READY;
            m_gruntOvenSlots[i].m_state = GRUNT_OVEN_READY;
        }
    }

    ClearRewardQueue();
    m_unusedClock2.Clear();
    m_layoutLocked = false;
    SAFE_DELETE(m_warpStoneFly);
    RemoveDialog();
    m_observeAvailable = false;
    m_destructButtonLocked = false;
    RestoreAllItems();
}

RVA(0x00107d00, 0x591)
b32 CGruntzStatusBar::SetNextItem() {
    PickupType pickupType;
    if (g_pGruntzMgr->GetGameMode() == GAMEMODE_QUESTZ) {
        if (m_rewardQueue.GetSize() > 0) {
            CPoint* queuedReward = GetReward(0);
            pickupType = static_cast<PickupType>(queuedReward->x);
            g_coordPool.Push(queuedReward);
            m_rewardQueue.RemoveAt(0, 1);
        } else {
            pickupType = PICKUP_NONE;
            if (m_nextItemImage) {
                m_nextItemImage->SetFrameIndex(IDX(PICKUP_NONE));
            }
        }
    } else {
        i32 categoryRoll = g_pGruntzMgr->GetRandomNumber(1, m_categoryThresholds[2]);
        if (categoryRoll <= m_categoryThresholds[0]) {
            i32 toolRoll = g_pGruntzMgr->GetRandomNumber(1, m_toolThresholds[20]);
            if (toolRoll <= m_toolThresholds[0]) {
                pickupType = PICKUP_BOMB;
            } else if (toolRoll <= m_toolThresholds[1]) {
                pickupType = PICKUP_BOOMERANG;
            } else if (toolRoll <= m_toolThresholds[2]) {
                pickupType = PICKUP_BRICK;
            } else if (toolRoll <= m_toolThresholds[3]) {
                pickupType = PICKUP_CLUB;
            } else if (toolRoll <= m_toolThresholds[4]) {
                pickupType = PICKUP_GAUNTLETZ;
            } else if (toolRoll <= m_toolThresholds[5]) {
                pickupType = PICKUP_GLOVEZ;
            } else if (toolRoll <= m_toolThresholds[6]) {
                pickupType = PICKUP_GOOBER;
            } else if (toolRoll <= m_toolThresholds[7]) {
                pickupType = PICKUP_GRAVITYBOOTZ;
            } else if (toolRoll <= m_toolThresholds[8]) {
                pickupType = PICKUP_GUNHAT;
            } else if (toolRoll <= m_toolThresholds[9]) {
                pickupType = PICKUP_NERFGUN;
            } else if (toolRoll <= m_toolThresholds[10]) {
                pickupType = PICKUP_ROCK;
            } else if (toolRoll <= m_toolThresholds[11]) {
                pickupType = PICKUP_SHIELD;
            } else if (toolRoll <= m_toolThresholds[12]) {
                pickupType = PICKUP_SHOVEL;
            } else if (toolRoll <= m_toolThresholds[13]) {
                pickupType = PICKUP_SPRING;
            } else if (toolRoll <= m_toolThresholds[14]) {
                pickupType = PICKUP_SPY;
            } else if (toolRoll <= m_toolThresholds[15]) {
                pickupType = PICKUP_SWORD;
            } else if (toolRoll <= m_toolThresholds[16]) {
                pickupType = PICKUP_TIMEBOMB;
            } else if (toolRoll <= m_toolThresholds[17]) {
                pickupType = PICKUP_TOOB;
            } else if (toolRoll <= m_toolThresholds[18]) {
                pickupType = PICKUP_WAND;
            } else {
                pickupType = toolRoll > m_toolThresholds[19] ? PICKUP_WINGZ : PICKUP_WELDER;
            }
        } else if (categoryRoll <= m_categoryThresholds[1]) {
            i32 toyRoll = g_pGruntzMgr->GetRandomNumber(1, m_toyThresholds[9]);
            if (toyRoll <= m_toyThresholds[0]) {
                pickupType = PICKUP_BABYWALKER;
            } else if (toyRoll <= m_toyThresholds[1]) {
                pickupType = PICKUP_BEACHBALL;
            } else if (toyRoll <= m_toyThresholds[2]) {
                pickupType = PICKUP_BIGWHEEL;
            } else if (toyRoll <= m_toyThresholds[3]) {
                pickupType = PICKUP_GOKART;
            } else if (toyRoll <= m_toyThresholds[4]) {
                pickupType = PICKUP_JACKINTHEBOX;
            } else if (toyRoll <= m_toyThresholds[5]) {
                pickupType = PICKUP_JUMPROPE;
            } else if (toyRoll <= m_toyThresholds[6]) {
                pickupType = PICKUP_POGOSTICK;
            } else if (toyRoll <= m_toyThresholds[7]) {
                pickupType = PICKUP_SCROLL;
            } else {
                pickupType = toyRoll > m_toyThresholds[8] ? PICKUP_YOYO : PICKUP_SQUEAKTOY;
            }
        } else {
            i32 brickRoll = g_pGruntzMgr->GetRandomNumber(1, m_brickThresholds[3]);
            if (brickRoll <= m_brickThresholds[0]) {
                pickupType = PICKUP_REDBRICK;
            } else if (brickRoll <= m_brickThresholds[1]) {
                pickupType = PICKUP_BLUEBRICK;
            } else {
                pickupType =
                    brickRoll > m_brickThresholds[2] ? PICKUP_BLACKBRICK : PICKUP_GOLDBRICK;
            }
        }
        if (pickupType == PICKUP_WARPSTONE) {
            pickupType = PICKUP_GAUNTLETZ;
        }
    }
    m_nextItem = pickupType;
    m_nextItemState = NEXT_ITEM_IDLE;
    SetRect(&m_nextItemRect, 0x49, 0xd7, 0x61, 0xef);
    if (m_nextItemImage) {
        m_nextItemImage->SetRect(CRect(
            m_nextItemRect.left + m_barRect.left,
            m_nextItemRect.top + m_barRect.top,
            m_nextItemRect.right + m_barRect.left,
            m_nextItemRect.bottom + m_barRect.top
        ));
    }
    RefreshResourceImages();
    m_gruntMachineRunning = false;
    if (m_pendingItemCount > 0) {
        m_pendingItemCount--;
        StartGruntMachine();
    }
    return true;
}

RVA(0x00108410, 0x8e)
b32 CGruntzStatusBar::QueuePickupReward(i32 pickup, i32 score) {
    CPoint reward(pickup, score);
    CPoint* queuedReward = g_coordPool.PopCopy(reward);
    i32 rewardCount = m_rewardQueue.GetSize();
    for (i32 rewardIndex = 0; rewardIndex < rewardCount; rewardIndex++) {
        CPoint* existingReward = GetReward(rewardIndex);
        if (existingReward != NULL && score < existingReward->y) {
            m_rewardQueue.InsertAt(rewardIndex, queuedReward, 1);
            return true;
        }
    }
    m_rewardQueue.Add(queuedReward);
    return true;
}

RVA(0x001084d0, 0x96c)
b32 CGruntzStatusBar::Archive(CArchiver* ar, i32 mode, u32 typeId, long payload) {
    if (ar == NULL) {
        return false;
    }
    switch (mode) {
        case SERIAL_SAVE:
            if (Save(ar) == false) {
                return false;
            }
            break;
        case SERIAL_LOAD:
            if (Load(ar) == false) {
                return false;
            }
            break;
        case SERIAL_POSTLOAD:
            (static_cast<CPlay*>(g_pGruntzMgr->GetCurrentState()))->RestoreViewport();
            if (m_position == STATUSBAR_DOCK_RIGHT) {
                GoLeft();
                GoRight();
            }
            break;
    }

    if (m_warpStoneFly != NULL) {
        b32 hasWarpStone = true;
        if (mode == SERIAL_SAVE) {
            ar->Write(&hasWarpStone, sizeof(hasWarpStone));
        }
    } else {
        b32 hasWarpStone = false;
        if (mode == SERIAL_SAVE) {
            ar->Write(&hasWarpStone, sizeof(hasWarpStone));
        } else if (mode == SERIAL_LOAD) {
            ar->Read(&hasWarpStone, sizeof(hasWarpStone));
            if (hasWarpStone) {
                m_warpStoneFly = new CFlyingWarpStone;
                m_warpStoneFly->m_owner = this;
            }
        }
    }

    if (m_warpStoneFly != NULL) {
        if (m_warpStoneFly->Archive(ar, mode, typeId, payload) == false) {
            return false;
        }
    }

    m_nextItemClock.Archive(ar, mode, LOGIC_UNSET, 0);
    m_fallingItemClock.Archive(ar, mode, LOGIC_UNSET, 0);
    m_rightMachine.m_clock.Archive(ar, mode, LOGIC_UNSET, 0);
    m_leftMachine.m_clock.Archive(ar, mode, LOGIC_UNSET, 0);
    m_destructWarningClock.Archive(ar, mode, LOGIC_UNSET, 0);

    i32 i;
    i32 j;
    for (i = 0; i < GRUNT_OVEN_COUNT; i++) {
        m_gruntOvenSlots[i].m_cookingClock.Archive(ar, mode, LOGIC_UNSET, 0);
    }
    for (i = 0; i < RESOURCE_CATEGORY_COUNT; i++) {
        m_conveyorBelts[i].m_clock.Archive(ar, mode, LOGIC_UNSET, 0);
    }
    for (i = 0; i < RESOURCE_CATEGORY_COUNT; i++) {
        for (j = 0; j < RESOURCE_ROW_COUNT; j++) {
            m_resourceChips[i][j].m_clock.Archive(ar, mode, LOGIC_UNSET, 0);
        }
    }

    m_unusedClock1.Archive(ar, mode, LOGIC_UNSET, 0);
    m_unusedClock2.Archive(ar, mode, LOGIC_UNSET, 0);
    if (mode == SERIAL_LOAD && m_position != STATUSBAR_HIDDEN) {
        AddAllItems();
    }

    for (i = 0; i < TM_UNITS_PER_PLAYER; i++) {
        ARCHIVE_ITEM(m_sideTabs[i])
        ARCHIVE_ITEM(m_statzTabArrows[i])
    }
    for (i = 0; i < GRUNT_OVEN_COUNT; i++) {
        ARCHIVE_ITEM(m_gruntOvenImages[i])
    }
    for (i = 0; i < RESOURCE_CATEGORY_COUNT; i++) {
        ARCHIVE_ITEM(m_conveyorBeltImages[i])
    }
    for (i = 0; i < RESOURCE_CATEGORY_COUNT; i++) {
        for (j = 0; j < RESOURCE_ROW_COUNT; j++) {
            ARCHIVE_ITEM(m_resourceChipImages[i][j])
        }
    }
    for (i = 0; i < 4; i++) {
        ARCHIVE_ITEM(m_warlordHeads[i])
    }

    ARCHIVE_ITEM(m_statzTabButton)
    ARCHIVE_ITEM(m_resourceTabButton)
    ARCHIVE_ITEM(m_gruntzTabButton)
    ARCHIVE_ITEM(m_multiTabButton)
    ARCHIVE_ITEM(m_gameTabButton)
    ARCHIVE_ITEM(m_gameResumePauseButton)
    ARCHIVE_ITEM(m_gameLoadButton)
    ARCHIVE_ITEM(m_gameSaveButton)
    ARCHIVE_ITEM(m_gameSettingsButton)
    ARCHIVE_ITEM(m_gameHelpButton)
    ARCHIVE_ITEM(m_gameQuitButton)
    ARCHIVE_ITEM(m_gameQuitButton)
    ARCHIVE_ITEM(m_endPrimaryButton)
    ARCHIVE_ITEM(m_endSecondaryButton)
    ARCHIVE_ITEM(m_confirmYesButton)
    ARCHIVE_ITEM(m_confirmNoButton)
    ARCHIVE_ITEM(m_gruntWellBackground)
    ARCHIVE_ITEM(m_gruntWellGoo)
    ARCHIVE_ITEM(m_gruntMachine)
    ARCHIVE_ITEM(m_resourceMainBackground)
    ARCHIVE_ITEM(m_resourceMachineFramework)
    ARCHIVE_ITEM(m_resourceUpperBackground)
    ARCHIVE_ITEM(m_resourceWindowBackground)
    ARCHIVE_ITEM(m_nextItemImage)
    ARCHIVE_ITEM(m_fallingItemImage)
    ARCHIVE_ITEM(m_destructButtonImage)

    Redraw();
    return true;
}

RVA(0x001090a0, 0x38f)
b32 CGruntzStatusBar::Save(CArchiver* ar) {
    if (ar == NULL) {
        return false;
    }
    if (g_pGruntzMgr->World() == NULL) {
        return false;
    }

    ar->Write(&m_position, sizeof(m_position));
    ar->Write(&m_restorePosition, sizeof(m_restorePosition));

    g_syncCount++;

    {
        i32 objectId = 0;
        if (m_collapsedSprite) {
            objectId = m_collapsedSprite->GetObjectId();
        }
        ar->Write(&objectId, sizeof(objectId));
    }

    ar->Write(&m_barRect, sizeof(m_barRect));
    ar->Write(&m_redrawFrames, sizeof(m_redrawFrames));
    ar->Write(&m_collapsedSpriteX, sizeof(m_collapsedSpriteX));
    ar->Write(&m_collapsedSpriteY, sizeof(m_collapsedSpriteY));
    ar->Write(&m_gameTabContent, sizeof(m_gameTabContent));
    ar->Write(&m_multiplayerPlayerIndex, sizeof(m_multiplayerPlayerIndex));

    for (i32 i = 0; i < TM_UNITS_PER_PLAYER; i++) {
        ar->Write(&m_sideTabModes[i], sizeof(m_sideTabModes[i]));
    }

    ar->Write(&m_unusedSaved1, sizeof(m_unusedSaved1));
    ar->Write(&m_unusedSaved2, sizeof(m_unusedSaved2));
    ar->Write(&m_gameplayControlsDisabled, sizeof(m_gameplayControlsDisabled));
    ar->Write(&m_selectedGruntOvenSlot, sizeof(m_selectedGruntOvenSlot));
    ar->Write(&m_selectedResourceRow, sizeof(m_selectedResourceRow));
    ar->Write(&m_activeTab, sizeof(m_activeTab));
    ar->Write(&m_gruntWellLevel, sizeof(m_gruntWellLevel));
    ar->Write(&m_gruntWellTargetLevel, sizeof(m_gruntWellTargetLevel));
    ar->Write(&m_nextItemTargetX, sizeof(m_nextItemTargetX));
    ar->Write(&m_pendingItemCount, sizeof(m_pendingItemCount));
    ar->Write(&m_gruntMachineRunning, sizeof(m_gruntMachineRunning));
    ar->Write(&m_unusedOne, sizeof(m_unusedOne));
    ar->Write(&m_fallingItemRect, sizeof(m_fallingItemRect));
    ar->Write(&m_nextItemRect, sizeof(m_nextItemRect));
    ar->Write(&m_layoutLocked, sizeof(m_layoutLocked));
    ar->Write(&m_dialogActive, sizeof(m_dialogActive));
    ar->Write(&m_quitDialogActive, sizeof(m_quitDialogActive));
    ar->Write(&m_nextItemState, sizeof(m_nextItemState));
    ar->Write(&m_nextItem, sizeof(m_nextItem));
    ar->Write(&m_fallingItemState, sizeof(m_fallingItemState));
    ar->Write(&m_fallingItem, sizeof(m_fallingItem));
    ar->Write(&m_rightMachine.m_state, sizeof(m_rightMachine.m_state));
    ar->Write(&m_rightMachine.m_frameIndex, sizeof(m_rightMachine.m_frameIndex));
    ar->Write(&m_leftMachine.m_state, sizeof(m_leftMachine.m_state));
    ar->Write(&m_leftMachine.m_frameIndex, sizeof(m_leftMachine.m_frameIndex));
    ar->Write(&m_destructWarningState, sizeof(m_destructWarningState));
    ar->Write(&m_destructButtonFrame, sizeof(m_destructButtonFrame));
    ar->Write(&m_destructButtonLocked, sizeof(m_destructButtonLocked));
    ar->Write(&m_observeAvailable, sizeof(m_observeAvailable));

    for (i32 j = 0; j < GRUNT_OVEN_COUNT; j++) {
        ar->Write(&m_gruntOvenSlots[j].m_state, sizeof(m_gruntOvenSlots[j].m_state));
        ar->Write(&m_gruntOvenSlots[j].m_frameIndex, sizeof(m_gruntOvenSlots[j].m_frameIndex));
    }
    for (i32 k = 0; k < RESOURCE_CATEGORY_COUNT; k++) {
        ar->Write(&m_conveyorBelts[k].m_state, sizeof(m_conveyorBelts[k].m_state));
        ar->Write(&m_conveyorBelts[k].m_frameIndex, sizeof(m_conveyorBelts[k].m_frameIndex));
    }
    for (i32 m = 0; m < RESOURCE_CATEGORY_COUNT; m++) {
        for (i32 r = 0; r < RESOURCE_ROW_COUNT; r++) {
            ar->Write(&m_resourceChips[m][r].m_state, sizeof(m_resourceChips[m][r].m_state));
            ar->Write(
                &m_resourceChips[m][r].m_frameIndex,
                sizeof(m_resourceChips[m][r].m_frameIndex)
            );
        }
    }

    u32 rewardCount = m_rewardQueue.GetSize();
    ar->Write(&rewardCount, sizeof(rewardCount));
    for (u32 n = 0; n < rewardCount; n++) {
        ar->Write(GetReward(n), sizeof(CPoint));
    }
    return true;
}

RVA(0x00109520, 0x44c)
b32 CGruntzStatusBar::Load(CArchiver* ar) {
    if (ar == NULL) {
        return false;
    }
    CWap* dir = g_pGruntzMgr->World();
    if (dir == NULL) {
        return false;
    }
    m_destructWarningSound = NULL;
    RemoveAllItems(false);

    ar->Read(&m_position, sizeof(m_position));
    ar->Read(&m_restorePosition, sizeof(m_restorePosition));

    SERIAL_READ_OBJECT(m_collapsedSprite);

    ar->Read(&m_barRect, sizeof(m_barRect));
    ar->Read(&m_redrawFrames, sizeof(m_redrawFrames));
    ar->Read(&m_collapsedSpriteX, sizeof(m_collapsedSpriteX));
    ar->Read(&m_collapsedSpriteY, sizeof(m_collapsedSpriteY));
    ar->Read(&m_gameTabContent, sizeof(m_gameTabContent));
    ar->Read(&m_multiplayerPlayerIndex, sizeof(m_multiplayerPlayerIndex));

    for (i32 i = 0; i < TM_UNITS_PER_PLAYER; i++) {
        ar->Read(&m_sideTabModes[i], sizeof(m_sideTabModes[i]));
    }

    ar->Read(&m_unusedSaved1, sizeof(m_unusedSaved1));
    ar->Read(&m_unusedSaved2, sizeof(m_unusedSaved2));
    ar->Read(&m_gameplayControlsDisabled, sizeof(m_gameplayControlsDisabled));
    ar->Read(&m_selectedGruntOvenSlot, sizeof(m_selectedGruntOvenSlot));
    ar->Read(&m_selectedResourceRow, sizeof(m_selectedResourceRow));
    ar->Read(&m_activeTab, sizeof(m_activeTab));
    ar->Read(&m_gruntWellLevel, sizeof(m_gruntWellLevel));
    ar->Read(&m_gruntWellTargetLevel, sizeof(m_gruntWellTargetLevel));
    ar->Read(&m_nextItemTargetX, sizeof(m_nextItemTargetX));
    ar->Read(&m_pendingItemCount, sizeof(m_pendingItemCount));
    ar->Read(&m_gruntMachineRunning, sizeof(m_gruntMachineRunning));
    ar->Read(&m_unusedOne, sizeof(m_unusedOne));
    ar->Read(&m_fallingItemRect, sizeof(m_fallingItemRect));
    ar->Read(&m_nextItemRect, sizeof(m_nextItemRect));
    ar->Read(&m_layoutLocked, sizeof(m_layoutLocked));
    ar->Read(&m_dialogActive, sizeof(m_dialogActive));
    ar->Read(&m_quitDialogActive, sizeof(m_quitDialogActive));
    ar->Read(&m_nextItemState, sizeof(m_nextItemState));
    ar->Read(&m_nextItem, sizeof(m_nextItem));
    ar->Read(&m_fallingItemState, sizeof(m_fallingItemState));
    ar->Read(&m_fallingItem, sizeof(m_fallingItem));
    ar->Read(&m_rightMachine.m_state, sizeof(m_rightMachine.m_state));
    ar->Read(&m_rightMachine.m_frameIndex, sizeof(m_rightMachine.m_frameIndex));
    ar->Read(&m_leftMachine.m_state, sizeof(m_leftMachine.m_state));
    ar->Read(&m_leftMachine.m_frameIndex, sizeof(m_leftMachine.m_frameIndex));
    ar->Read(&m_destructWarningState, sizeof(m_destructWarningState));
    ar->Read(&m_destructButtonFrame, sizeof(m_destructButtonFrame));
    ar->Read(&m_destructButtonLocked, sizeof(m_destructButtonLocked));
    ar->Read(&m_observeAvailable, sizeof(m_observeAvailable));

    for (i32 j = 0; j < GRUNT_OVEN_COUNT; j++) {
        ar->Read(&m_gruntOvenSlots[j].m_state, sizeof(m_gruntOvenSlots[j].m_state));
        ar->Read(&m_gruntOvenSlots[j].m_frameIndex, sizeof(m_gruntOvenSlots[j].m_frameIndex));
    }
    for (i32 k = 0; k < RESOURCE_CATEGORY_COUNT; k++) {
        ar->Read(&m_conveyorBelts[k].m_state, sizeof(m_conveyorBelts[k].m_state));
        ar->Read(&m_conveyorBelts[k].m_frameIndex, sizeof(m_conveyorBelts[k].m_frameIndex));
    }
    for (i32 m = 0; m < RESOURCE_CATEGORY_COUNT; m++) {
        for (i32 r = 0; r < RESOURCE_ROW_COUNT; r++) {
            ar->Read(&m_resourceChips[m][r].m_state, sizeof(m_resourceChips[m][r].m_state));
            ar->Read(
                &m_resourceChips[m][r].m_frameIndex,
                sizeof(m_resourceChips[m][r].m_frameIndex)
            );
        }
    }

    ClearRewardQueue();

    u32 rewardCount;
    ar->Read(&rewardCount, sizeof(rewardCount));
    m_rewardQueue.SetSize(rewardCount);
    for (u32 n = 0; n < rewardCount; n++) {
        CPoint* reward = g_coordPool.Pop();
        ar->Read(reward, sizeof(CPoint));
        m_rewardQueue.SetAt(n, reward);
    }
    return true;
}

RVA(0x00109a90, 0x25)
b32 CGruntzStatusBar::TakeGrunt() {
    for (i32 i = 0; i < GRUNT_OVEN_COUNT; i++) {
        if (m_gruntOvenSlots[i].m_state == GRUNT_OVEN_READY) {
            ResetOven(i);
            return true;
        }
    }
    return false;
}

RVA(0x00109ad0, 0xa9)
b32 CGruntzStatusBar::AddFlyingWarpStone(i32 srcX, i32 srcY, i32 fragment) {
    if (m_warpStoneFly) {
        return false;
    }
    m_warpStoneFly = new CFlyingWarpStone;
    if (m_warpStoneFly == NULL) {
        return false;
    }
    return m_warpStoneFly->Init(this, srcX, srcY, fragment);
}

RVA(0x00109bb0, 0xb)
CFlyingWarpStone::CFlyingWarpStone() {
    m_frameImage = NULL;
    m_owner = NULL;
}

RVA(0x00109bd0, 0x1b5)
b32 CFlyingWarpStone::Init(CGruntzStatusBar* owner, i32 srcX, i32 srcY, i32 fragment) {
    m_owner = owner;

    m_frameImage =
        g_pGruntzMgr->World()->FindFrame("GAME_STATUSBAR_TABZ_GAMETAB_WARPSTONE", fragment + 1);
    if (m_frameImage == NULL) {
        return false;
    }

    m_fragment = static_cast<WarpStoneFragment>(fragment);
    CPoint targetOffset;
    switch (fragment) {
        case WARPSTONE_FRAGMENT_SECOND:
            targetOffset = CPoint(0x69, 0x26);
            break;
        case WARPSTONE_FRAGMENT_THIRD:
            targetOffset = CPoint(0x65, 0x50);
            break;
        case WARPSTONE_FRAGMENT_FOURTH:
            targetOffset = CPoint(0x69, 0x54);
            break;
        default:
            targetOffset = CPoint(0x34, 0x29);
            break;
    }

    m_targetX = m_owner->GetBarRect()->left + targetOffset.x;
    m_targetY = m_owner->GetBarRect()->top + targetOffset.y;

    i32 deltaX = m_targetX - srcX;
    i32 deltaY = m_targetY - srcY;
    double dist = sqrt(static_cast<double>(SquaredDistance(deltaX, deltaY)));
    m_speedPixelsPerMs = dist / g_ButeMgr.GetDword("WarpStone", "FlyTime", 1500);
    m_xDirection = deltaX / dist;
    m_yDirection = deltaY / dist;

    g_pGruntzMgr->World()->GetSoundMgr()->PlaySound("GAME_WARPSTONEFLY");

    m_currentX = srcX;
    m_currentY = srcY;
    return true;
}

RVA(0x00109e00, 0x245)
b32 CFlyingWarpStone::Archive(CArchiver* ar, i32 mode, u32 typeId, long payload) {
    if (ar == NULL) {
        return false;
    }
    CWap* world = g_pGruntzMgr->World();
    if (world == NULL) {
        return false;
    }
    switch (mode) {
        case SERIAL_LOAD: {
            ar->Read(&m_fragment, sizeof(m_fragment));
            ar->Read(&m_targetX, sizeof(m_targetX));
            ar->Read(&m_targetY, sizeof(m_targetY));
            ar->Read(&m_currentX, sizeof(m_currentX));
            ar->Read(&m_currentY, sizeof(m_currentY));
            ar->Read(&m_speedPixelsPerMs, sizeof(m_speedPixelsPerMs));
            ar->Read(&m_xDirection, sizeof(m_xDirection));
            ar->Read(&m_yDirection, sizeof(m_yDirection));
            char name[SERIAL_NAME_LEN];
            i32 index;
            SERIAL_READ_FRAME(ar, world, name, index, m_frameImage);
            return true;
        }
        case SERIAL_SAVE: {
            ar->Write(&m_fragment, sizeof(m_fragment));
            ar->Write(&m_targetX, sizeof(m_targetX));
            ar->Write(&m_targetY, sizeof(m_targetY));
            ar->Write(&m_currentX, sizeof(m_currentX));
            ar->Write(&m_currentY, sizeof(m_currentY));
            ar->Write(&m_speedPixelsPerMs, sizeof(m_speedPixelsPerMs));
            ar->Write(&m_xDirection, sizeof(m_xDirection));
            ar->Write(&m_yDirection, sizeof(m_yDirection));
            g_syncCount++;

            char name[SERIAL_NAME_LEN];
            i32 index = 0;
            memset(name, 0, SERIAL_NAME_LEN);
            if (m_frameImage != NULL) {
                world->GetImageRegistry()->FindFrameIdentity(m_frameImage, name, &index);
            }
            ar->Write(name, SERIAL_NAME_LEN);
            ar->Write(&index, sizeof(index));
            break;
        }
    }
    return true;
}

// @early-stop
RVA(0x0010a0f0, 0x184)
b32 CFlyingWarpStone::Update(unsigned long dt) {
    i32 currentY = static_cast<i32>(m_currentY);
    i32 currentX = static_cast<i32>(m_currentX);
    if (currentX == m_targetX && currentY == m_targetY) {
        WarpStoneFragment fragment = m_fragment;
        g_pGruntzMgr->GetGruntMgr()->AddWarpStoneFragment(fragment);
        m_owner->m_layoutLocked = false;
        if (m_owner->GetPos() != STATUSBAR_HIDDEN && m_owner->GetActiveTab() == TAB_GAME) {
            m_owner->RemoveAllItems(false);
            m_owner->RestoreAllItems();
        }
        CGruntzStatusBar* owner = m_owner;
        SAFE_DELETE(owner->m_warpStoneFly);
        return true;
    }

    m_currentX += m_xDirection * m_speedPixelsPerMs * dt;
    m_currentY += m_yDirection * m_speedPixelsPerMs * dt;

    if (m_xDirection > 0.0) {
        if (static_cast<i32>(m_currentX) > m_targetX) {
            m_currentX = m_targetX;
        }
    } else if (m_xDirection < 0.0) {
        if (static_cast<i32>(m_currentX) < m_targetX) {
            m_currentX = m_targetX;
        }
    }

    if (m_yDirection > 0.0) {
        if (static_cast<i32>(m_currentY) > m_targetY) {
            m_currentY = m_targetY;
        }
    } else if (m_yDirection < 0.0) {
        if (static_cast<i32>(m_currentY) < m_targetY) {
            m_currentY = m_targetY;
        }
    }
    return true;
}

RVA(0x0010a2f0, 0x35)
b32 CFlyingWarpStone::Draw() {
    m_frameImage->RenderFrame(
        g_pGruntzMgr->World()->GetPageMgr()->GetBackPage(),
        static_cast<i32>(m_currentX),
        static_cast<i32>(m_currentY),
        0
    );
    return true;
}

RVA(0x0010a340, 0xbcb)
b32 CGruntzStatusBar::AddDialogItems() {
    if (m_dialogActive == false) {
        return true;
    }

    CWap* world = m_world;
    i32 cx;
    i32 cy;
    CRect view(world->GetLevel()->GetViewportRect());
    cx = view.left + view.Width() / 2;
    cy = view.top + view.Height() / 2;

    if (m_quitDialogActive != false) {
        cx -= 0x5e;
        cy -= 0x3c;

        CSBI_Image* areYouSure;
        NEW_STATUS_BAR_ITEM(
            areYouSure,
            CSBI_Image,
            world,
            SBICMD_DIALOG_FRAME,
            TAB_DIALOG,
            CRect(cx, cy, cx + 0xbc, cy + 0x79),
            "GAME_STATUSBAR_TABZ_DIALOG_AREYOUSURE",
            SBI_DEFAULT,
            0
        );
        AddTabItem(TAB_DIALOG, areYouSure);

        CSBI_MenuItem* yes;
        NEW_STATUS_BAR_ITEM(
            yes,
            CSBI_MenuItem,
            world,
            SBICMD_DIALOG_YES,
            TAB_DIALOG,
            CRect(cx + 0x19, cy + 0x4d, cx + 0x4c, cy + 0x64),
            "GAME_STATUSBAR_TABZ_DIALOG_YES",
            SBI_DEFAULT,
            0
        );
        AddTabItem(TAB_DIALOG, yes);
        m_confirmYesButton = yes;

        CSBI_MenuItem* no;
        NEW_STATUS_BAR_ITEM(
            no,
            CSBI_MenuItem,
            world,
            SBICMD_DIALOG_NO,
            TAB_DIALOG,
            CRect(cx + 0x6b, cy + 0x4d, cx + 0x9e, cy + 0x64),
            "GAME_STATUSBAR_TABZ_DIALOG_NO",
            SBI_DEFAULT,
            0
        );
        AddTabItem(TAB_DIALOG, no);
        m_confirmNoButton = no;
        return true;
    }

    cx -= 0x8e;
    cy -= 0x48;

    FinishLevelReason reason = g_pGruntzMgr->GetGruntMgr()->GetFinishReason();

    CSBI_Image* dialog;
    NEW_STATUS_BAR_ITEM(
        dialog,
        CSBI_Image,
        world,
        SBICMD_DIALOG_FRAME,
        TAB_DIALOG,
        CRect(cx, cy, cx + 0x11c, cy + 0x90),
        "GAME_STATUSBAR_TABZ_DIALOG",
        SBI_DEFAULT,
        0
    );
    AddTabItem(TAB_DIALOG, dialog);

    if (g_pGruntzMgr->GetGruntMgr()->GetFinishState() == FINISH_STATE_VICTORY) {
        CSBI_ImageSet* status;
        NEW_STATUS_BAR_ITEM(
            status,
            CSBI_ImageSet,
            world,
            SBICMD_DIALOG_MISSION_STATUS,
            TAB_DIALOG,
            CRect(cx, cy + 0x17, cx + 0x11b, cy + 0x32),
            "GAME_STATUSBAR_TABZ_DIALOG_MISSIONSTATUS",
            1,
            0
        );
        AddTabItem(TAB_DIALOG, status);

        CSBI_ImageSet* reasonText;
        NEW_STATUS_BAR_ITEM(
            reasonText,
            CSBI_ImageSet,
            world,
            SBICMD_DIALOG_REASON,
            TAB_DIALOG,
            CRect(cx + 0x12, cy + 0x37, cx + 0x101, cy + 0x4c),
            "GAME_STATUSBAR_TABZ_DIALOG_REASON",
            IDX(reason),
            0
        );
        AddTabItem(TAB_DIALOG, reasonText);

        if (g_pGruntzMgr->GetGameMode() == GAMEMODE_QUESTZ) {
            CSBI_MenuItem* next;
            NEW_STATUS_BAR_ITEM(
                next,
                CSBI_MenuItem,
                world,
                SBICMD_DIALOG_PRIMARY,
                TAB_DIALOG,
                CRect(cx + 0x11, cy + 0x5f, cx + 0x80, cy + 0x7a),
                "GAME_STATUSBAR_TABZ_DIALOG_PLAYNEXTLEVEL",
                SBI_DEFAULT,
                0
            );
            AddTabItem(TAB_DIALOG, next);
            m_endPrimaryButton = next;

            CSBI_MenuItem* quit;
            NEW_STATUS_BAR_ITEM(
                quit,
                CSBI_MenuItem,
                world,
                SBICMD_DIALOG_SECONDARY,
                TAB_DIALOG,
                CRect(cx + 0x8e, cy + 0x5f, cx + 0xfd, cy + 0x7a),
                "GAME_STATUSBAR_TABZ_DIALOG_QUITTOMAINMENU",
                SBI_DEFAULT,
                0
            );
            AddTabItem(TAB_DIALOG, quit);
            m_endSecondaryButton = quit;
            return true;
        } else {
            CSBI_MenuItem* statz;
            NEW_STATUS_BAR_ITEM(
                statz,
                CSBI_MenuItem,
                world,
                SBICMD_DIALOG_SECONDARY,
                TAB_DIALOG,
                CRect(cx + 0x55, cy + 0x5f, cx + 0xc4, cy + 0x7a),
                "GAME_STATUSBAR_TABZ_DIALOG_STATZ",
                SBI_DEFAULT,
                0
            );
            AddTabItem(TAB_DIALOG, statz);
            m_endSecondaryButton = statz;
            return true;
        }
    }

    CSBI_ImageSet* status;
    NEW_STATUS_BAR_ITEM(
        status,
        CSBI_ImageSet,
        world,
        SBICMD_DIALOG_MISSION_STATUS,
        TAB_DIALOG,
        CRect(cx, cy + 0x17, cx + 0x11b, cy + 0x32),
        "GAME_STATUSBAR_TABZ_DIALOG_MISSIONSTATUS",
        2,
        0
    );
    AddTabItem(TAB_DIALOG, status);

    CSBI_ImageSet* reasonText;
    NEW_STATUS_BAR_ITEM(
        reasonText,
        CSBI_ImageSet,
        world,
        SBICMD_DIALOG_REASON,
        TAB_DIALOG,
        CRect(cx + 0x12, cy + 0x37, cx + 0x101, cy + 0x4c),
        "GAME_STATUSBAR_TABZ_DIALOG_REASON",
        IDX(reason),
        0
    );
    AddTabItem(TAB_DIALOG, reasonText);

    if (g_pGruntzMgr->GetGameMode() == GAMEMODE_QUESTZ) {
        CSBI_MenuItem* replay;
        NEW_STATUS_BAR_ITEM(
            replay,
            CSBI_MenuItem,
            world,
            SBICMD_DIALOG_PRIMARY,
            TAB_DIALOG,
            CRect(cx + 0x11, cy + 0x5f, cx + 0x80, cy + 0x7a),
            "GAME_STATUSBAR_TABZ_DIALOG_REPLAYLEVEL",
            SBI_DEFAULT,
            0
        );
        AddTabItem(TAB_DIALOG, replay);
        m_endPrimaryButton = replay;

        CSBI_MenuItem* quit;
        NEW_STATUS_BAR_ITEM(
            quit,
            CSBI_MenuItem,
            world,
            SBICMD_DIALOG_SECONDARY,
            TAB_DIALOG,
            CRect(cx + 0x8e, cy + 0x5f, cx + 0xfd, cy + 0x7a),
            "GAME_STATUSBAR_TABZ_DIALOG_QUITTOMAINMENU",
            SBI_DEFAULT,
            0
        );
        AddTabItem(TAB_DIALOG, quit);
        m_endSecondaryButton = quit;
        return true;
    }

    i32 activePlayers = 0;
    for (i32 i = 0; i < 4; i++) {
        if (g_pGruntzMgr->m_players[i].HasJoinedRound() != false
            && g_pGruntzMgr->m_players[i].HasDropped() == false
            && g_pGruntzMgr->m_players[i].IsEliminated() == false) {
            activePlayers++;
        }
    }

    if (activePlayers >= 2) {
        CSBI_MenuItem* observe;
        NEW_STATUS_BAR_ITEM(
            observe,
            CSBI_MenuItem,
            world,
            SBICMD_DIALOG_PRIMARY,
            TAB_DIALOG,
            CRect(cx + 0x11, cy + 0x5f, cx + 0x80, cy + 0x7a),
            "GAME_STATUSBAR_TABZ_DIALOG_OBSERVE",
            SBI_DEFAULT,
            0
        );
        AddTabItem(TAB_DIALOG, observe);
        m_endPrimaryButton = observe;
        m_observeAvailable = true;

        CSBI_MenuItem* statz;
        NEW_STATUS_BAR_ITEM(
            statz,
            CSBI_MenuItem,
            world,
            SBICMD_DIALOG_SECONDARY,
            TAB_DIALOG,
            CRect(cx + 0x8e, cy + 0x5f, cx + 0xfd, cy + 0x7a),
            "GAME_STATUSBAR_TABZ_DIALOG_STATZ",
            SBI_DEFAULT,
            0
        );
        AddTabItem(TAB_DIALOG, statz);
        m_endSecondaryButton = statz;
    } else {
        m_observeAvailable = false;
        CSBI_MenuItem* statz;
        NEW_STATUS_BAR_ITEM(
            statz,
            CSBI_MenuItem,
            world,
            SBICMD_DIALOG_SECONDARY,
            TAB_DIALOG,
            CRect(cx + 0x55, cy + 0x5f, cx + 0xc4, cy + 0x7a),
            "GAME_STATUSBAR_TABZ_DIALOG_STATZ",
            SBI_DEFAULT,
            0
        );
        AddTabItem(TAB_DIALOG, statz);
        m_endSecondaryButton = statz;
    }
    return true;
}

RVA(0x0010b210, 0xc5)
void CGruntzStatusBar::RemoveDialog() {
    if (m_dialogActive == false) {
        return;
    }
    DELETE_STATUS_ITEMS(m_tabLists[IDX(TAB_DIALOG)])
    m_endPrimaryButton = NULL;
    m_endSecondaryButton = NULL;
    m_confirmYesButton = NULL;
    m_confirmNoButton = NULL;
    m_layoutLocked = false;
    if (m_quitDialogActive == false && g_pGruntzMgr->GetGameMode() != GAMEMODE_QUESTZ) {
        if (m_position == STATUSBAR_HIDDEN) {
            Restore();
        }
        if (m_activeTab != TAB_GAME) {
            SetMenuItemState(SBICMD_TAB_GAME, MENUITEM_SELECTED);
        }
        SetGameTabContent(GAME_TAB_MENU, true);
        Redraw();
    } else {
        m_gameplayControlsDisabled = false;
    }
    m_dialogActive = false;
    m_quitDialogActive = false;
    Redraw();
}

RVA(0x0010b320, 0x167)
void CGruntzStatusBar::UpdateDestructButton() {
    switch (m_destructWarningState) {
        case DESTRUCT_WARNING_FORWARD: {
            if (m_destructWarningClock.Expired()) {
                m_destructButtonFrame = static_cast<DestructButtonFrame>(m_destructButtonFrame + 1);
                if (m_destructButtonFrame >= DESTRUCT_FRAME_WARNING_LAST) {
                    m_destructButtonFrame = DESTRUCT_FRAME_WARNING_LAST;
                    m_destructWarningState = DESTRUCT_WARNING_REVERSE;
                }
                m_destructWarningClock.Start(
                    g_ButeMgr.GetDword("StatusBar", "DestructButtonWarningDelay", 50)
                );
                if (m_destructButtonImage) {
                    m_destructButtonImage->SetFrameIndex(IDX(m_destructButtonFrame));
                }
            }
            break;
        }
        case DESTRUCT_WARNING_REVERSE: {
            if (m_destructWarningClock.Expired()) {
                m_destructButtonFrame = static_cast<DestructButtonFrame>(m_destructButtonFrame - 1);
                if (m_destructButtonFrame <= DESTRUCT_FRAME_WARNING_FIRST) {
                    m_destructButtonFrame = DESTRUCT_FRAME_WARNING_FIRST;
                    m_destructWarningState = DESTRUCT_WARNING_FORWARD;
                }
                m_destructWarningClock.Start(
                    g_ButeMgr.GetDword("StatusBar", "DestructButtonWarningDelay", 50)
                );
                if (m_destructButtonImage) {
                    m_destructButtonImage->SetFrameIndex(IDX(m_destructButtonFrame));
                }
            }
            break;
        }
    }
}

RVA(0x0010b4f0, 0xaa)
void CGruntzStatusBar::CycleMultiplayerPlayer(b32 reverse) {
    if (m_layoutLocked != false) {
        return;
    }
    if (g_pGruntzMgr->GetGameMode() == GAMEMODE_QUESTZ) {
        return;
    }
    if (m_position == STATUSBAR_HIDDEN) {
        Restore();
    }
    if (m_activeTab != TAB_MULTIPLAYER) {
        SetMenuItemState(SBICMD_TAB_MULTIPLAYER, MENUITEM_SELECTED);
        Redraw();
        return;
    }
    if (reverse) {
        // Retail bug: going back counts up, too, and this way has no upper end: behind the fourth
        // player the tab reads gruntz that do not exist. It should be --.
        if (++m_multiplayerPlayerIndex < 0) {
            m_multiplayerPlayerIndex = 3;
        }
    } else {
        if (++m_multiplayerPlayerIndex >= 4) {
            m_multiplayerPlayerIndex = 0;
        }
    }
    RemoveAllItems(false);
    RestoreAllItems();
    Redraw();
}

RVA(0x0010b5d0, 0xdd)
b32 CGruntzStatusBar::GrabToolChip(i32 row) {
    if ((static_cast<CPlay*>(g_pGruntzMgr->GetCurrentState()))->m_playerCommandPending == false
        && m_resourceChips[RESOURCE_TOOLZ][row].m_state == RESOURCE_CHIP_STORED) {
        if ((static_cast<CPlay*>(g_pGruntzMgr->GetCurrentState()))
                ->SelectCursor(m_resourceChips[RESOURCE_TOOLZ][row].m_frameIndex)) {
            g_pGruntzMgr->World()->GetSoundMgr()->PlaySound("GAME_TABHIGHLIGHT1");
            m_selectedResourceRow = static_cast<ResourceSlotRow>(row);
            m_resourceChips[RESOURCE_TOOLZ][row].m_frameIndex = IDX(PICKUP_NONE);
            RefreshResourceImages();
            return true;
        }
    }
    return false;
}

RVA(0x0010b6f0, 0xdd)
b32 CGruntzStatusBar::GrabToyChip(i32 row) {
    if ((static_cast<CPlay*>(g_pGruntzMgr->GetCurrentState()))->m_playerCommandPending == false
        && m_resourceChips[RESOURCE_TOYZ][row].m_state == RESOURCE_CHIP_STORED) {
        if ((static_cast<CPlay*>(g_pGruntzMgr->GetCurrentState()))
                ->SelectCursor(m_resourceChips[RESOURCE_TOYZ][row].m_frameIndex)) {
            g_pGruntzMgr->World()->GetSoundMgr()->PlaySound("GAME_TABHIGHLIGHT1");
            m_selectedResourceRow = static_cast<ResourceSlotRow>(row);
            m_resourceChips[RESOURCE_TOYZ][row].m_frameIndex = IDX(PICKUP_NONE);
            RefreshResourceImages();
            return true;
        }
    }
    return false;
}

RVA(0x0010b810, 0xdd)
b32 CGruntzStatusBar::GrabBrickChip(i32 row) {
    if ((static_cast<CPlay*>(g_pGruntzMgr->GetCurrentState()))->m_playerCommandPending == false
        && m_resourceChips[RESOURCE_BRICKZ][row].m_state == RESOURCE_CHIP_STORED) {
        if ((static_cast<CPlay*>(g_pGruntzMgr->GetCurrentState()))
                ->SelectCursor(m_resourceChips[RESOURCE_BRICKZ][row].m_frameIndex)) {
            g_pGruntzMgr->World()->GetSoundMgr()->PlaySound("GAME_TABHIGHLIGHT1");
            m_selectedResourceRow = static_cast<ResourceSlotRow>(row);
            m_resourceChips[RESOURCE_BRICKZ][row].m_frameIndex = IDX(PICKUP_NONE);
            RefreshResourceImages();
            return true;
        }
    }
    return false;
}

RVA(0x0010b930, 0x1a7)
b32 CGruntzStatusBar::GrabGrunt(i32 idx) {
    if ((static_cast<CPlay*>(g_pGruntzMgr->GetCurrentState()))->m_playerCommandPending == false) {
        if (idx == GRUNT_OVEN_ANY_READY) {
            for (i32 slot = 0; slot < GRUNT_OVEN_COUNT; slot++) {
                if (m_gruntOvenSlots[slot].m_state == GRUNT_OVEN_READY) {
                    return BeginGruntPlacement(slot);
                }
            }
            return false;
        }
        if (m_gruntOvenSlots[idx].m_state == GRUNT_OVEN_READY) {
            return BeginGruntPlacement(idx);
        }
    }
    return false;
}

RVA(0x0010bb50, 0x24)
void CGruntzStatusBar::ShredItem(i32 pickup) {
    SetFallingItem(pickup, 0x4f, 0x1b3);
    FinishResourcePlacement(true, pickup);
}

RVA(0x0010bb90, 0x3f)
void CGruntzStatusBar::LockDestructButton(b32 stopWarning) {
    m_destructButtonLocked = true;
    if (stopWarning && m_destructButtonFrame != DESTRUCT_FRAME_DISABLED) {
        m_destructWarningState = DESTRUCT_WARNING_INACTIVE;
        m_destructButtonFrame = DESTRUCT_FRAME_IDLE;
        if (m_destructButtonImage) {
            m_destructButtonImage->SetFrameIndex(IDX(DESTRUCT_FRAME_IDLE));
        }
    }
}

RVA(0x0010bbe0, 0x34)
i32 CGruntzStatusBar::GetNextItem() {
    if (m_gruntMachineRunning == false) {
        return IDX(m_nextItem);
    }
    if (m_rewardQueue.GetSize() > 0 && m_rewardQueue.GetSize() > m_pendingItemCount) {
        return GetReward(m_pendingItemCount)->x;
    }
    return IDX(PICKUP_NONE);
}

RVA(0x0010bc30, 0x78)
void CGruntzStatusBar::StartDestructWarning(i32 countdownMs) {
    CPlay* play = static_cast<CPlay*>(g_pGruntzMgr->GetCurrentState());
    m_destructWarningState = DESTRUCT_WARNING_FORWARD;
    m_destructButtonFrame = DESTRUCT_FRAME_WARNING_FIRST;
    m_destructWarningClock.Start(g_ButeMgr.GetDword("StatusBar", "DestructButtonWarningDelay", 50));
    play->SetDefeatCountdown(true, countdownMs);
    LockDestructButton(false);
}
