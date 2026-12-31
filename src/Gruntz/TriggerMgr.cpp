#include <Gruntz/StdAfx.h>

#include <Gruntz/TriggerMgr.h>

#include <ButeMgr/ButeMgr.h>
#include <DDrawMgr/DDrawChildGroup.h>
#include <DDrawMgr/PixelShift.h>
#include <Dsndmgr/SoundBuffer.h>
#include <Enums.h>
#include <Globals.h>
#include <Gruntz/ActionOptionsMenuBar.h>
#include <Gruntz/BattlezMapConfig.h>
#include <Gruntz/Brickz.h>
#include <Gruntz/ColorTint.h>
#include <Gruntz/EnemyAiType.h>
#include <Gruntz/ErrorStringId.h>
#include <Gruntz/GameLevel.h>
#include <Gruntz/GameModeId.h>
#include <Gruntz/GameObjectLogicTypes.h>
#include <Gruntz/GameRand.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/Grunt.h>
#include <Gruntz/GruntAreaEffectKind.h>
#include <Gruntz/GruntCombatClockInline.h>
#include <Gruntz/GruntDeathType.h>
#include <Gruntz/GruntMovementInline.h>
#include <Gruntz/GruntMovementMacros.h>
#include <Gruntz/GruntPickupInline.h>
#include <Gruntz/GruntPuddle.h>
#include <Gruntz/GruntzCmdMgr.h>
#include <Gruntz/GruntzCommandId.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/HealthPct.h>
#include <Gruntz/InGameIcon.h>
#include <Gruntz/LevelCollisionInline.h>
#include <Gruntz/LightFx.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/MapCellFlags.h>
#include <Gruntz/MapCellInline.h>
#include <Gruntz/PickupType.h>
#include <Gruntz/Play.h>
#include <Gruntz/PlayDefeatCountdown.h>
#include <Gruntz/PlayerCommandKind.h>
#include <Gruntz/Projectile.h>
#include <Gruntz/SbiMenuItemState.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/SerialRecords.h>
#include <Gruntz/SerialRefLookup.h>
#include <Gruntz/SortKeyLayer.h>
#include <Gruntz/SoundCue.h>
#include <Gruntz/SoundCueInline.h>
#include <Gruntz/SoundCueRegistry.h>
#include <Gruntz/SoundState.h>
#include <Gruntz/SpriteStateFlags.h>
#include <Gruntz/StatusBarDock.h>
#include <Gruntz/StatusBarMgr.h>
#include <Gruntz/StatusBarTab.h>
#include <Gruntz/String.h>
#include <Gruntz/TileActionEvent.h>
#include <Gruntz/TileGrid.h>
#include <Gruntz/TileTriggerContainer.h>
#include <Gruntz/TileTriggerLogic.h>
#include <Gruntz/TileTriggerSwitchLogic.h>
#include <Gruntz/TriggerMgrCameraInline.h>
#include <Gruntz/TriggerMgrRecords.h>
#include <Gruntz/UserLogic.h>
#include <Gruntz/VoiceManager.h>
#include <Gruntz/Warlord.h>
#include <Io/FileMem.h>
#include <RectMacros.h>
#include <SafeDelete.h>
#include <Utils/MapTyped.h>
#include <Wap32/CoordUnset.h>
#include <Wap32/TileGeometry.h>
#include <Wwd/WwdFile.h>

#include <limits.h>
#include <stdlib.h>

DATA(0x00244ca4)
i32 g_defaultGruntColorIndex;

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00077f80, 0xab)
CGrunt* CTriggerMgr::FindNearestUnitForPlayer(CGrunt* g) {
    i32 tx = g->m_lastTilePx.m_x >> TILE_SHIFT_PX;
    i32 playerIndex = g->GetPlayerIndex();
    CGrunt** units = PlayerUnits(playerIndex);
    i32 ty = g->m_lastTilePx.m_y >> TILE_SHIFT_PX;
    CGrunt* best = NULL;
    i32 bestDist = INT_MAX;
    for (i32 unitIndex = 0; unitIndex < TM_UNITS_PER_PLAYER; unitIndex++) {
        CGrunt* candidate = units[unitIndex];
        if (candidate != NULL) {
            i32 dx = candidate->GetScreenTileX() - tx;
            i32 dy = candidate->GetScreenTileY() - ty;
            i32 d = SquaredDistance(dx, dy);
            if (d < bestDist && d < g->GetDefenderRadius() * 2) {
                best = candidate;
                bestDist = d;
            }
        }
    }
    return best;
}

// @early-stop
RVA(0x00078060, 0x18d)
void CTriggerMgr::SelectUnitsInRect(RECT selectionRect, b32 preserveSelection) {
    CGameLevel* level = m_world->GetLevel();
    CPoint topLeft = level->ViewportToWorld(CPoint(selectionRect.left, selectionRect.top));
    selectionRect.left = topLeft.x;
    selectionRect.top = topLeft.y;
    CPoint bottomRight = level->ViewportToWorld(CPoint(selectionRect.right, selectionRect.bottom));
    selectionRect.right = bottomRight.x;
    selectionRect.bottom = bottomRight.y;
    for (i32 playerIndex = 0; playerIndex < PLAYER_SLOT_COUNT; playerIndex++) {
        for (i32 unitIndex = 0; unitIndex < TM_UNITS_PER_PLAYER; unitIndex++) {
            CGrunt* grunt = UnitAt(playerIndex, unitIndex);
            if (grunt) {
                CGameObject* object = grunt->GetSpriteObject();
                i32 centerX = object->m_screenX;
                i32 centerY = object->m_screenY;
                RECT gruntBounds;
                SetRect(
                    &gruntBounds,
                    centerX - GRUNT_PICK_HALF_PX,
                    centerY - GRUNT_PICK_HALF_PX,
                    centerX + GRUNT_PICK_HALF_PX,
                    centerY + GRUNT_PICK_HALF_PX
                );
                if (selectionRect.left <= gruntBounds.right
                    && selectionRect.right >= gruntBounds.left
                    && selectionRect.top <= gruntBounds.bottom
                    && selectionRect.bottom >= gruntBounds.top) {
                    if (playerIndex == g_curPlayer) {
                        if (preserveSelection == false && grunt->IsEntranceCommitted() != false) {
                            ClearSelection();
                            preserveSelection = true;
                        }
                        SelectUnit(g_curPlayer, unitIndex, true, true);
                    } else {
                        grunt->CreateHealthSprite();
                        grunt->StartHudRetireTimer();
                    }
                }
            }
        }
    }
}

// @early-stop
RVA(0x00078260, 0x165)
b32 CTriggerMgr::RemoveUnitFromSelection(i32 playerIndex, i32 unitIndex, b32 removeFromGroups) {
    if (removeFromGroups != false) {
        for (i32 groupIndex = 0; groupIndex < SELECTION_GROUP_COUNT; groupIndex++) {
            POSITION pos = m_selectionGroups[groupIndex].GetHeadPosition();
            while (pos != NULL) {
                POSITION cur = pos;
                Coord* p = static_cast<Coord*>(m_selectionGroups[groupIndex].GetNext(pos));
                if (p->m_x == playerIndex && p->m_y == unitIndex) {
                    g_coordPool.Push(p);
                    m_selectionGroups[groupIndex].RemoveAt(cur);
                }
            }
        }
    }
    POSITION pos = m_selectedUnitIds.GetHeadPosition();
    while (pos != NULL) {
        POSITION cur = pos;
        Coord* p = static_cast<Coord*>(m_selectedUnitIds.GetNext(pos));
        if (p->m_x == playerIndex && p->m_y == unitIndex) {
            if (m_selectedUnitIds.GetCount() == 1) {
                CancelTargeting();
            }
            CGrunt* cell = UnitAt(playerIndex, unitIndex);
            if (cell != NULL) {
                cell->Deselect();
            }
            Coord removedIdentity = *p;
            if (m_cameraTargetIdentity == removedIdentity) {
                StopCameraTracking();
            }
            CActionOptionsMenuBar* ov = m_actionOptionsMenu;
            if (ov != NULL) {
                i32 selectedPlayerIndex = p->m_x;
                i32 overlayPlayerIndex = ov->GetPlayerIndex();
                i32 selectedUnitIndex = p->m_y;
                i32 overlayUnitIndex = ov->GetUnitIndex();
                if (overlayPlayerIndex == selectedPlayerIndex
                    && overlayUnitIndex == selectedUnitIndex) {
                    CloseActionOptionsMenu();
                }
            }
            g_coordPool.Push(p);
            m_selectedUnitIds.RemoveAt(cur);
            return true;
        }
    }
    return false;
}

RVA(0x00078430, 0x7f)
void CTriggerMgr::ClearSelection() {
    POSITION pos = m_selectedUnitIds.GetHeadPosition();
    while (pos != NULL) {
        Coord* payload = static_cast<Coord*>(m_selectedUnitIds.GetNext(pos));
        CGrunt* cell = UnitAt(payload->m_x, payload->m_y);
        if (cell != NULL) {
            cell->Deselect();
            g_coordPool.Push(payload);
        }
    }
    m_selectedUnitIds.RemoveAll();
    CancelTargeting();
    ClearCameraSprite();
}

RVA(0x000784d0, 0x3a)
b32 CTriggerMgr::IsUnitSelected(i32 playerIndex, i32 unitIndex) {
    POSITION pos = m_selectedUnitIds.GetHeadPosition();
    while (pos != NULL) {
        Coord* p = static_cast<Coord*>(m_selectedUnitIds.GetNext(pos));
        if (p->m_x == playerIndex && p->m_y == unitIndex) {
            return true;
        }
    }
    return false;
}

RVA(0x00078520, 0x106)
void CTriggerMgr::EnqueueSelectedMove(b32 isLocalCommand, i32 targetX, i32 targetY) {
    if (m_playerControlEnabled == false) {
        return;
    }
    u8 count = 0;
    u8 playerIndex; // retail leaves it uninitialized - only the loop writes it
    u8 unitIndices[0x80];
    POSITION pos = m_selectedUnitIds.GetHeadPosition();
    while (pos != NULL) {
        Coord* selection = static_cast<Coord*>(m_selectedUnitIds.GetNext(pos));
        CGrunt* grunt = UnitAt(selection->m_x, selection->m_y);
        playerIndex = static_cast<u8>(selection->m_x);
        if (grunt->GetPlayerIndex() == g_curPlayer && grunt->IsBusy() == false) {
            unitIndices[count] = static_cast<u8>(selection->m_y);
            count++;
        }
    }
    if (count == 1) {
        g_gameReg->GetCommandMgr()->EnqueueSingle(
            isLocalCommand,
            playerIndex,
            unitIndices[0],
            static_cast<char>(IDX(PLAYERCMD_MOVE)),
            static_cast<i16>(targetX),
            static_cast<i16>(targetY),
            0,
            0
        );
    } else {
        g_gameReg->GetCommandMgr()->EnqueueMulti(
            isLocalCommand,
            playerIndex,
            count,
            unitIndices,
            static_cast<char>(IDX(PLAYERCMD_MOVE)),
            static_cast<i16>(targetX),
            static_cast<i16>(targetY),
            0
        );
    }
}

RVA(0x00078680, 0x189)
void CTriggerMgr::EnqueueSelectedToolUse(
    b32 isLocalCommand,
    i32 targetX,
    i32 targetY,
    b32 targetIsGrunt
) {
    if (m_playerControlEnabled == false) {
        return;
    }
    u8 count = 0;
    u8 playerIndex; // retail leaves it uninitialized - only the loop writes it
    u8 unitIndices[0x80];
    POSITION pos = m_selectedUnitIds.GetHeadPosition();
    while (pos != NULL) {
        Coord* selection = static_cast<Coord*>(m_selectedUnitIds.GetNext(pos));
        CGrunt* grunt = UnitAt(selection->m_x, selection->m_y);
        playerIndex = static_cast<u8>(selection->m_x);
        if (grunt->GetPlayerIndex() == g_curPlayer && grunt->IsBusy() == false) {
            unitIndices[count] = static_cast<u8>(selection->m_y);
            count++;
        }
    }
    if (count == 1) {
        if (targetIsGrunt != false) {
            g_gameReg->GetCommandMgr()->EnqueueSingle(
                isLocalCommand,
                playerIndex,
                unitIndices[0],
                static_cast<char>(IDX(PLAYERCMD_USE_TOOL_ON_GRUNT)),
                static_cast<i16>(targetX),
                static_cast<i16>(targetY),
                0,
                0
            );
        } else {
            g_gameReg->GetCommandMgr()->EnqueueSingle(
                isLocalCommand,
                playerIndex,
                unitIndices[0],
                static_cast<char>(IDX(PLAYERCMD_USE_TOOL_AT_POINT)),
                static_cast<i16>(targetX),
                static_cast<i16>(targetY),
                0,
                0
            );
        }
    } else {
        if (targetIsGrunt != false) {
            g_gameReg->GetCommandMgr()->EnqueueMulti(
                isLocalCommand,
                playerIndex,
                count,
                unitIndices,
                static_cast<char>(IDX(PLAYERCMD_USE_TOOL_ON_GRUNT)),
                static_cast<i16>(targetX),
                static_cast<i16>(targetY),
                0
            );
        } else {
            g_gameReg->GetCommandMgr()->EnqueueMulti(
                isLocalCommand,
                playerIndex,
                count,
                unitIndices,
                static_cast<char>(IDX(PLAYERCMD_USE_TOOL_AT_POINT)),
                static_cast<i16>(targetX),
                static_cast<i16>(targetY),
                0
            );
        }
    }
}

RVA(0x00078880, 0x3c)
void CTriggerMgr::ClearSelectedUnitIds() {
    RecycleCoordList(m_selectedUnitIds);
    m_selectedUnitIds.RemoveAll();
}

RVA(0x000788d0, 0x64)
b32 CTriggerMgr::UpdateCameraTracking() {
    CGameObject* targetObject =
        UnitAt(m_cameraTargetIdentity.m_x, m_cameraTargetIdentity.m_y)->GetSpriteObject();
    i32 y = targetObject->m_screenY;
    i32 x = targetObject->m_screenX;
    CLevelPlane* mainPlane = m_world->GetLevel()->m_mainPlane;
    mainPlane->SetScrollPosition(x, y);
    return true;
}

RVA(0x00078960, 0x9b)
b32 CTriggerMgr::LoadCameraSprite() {
    if (m_cameraSprite != NULL) {
        return false;
    }

    i32 vx = g_gameReg->m_modeSize.cx;
    i32 vy = g_gameReg->m_modeSize.cy;
    StatusBarDock pos =
        (static_cast<CPlay*>(g_gameReg->GetCurrentState()))->m_statusBar->GetDockState();

    i32 ax, cx;
    if (pos != STATUSBAR_DOCK_RIGHT) {
        if (pos > STATUSBAR_NONRIGHT_BEFORE_FIRST && pos <= STATUSBAR_NONRIGHT_LAST) {
            ax = vx - 0x28;
            cx = vy - 0x28;
        }
    } else {
        ax = vx - 0xc8;
        cx = vy - 0x28;
    }

    CDDrawChildGroup* fac = m_world->ChildGroup();
    CWwdSpriteObject* spr = fac->CreateSprite(
        0,
        ax,
        cx,
        SORTKEY_OVERLAY,
        "DoNothing",
        IDX(WWD_GAME_OBJECT_FLAG_NO_HIT)
    );
    m_cameraSprite = spr;
    spr->GetLogicRecord()->Dispatch(spr);
    m_cameraSprite->SetImageSetByName("GAME_CAMERASPRITE");
    return true;
}

RVA(0x00078a30, 0x10)
void CTriggerMgr::CloseActionOptionsMenu() {
    CActionOptionsMenuBar* ov = m_actionOptionsMenu;
    if (ov) {
        ov->Deactivate();
    }
}

// @early-stop
RVA(0x00078a50, 0x8a0)
b32 CTriggerMgr::UpdateTargetingCursor(LONG x, LONG y) {

    CGrunt* cell = SoleSelectedGrunt();
    if (cell == NULL || cell->GetPlayerIndex() != g_curPlayer) {
        return true;
    }

    CActionOptionsMenuBar* ov = m_actionOptionsMenu;
    if (ov != NULL && ov->IsActive() != false) {
        ov->UpdateHoverState(x, y);
        return true;
    }
    CPlay* world = static_cast<CPlay*>(g_gameReg->GetCurrentState());
    if (m_targetingCursorId == 0) {

        if (cell->CanShowStamina() == false) {
            world->LoadCursorSprites(0, false);
            return true;
        }
    }

    b32 targetsGrunt = false;
    if (PickGruntAtWorldPoint(x, y, NULL, NULL, PLAYER_SLOT_ALL)) {
        targetsGrunt = true;
    }

    i32 tx = x >> TILE_SHIFT_PX;
    i32 ty = y >> TILE_SHIFT_PX;
    TileCollisionKind collision = LookupTileOriginCollisionDirect(m_world->GetLevel(), tx, ty);

    i32 targetingCursorId = m_targetingCursorId;
    if (targetingCursorId >= kPickupCursorIdBase + IDX(PICKUP_TOYZ_FIRST)) {
        PickupType alt = cell->GetCarriedToyType();
        if (targetsGrunt != false) {
            world->LoadCursorSprites(IDX(alt) + kPickupCursorIdBase, true);
        } else {
            CGruntzMapMgr* plane = g_gameReg->GetTileGrid();
            i32 attr = plane->CellFlagsAt(tx, ty);
            if ((attr & BRICKZ_BLOCKED_MASK) != 0 || (attr & IDX(CELL_FLAG_SPECIAL)) != 0) {
                world->LoadCursorSprites(targetingCursorId, false);
            } else {
                world->LoadCursorSprites(IDX(alt) + kPickupCursorIdBase, true);
            }
        }
        return true;
    }

    PickupType toolType = EQUIPPED_TOOL_TERNARY_GT(cell);

    if (targetsGrunt != false) {
        if (targetingCursorId == 0) {
            world->LoadCursorSprites(0, false);
            return true;
        }
        {
            if (toolType != GRUNT_ROCK && toolType != GRUNT_WELDER && toolType != GRUNT_BOOMERANG
                && toolType != GRUNT_GUNHAT && toolType != GRUNT_NERFGUN
                && toolType != GRUNT_WINGZ) {
                world->LoadCursorSprites(IDX(toolType) + kPickupCursorIdBase, true);
                return true;
            }

            POINT source = {cell->GetSpriteObject()->m_screenX, cell->GetSpriteObject()->m_screenY};
            m_world->GetLevel()->m_mainPlane->WorldToViewport(&source.x, &source.y);
            m_world->GetLevel()->m_mainPlane->WorldToViewport(&x, &y);
            u16 color;
            if (cell->IsWithinReach(x, y)) {
                color = PackRgb16(0xff, 0, 0);
                world->LoadCursorSprites(IDX(toolType) + kPickupCursorIdBase, true);
            } else {
                color = PackRgb16(0x20, 0x20, 0x20);
                world->LoadCursorSprites(targetingCursorId, false);
            }
            world->m_pathPreviewSource = source;
            world->m_pathPreviewDestination.x = x;
            world->m_pathPreviewDestination.y = y;
            world->m_pathPreviewColor = color;
            world->m_drewThisFrame = true;
            return true;
        }
    } else {
        switch (toolType) {
            case PICKUP_GAUNTLETZ:
                if (collision == TILEKIND_GAUNTLET_ROCK_A || collision == TILEKIND_GAUNTLET_ROCK_B
                    || collision == TILEKIND_GIANT_ROCK || collision == TILEKIND_GAUNTLET_BRICK_A
                    || collision == TILEKIND_GAUNTLET_BRICK_B
                    || collision == TILEKIND_GAUNTLET_BRICK_C) {
                    world->LoadCursorSprites(IDX(toolType) + kPickupCursorIdBase, true);
                    return true;
                }
                break;

            case PICKUP_SHOVEL:
                if (collision == TILEKIND_COVERED_POWERUP
                    || collision == TILEKIND_REVEALED_POWERUP) {
                    world->LoadCursorSprites(IDX(toolType) + kPickupCursorIdBase, true);
                    return true;
                }
                break;

            case PICKUP_GOOBER: {
                POSITION pos = GetPuddleHeadPosition();
                while (pos != NULL) {
                    CGruntPuddle* cand = GetNextPuddle(pos);
                    if (cand->GetTileX() == tx && cand->GetTileY() == ty
                        && cand->IsPending() == false) {
                        world->LoadCursorSprites(IDX(toolType) + kPickupCursorIdBase, true);
                        return true;
                    }
                }
                break;
            }
            case PICKUP_BRICK:
                if (collision == TILEKIND_HIDDEN_POWERUP || collision == TILEKIND_GAUNTLET_BRICK_A
                    || collision == TILEKIND_GAUNTLET_BRICK_B) {
                    world->LoadCursorSprites(IDX(toolType) + kPickupCursorIdBase, true);
                    return true;
                }
                break;

            case PICKUP_BOMB:
                if (targetingCursorId != 0) {
                    world->LoadCursorSprites(IDX(toolType) + kPickupCursorIdBase, true);
                } else {
                    world->LoadCursorSprites(0, false);
                }
                return true;

            case PICKUP_WARPSTONE:
                if (g_gameReg->GetGameMode() != GAMEMODE_QUESTZ) {
                    if (targetingCursorId != 0) {
                        world->LoadCursorSprites(IDX(toolType) + kPickupCursorIdBase, true);
                    } else {
                        world->LoadCursorSprites(0, false);
                    }
                    return true;
                }
                break;
            case PICKUP_SPRING:
                if (targetingCursorId != 0) {
                    world->LoadCursorSprites(IDX(toolType) + kPickupCursorIdBase, true);
                } else {
                    world->LoadCursorSprites(0, false);
                }
                return true;

            case PICKUP_SPY: {
                if (targetingCursorId != 0 || collision == TILEKIND_GAUNTLET_ROCK_A
                    || collision == TILEKIND_GAUNTLET_ROCK_B || collision == TILEKIND_GIANT_ROCK
                    || collision == TILEKIND_GAUNTLET_BRICK_A
                    || collision == TILEKIND_GAUNTLET_BRICK_B
                    || collision == TILEKIND_GAUNTLET_BRICK_C) {
                    world->LoadCursorSprites(IDX(toolType) + kPickupCursorIdBase, true);
                    return true;
                }
                i32 occupantId = g_gameReg->GetTileGrid()->ObjectIdAt(tx, ty);
                if (occupantId != 0) {
                    CDDrawChildGroup* children = g_gameReg->World()->ChildGroup();
                    CGameObject* occupant = NULL;
                    children->LookupRegisteredObject(occupantId, occupant);
                    if (occupant != NULL) {
                        CInGameIcon* icon =
                            static_cast<CInGameIcon*>(occupant->GetLogicRecord()->UserLogic());
                        if (icon != NULL && icon->GetPickupType() == PICKUP_TOYBOX) {
                            world->LoadCursorSprites(IDX(toolType) + kPickupCursorIdBase, true);
                            return true;
                        }
                    }
                }
                break;
            }

            case PICKUP_BOOMERANG:
            case PICKUP_GUNHAT:
            case PICKUP_NERFGUN:
            case PICKUP_ROCK:
            case PICKUP_WELDER:
            case PICKUP_WINGZ:
                if (targetingCursorId != 0) {
                    POINT source = {
                        cell->GetSpriteObject()->m_screenX,
                        cell->GetSpriteObject()->m_screenY
                    };
                    m_world->GetLevel()->m_mainPlane->WorldToViewport(&source.x, &source.y);
                    CLevelPlane* plane = m_world->GetLevel()->m_mainPlane;
                    i32 dx = x;
                    i32 dy = y;
                    WwdPlaneFlags wflags = static_cast<WwdPlaneFlags>(plane->m_flags);
                    if (HAS(wflags, WWD_PLANE_FLAG_X_WRAPPING)) {
                        i32 w = plane->GetPlanePixelWidth();
                        if (dx < 0) {
                            dx = dx + w;
                        } else if (dx >= w) {
                            dx = dx - w;
                        }
                        if (plane->m_planeViewRect.right >= w && dx < plane->m_planeViewRect.left
                            && dx <= plane->m_planeViewRect.right - w) {
                            dx = dx + w;
                        }
                    }
                    if (HAS(wflags, WWD_PLANE_FLAG_Y_WRAPPING)) {
                        i32 h = plane->GetPlanePixelHeight();
                        if (dy < 0) {
                            dy = dy + h;
                        } else if (dy >= h) {
                            dy = dy - h;
                        }
                        if (plane->m_planeViewRect.bottom >= h && dy < plane->m_planeViewRect.top
                            && dy <= plane->m_planeViewRect.bottom - h) {
                            dy = dy + h;
                        }
                    }
                    dx += plane->m_viewportRect.left - plane->m_planeViewRect.left;
                    dy += plane->m_viewportRect.top - plane->m_planeViewRect.top;
                    u16 color;
                    if (cell->IsWithinReach(x, y)) {
                        color = PackRgb16(0xff, 0, 0);
                        world->LoadCursorSprites(IDX(toolType) + kPickupCursorIdBase, true);
                    } else {
                        color = PackRgb16(0x20, 0x20, 0x20);
                        world->LoadCursorSprites(m_targetingCursorId, false);
                    }
                    world->m_pathPreviewSource = source;
                    world->m_pathPreviewDestination.x = dx;
                    world->m_pathPreviewDestination.y = dy;
                    world->m_pathPreviewColor = color;
                    world->m_drewThisFrame = true;
                    return true;
                }
                break;

            case PICKUP_TIMEBOMB: {
                if (targetingCursorId == 0) {
                    break;
                }
                CGruntzMapMgr* plane = g_gameReg->GetTileGrid();
                i32 attr = plane->CellFlagsAt(tx, ty);
                if ((attr & BRICKZ_BLOCKED_MASK) == 0 && (attr & IDX(CELL_FLAG_SPECIAL)) == 0) {
                    world->LoadCursorSprites(IDX(toolType) + kPickupCursorIdBase, true);
                    return true;
                }
                break;
            }
        }
    }

    world->LoadCursorSprites(m_targetingCursorId, false);
    return true;
}

RVA(0x00079520, 0x2e3)
b32 CTriggerMgr::HandleTargetSelection(
    i32 targetX,
    i32 targetY,
    i32 pointerX,
    i32 pointerY,
    b32 unusedFromPointer,
    TargetSelectionKind selector,
    b32 showCursor
) {
    static_cast<void>(unusedFromPointer);
    if (m_playerControlEnabled == false) {
        return false;
    }
    CGrunt* hit = PickGruntAtWorldPoint(targetX, targetY, NULL, NULL, PLAYER_SLOT_ALL);
    CGrunt* selectedGrunt = SoleSelectedGrunt();

    TargetSelectionKind targetKind;
    if (selectedGrunt != NULL) {
        if (selectedGrunt->GetPlayerIndex() != g_curPlayer) {
            return true;
        }
        if (selector != TARGET_SELECTION_AUTO) {
            targetKind = selector;
        } else if (hit != NULL) {
            if (hit == selectedGrunt) {
                m_targetingCursorId = 0;
                (static_cast<CPlay*>(g_gameReg->GetCurrentState()))->LoadCursorSprites(0, false);
                CGameObject* sprite = hit->GetSpriteObject();

                OpenActionOptionsMenu(sprite->m_screenX, sprite->m_screenY, pointerX, pointerY);
                return true;
            }
            targetKind = TARGET_SELECTION_GRUNT;
        } else {
            targetKind = TARGET_SELECTION_POINT;
        }
    } else {
        targetKind = (hit != NULL) ? TARGET_SELECTION_GRUNT : TARGET_SELECTION_POINT;
    }

    switch (targetKind) {
        case TARGET_SELECTION_POINT:
            this->EnqueueSelectedMove(true, targetX, targetY);
            if (showCursor == false) {
                return true;
            }
            CreateLightFx(
                m_world->ChildGroup(),
                targetX,
                targetY,
                SORTKEY_OVERLAY,
                "GAME_LIGHTING_TARGETCURSOR",
                "GAME_TARGETCURSOR",
                2,
                true
            );
            return true;
        case TARGET_SELECTION_GRUNT:
            if (hit != NULL) {
                i32 hitPlayerIndex = hit->GetPlayerIndex();
                if (hitPlayerIndex == g_curPlayer && g_traitorMode == false) {
                    if (selectedGrunt != hit) {
                        goto reportError;
                    }
                    PickupType v = EQUIPPED_TOOL_TERNARY_LE(hit);
                    if (v != PICKUP_SPY) {
                        PickupType pickupType = EQUIPPED_TOOL_TERNARY_LE(hit);
                        if (pickupType != PICKUP_WAND) {
                            goto reportError;
                        }
                    }
                }
                this->EnqueueSelectedToolUse(true, hitPlayerIndex, hit->GetUnitIndex(), true);
            } else {
                this->EnqueueSelectedToolUse(true, targetX, targetY, false);
            }
            if (showCursor == false) {
                return true;
            }
            CreateLightFx(
                m_world->ChildGroup(),
                targetX,
                targetY,
                SORTKEY_OVERLAY,
                "GAME_LIGHTING_TARGETCURSOR",
                "GAME_TARGETCURSOR",
                1,
                true
            );
            return true;
        case TARGET_SELECTION_TOY:
            if (hit != NULL) {
                if (hit->GetPlayerIndex() == g_curPlayer && g_traitorMode == false
                    && (selectedGrunt != hit || hit->GetCarriedToyType() != PICKUP_SCROLL)) {
                    goto reportError;
                }
                i32 hitPlayerIndex = hit->GetPlayerIndex();
                i32 hitUnitIndex = hit->GetUnitIndex();
                i32 selectedUnitIndex = selectedGrunt->GetUnitIndex();
                i32 selectedPlayerIndex = selectedGrunt->GetPlayerIndex();
                g_gameReg->GetCommandMgr()->EnqueueSingle(
                    true,
                    selectedPlayerIndex,
                    selectedUnitIndex,
                    static_cast<char>(IDX(PLAYERCMD_USE_TOY_ON_GRUNT)),
                    hitPlayerIndex,
                    hitUnitIndex,
                    0,
                    0
                );
            } else {
                i32 selectedUnitIndex = selectedGrunt->GetUnitIndex();
                i32 selectedPlayerIndex = selectedGrunt->GetPlayerIndex();
                g_gameReg->GetCommandMgr()->EnqueueSingle(
                    true,
                    selectedPlayerIndex,
                    selectedUnitIndex,
                    static_cast<char>(IDX(PLAYERCMD_USE_TOY_AT_POINT)),
                    targetX,
                    targetY,
                    0,
                    0
                );
            }
            if (showCursor == false) {
                return true;
            }
            CreateLightFx(
                m_world->ChildGroup(),
                targetX,
                targetY,
                SORTKEY_OVERLAY,
                "GAME_LIGHTING_TARGETCURSOR",
                "GAME_TARGETCURSOR",
                3,
                true
            );
            return true;
        default:
            return true;
    }

reportError:
    g_gameReg->VoiceMgr()->PlayVoice(selectedGrunt, 0x324, -1, 0, -1, -1);
    return false;
}

RVA(0x000798d0, 0x1b6)
b32 CTriggerMgr::OpenActionOptionsMenu(
    i32 selectedWorldX,
    i32 selectedWorldY,
    i32 pointerX,
    i32 pointerY
) {
    if (m_actionOptionsMenu == NULL) {
        m_actionOptionsMenu = new CActionOptionsMenuBar;
        if (m_actionOptionsMenu->LoadAssets() == false) {
            CActionOptionsMenuBar* o2 = m_actionOptionsMenu;
            if (o2 != NULL) {
                o2->Clear();
                delete o2;
                m_actionOptionsMenu = NULL;
            }
            g_gameReg->ReportError(IDX(IDS_INITIALIZE_GAME), 0x3ff);
            return false;
        }
    }
    if (m_actionOptionsMenu->IsActive() != false) {
        return false;
    }
    CGrunt* selectedGrunt = SoleSelectedGrunt();
    if (selectedGrunt == NULL) {
        return false;
    }
    if (selectedGrunt->GetPlayerIndex() != g_curPlayer) {
        return false;
    }
    if (m_actionOptionsMenu->Init(
            ACTIONOPTION_HIDDEN,
            ACTIONOPTION_HIDDEN,
            selectedWorldX,
            selectedWorldY,
            selectedGrunt->GetPlayerIndex(),
            selectedGrunt->GetUnitIndex()
        )
        == false) {
        return false;
    }
    CGameLevel* view = m_world->GetLevel();
    CPoint worldPoint = view->ViewportToWorld(CPoint(pointerX, pointerY));
    i32 worldX = worldPoint.x;
    i32 worldY = worldPoint.y;
    this->UpdateTargetingCursor(worldX, worldY);
    return true;
}

RVA(0x00079b00, 0x15)
b32 CTriggerMgr::RenderActionOptionsMenu() {
    CActionOptionsMenuBar* ov = m_actionOptionsMenu;
    if (ov) {
        return ov->Render();
    }
    return true;
}

RVA(0x00079b30, 0x3e)
b32 CTriggerMgr::HasWarpStoneFragment(WarpStoneFragment fragment) {

    i32 fragmentCount = m_collectedWarpStoneFragments.GetSize();
    for (i32 fragmentIndex = 0; fragmentIndex < fragmentCount; fragmentIndex++) {
        if (IDX(fragment) == m_collectedWarpStoneFragments[fragmentIndex]) {
            return true;
        }
    }
    return false;
}

RVA(0x00079b80, 0x194)
void CTriggerMgr::CollectLevelWarpStone(i32 worldX, i32 worldY) {
    if (m_levelWarpStoneCollected != false || g_gameReg->GetGameMode() != GAMEMODE_QUESTZ) {
        return;
    }
    CPlay* play = static_cast<CPlay*>(g_gameReg->GetCurrentState());
    CString name;
    name.Format("Level%i", play->m_levelIndex);
    WarpStoneFragment fragment = static_cast<WarpStoneFragment>(
        g_buteMgr.GetInt("WarpStone", static_cast<const char*>(name))
    );
    if (worldX >= g_gameReg->GetViewBounds()->right || worldX < g_gameReg->GetViewBounds()->left
        || worldY >= g_gameReg->GetViewBounds()->bottom
        || worldY < g_gameReg->GetViewBounds()->top) {
        play->SetCameraPosition(worldX, worldY);
    }

    CGameLevel* level = g_gameReg->World()->GetLevel();
    LONG viewportX = worldX;
    LONG viewportY = worldY;
    level->m_mainPlane->WorldToViewport(&viewportX, &viewportY);
    CStatusBarMgr* sbi = play->m_statusBar;
    if (sbi->m_layoutLocked == false) {
        if (sbi->GetDockState() == STATUSBAR_HIDDEN) {
            sbi->RestoreStatusBar();
        }
        if (sbi->GetActiveTab() != TAB_GAME) {
            sbi->SetButtonState(SBICMD_TAB_GAME, MENUITEM_SELECTED);
        }
        sbi->SetGameTabContent(GAME_TAB_MENU, true);
        sbi->RequestRedraw();
    }
    if (play->m_statusBar->StartWarpStoneFly(viewportX, viewportY, fragment) != false) {
        play->m_statusBar->m_layoutLocked = true;
    } else {
        AddWarpStoneFragment(fragment);
    }
    m_levelWarpStoneCollected = true;
}

RVA(0x00079d90, 0xc5)
void CTriggerMgr::LoseLevelWarpStone() {
    if (g_gameReg->GetGameMode() != GAMEMODE_QUESTZ) {
        return;
    }
    if (m_levelWarpStoneCollected == false) {
        return;
    }
    CPlay* world = static_cast<CPlay*>(g_gameReg->GetCurrentState());
    CStatusBarMgr* st = world->m_statusBar;
    SAFE_DELETE(st->m_warpStoneFly);
    world->m_statusBar->m_layoutLocked = false;
    if (m_collectedWarpStoneFragments.GetSize() > 0) {
        m_collectedWarpStoneFragments.RemoveAt(m_collectedWarpStoneFragments.GetUpperBound(), 1);
        CStatusBarMgr* ctx = world->m_statusBar;
        if (ctx->GetDockState() != STATUSBAR_HIDDEN && ctx->GetActiveTab() == TAB_GAME) {
            ctx->ResetWidgets(false);
            world->m_statusBar->TryActivate();
        }
    }
    if (g_gameReg->GetGameMode() == GAMEMODE_QUESTZ) {
        CWarlord* fx = m_localWarlord;
        if (fx != NULL) {
            fx->ResolveDeathAnimation();
        }
    }
    this->BeginLevelFinish(FINISH_REASON_WARPSTONE_RESET);
}

RVA(0x00079ea0, 0xc2)
b32 CTriggerMgr::DropBattlezWarpStone(i32 x, i32 y, i32 anchorIndex) {
    if (g_gameReg->GetGameMode() == GAMEMODE_QUESTZ) {
        return false;
    }
    CGruntzMapMgr* grid = g_gameReg->GetTileGrid();
    i32 tx = x >> TILE_SHIFT_PX;
    i32 ty = y >> TILE_SHIFT_PX;
    i32 tile = grid->CellFlagsAt(tx, ty);
    if ((tile & (BRICKZ_BLOCKED_MASK | IDX(CELL_FLAG_OBJECT))) == 0
        && (tile & IDX(CELL_FLAG_SPECIAL)) == 0) {
        this->SpawnPickup(
            PICKUP_WARPSTONE,
            (tx << TILE_SHIFT_PX) + TILE_HALF_PX,
            (ty << TILE_SHIFT_PX) + TILE_HALF_PX,
            0,
            anchorIndex,
            0
        );
    } else {
        CPlay* world = static_cast<CPlay*>(g_gameReg->GetCurrentState());
        i32 idx = anchorIndex - 1;
        CPlay::Anchor* rec = (idx < 0 || idx >= 4) ? NULL : &world->m_anchors[idx];
        if (rec != NULL) {
            this->SpawnPickup(PICKUP_WARPSTONE, rec->m_x, rec->m_y, 0, anchorIndex, 0);
        }
    }
    return true;
}

// @early-stop
RVA(0x00079fb0, 0x169)
void CTriggerMgr::UnregisterUnit(i32 playerIndex, i32 unitIndex, b32 exitedLevel) {
    i32 idx = playerIndex * TM_UNITS_PER_PLAYER + unitIndex;
    CGrunt* cell = m_units[idx];
    if (cell == NULL) {
        return;
    }
    if (cell->IsUnregisteredFromBoard() != false) {
        return;
    }
    if (cell->m_arrivalPending == false) {
        this->ApplySwitch(cell, cell->m_lastTilePx.m_x, cell->m_lastTilePx.m_y);
    }
    g_gameReg->GetTileGrid()->ReleaseCellOccupancy(
        cell->LastTilePx().m_x >> TILE_SHIFT_PX,
        cell->LastTilePx().m_y >> TILE_SHIFT_PX
    );
    m_units[idx] = NULL;
    m_unitCountByPlayer[playerIndex] -= 1;

    if (exitedLevel != false) {
        m_unitExited[idx] = true;
        m_gruntzExitedByPlayer[playerIndex] += 1;
        if (cell->GetEquippedToolType() == PICKUP_WARPSTONE) {
            if (g_gameReg->GetGameMode() == GAMEMODE_QUESTZ) {
                CWarlord* fx = m_localWarlord;
                if (fx != NULL) {
                    fx->ResolveJoyAnimation();
                }
            }
            this->BeginLevelFinish(FINISH_REASON_WARPSTONE_EXIT);
        }
    } else {
        if (cell->GetEquippedToolType() == PICKUP_WARPSTONE) {
            this->LoseLevelWarpStone();
        }
        m_gruntzLostByPlayer[playerIndex] += 1;
    }
    cell->MarkUnregisteredFromBoard();
}

RVA(0x0007a180, 0x86)
b32 CTriggerMgr::SpawnPuddle(
    i32 x,
    i32 y,
    i32 playerIndex,
    i32 colorIndex,
    b32 animatePlacement,
    i32 gaugePoints
) {
    CDDrawChildGroup* childGroup = m_world->ChildGroup();
    CWwdSpriteObject* sprite = childGroup->CreateSprite(
        0,
        x,
        y,
        SORTKEY_GRUNT_PUDDLE,
        "GruntPuddle",
        WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
    );
    if (sprite == NULL) {

        g_gameReg->ReportError(IDX(IDS_DEFAULT_ERROR), 0x400);
        return false;
    }
    sprite->GetLogicRecord()->Dispatch(sprite);
    sprite->SetSmarts(playerIndex);
    sprite->SetScore(colorIndex);
    sprite->SetPoints(gaugePoints);
    return PlacePuddle(sprite, animatePlacement);
}

RVA(0x0007a240, 0x143)
b32 CTriggerMgr::PlacePuddle(CGameObject* sprite, b32 animatePlacement) {
    CGruntPuddle* puddle = static_cast<CGruntPuddle*>(sprite->GetLogicRecord()->UserLogic());
    i32 gaugePoints = sprite->GetPoints();
    if (gaugePoints == 0) {
        gaugePoints = 0x19;
    }
    if (puddle->Place(sprite->GetSmarts(), sprite->GetScore(), animatePlacement, gaugePoints)
        == false) {
        puddle->SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
        g_gameReg->ReportError(IDX(IDS_DEFAULT_ERROR), 0x401);
        return false;
    }
    POSITION pos = GetPuddleHeadPosition();
    b32 stop = false;
    b32 overCapacity = false;
    b32 replacedExisting = false;
    if (m_puddles.GetCount() > 0x3b) {
        overCapacity = true;
    }
    while (pos != NULL && stop == false) {
        POSITION cur = pos;
        CGruntPuddle* existing = GetNextPuddle(pos);
        if (existing->GetTileX() == puddle->GetTileX()
            && existing->GetTileY() == puddle->GetTileY()) {
            if (existing->IsPending() != false) {
                puddle->SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
                return false;
            }
            existing->SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
            RemovePuddleAt(cur);
            stop = true;
            replacedExisting = true;
        }
    }
    if (overCapacity != false && replacedExisting == false) {
        pos = GetPuddleHeadPosition();
        stop = false;
        while (pos != NULL && stop == false) {
            POSITION cur = pos;
            CGruntPuddle* existing = GetNextPuddle(pos);
            if (existing->IsPending() == false) {
                existing->SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
                RemovePuddleAt(cur);
                stop = true;
            }
        }
    }
    m_puddles.AddTail(puddle);
    return true;
}

RVA(0x0007a3f0, 0xd7)
b32 CTriggerMgr::SpawnToyBox(i32 x, i32 y, i32 playerIndex, PickupType toyType, i32 scrollSpell) {
    CDDrawChildGroup* fac = m_world->ChildGroup();
    i32 tx = x >> TILE_SHIFT_PX;
    i32 ty = y >> TILE_SHIFT_PX;

    POSITION pos = fac->GetHeadPosition();
    while (pos != NULL) {
        CGameObject* obj = fac->NextChild(pos);
        LogicRecordDispatchFn dispatch = obj->GetLogicRecord()->GetDispatch();
        if (dispatch == DispatchInGameIconLogic || dispatch == DispatchInGameTextLogic) {
            i32 ox = obj->m_screenX >> TILE_SHIFT_PX;
            i32 oy = obj->m_screenY >> TILE_SHIFT_PX;
            if (tx == ox && ty == oy) {
                return false;
            }
        }
    }

    CWwdSpriteObject* spr = fac->CreateSprite(
        0,
        x,
        y,
        SORTKEY_INGAME_INFO,
        "InGameIcon",
        WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
    );
    if (!spr) {
        g_gameReg->ReportError(IDX(IDS_DEFAULT_ERROR), 0x402);
        return false;
    }
    spr->SetImageSetByName("GAME_TOYBOX");
    spr->SetPoints(IDX(toyType));
    spr->SetScore(playerIndex);
    spr->m_faceDirection = scrollSpell;
    spr->Hide();
    return true;
}

RVA(0x0007a510, 0x9e)
b32 CTriggerMgr::StartPlayerDefeatSequence(i32 playerSelector) {
    i32 firstPlayerIndex, lastPlayerIndex;
    if (playerSelector == PLAYER_SLOT_ALL) {
        firstPlayerIndex = 0;
        lastPlayerIndex = PLAYER_SLOT_COUNT - 1;
    } else {
        lastPlayerIndex = playerSelector;
        firstPlayerIndex = playerSelector;
    }
    for (i32 playerIndex = firstPlayerIndex; playerIndex <= lastPlayerIndex; playerIndex++) {
        for (i32 unitIndex = 0; unitIndex < TM_UNITS_PER_PLAYER; unitIndex++) {
            CGrunt* unit = UnitAt(playerIndex, unitIndex);
            if (unit != NULL && unit->IsDeathAnimationStarted() == false) {
                unit->StartBombGruntRun();
            }
        }
    }
    if (playerSelector == g_curPlayer) {
        m_playerControlEnabled = false;
    }

    CPlay* world = static_cast<CPlay*>(g_gameReg->GetCurrentState());
    world->CancelCursorAction();
    world->CancelDefeatCountdown();
    return true;
}

RVA(0x0007a5e0, 0x121)
b32 CTriggerMgr::Serialize(CFileMemBase* ar, SerialMode mode, LogicTypeId, i32) {
    if (ar == NULL) {
        return false;
    }

    if (mode != SERIAL_SAVE) {
        if (mode == SERIAL_LOAD) {
            if (this->Load(ar) == false) {
                return false;
            }
        }
    } else {
        if (this->Save(ar) == false) {
            return false;
        }
    }

    SerializeClockPair(ar, mode, &m_finishDelayTiming);
    SerializeClockPair(ar, mode, &m_gooTimer);
    SerializeClockPair(ar, mode, &m_resourceTimer);
    return true;
}

// @early-stop
RVA(0x0007a760, 0x373)
b32 CTriggerMgr::Save(CFileMemBase* ar) {
    if (ar == NULL) {
        return false;
    }
    CGameWorld* lvl = m_world;
    if (lvl == NULL) {
        return false;
    }
    for (i32 playerIndex = 0; playerIndex < PLAYER_SLOT_COUNT; playerIndex++) {
        for (i32 unitIndex = 0; unitIndex < TM_UNITS_PER_PLAYER; unitIndex++) {
            CGrunt* grunt = UnitAt(playerIndex, unitIndex);
            i32 id = 0;
            if (grunt != NULL) {
                CGameObject* found = NULL;
                id = grunt->GetSpriteObject()->GetObjectId();
                lvl->ChildGroup()->LookupRegisteredObject(id, found);
            }
            ar->Write(&id, sizeof(id));
        }
    }
    ar->Write(m_unitCountByPlayer, sizeof(m_unitCountByPlayer));
    ar->Write(m_unitExited, sizeof(m_unitExited));
    ar->Write(m_gruntzExitedByPlayer, sizeof(m_gruntzExitedByPlayer));
    ar->Write(m_gruntzLostByPlayer, sizeof(m_gruntzLostByPlayer));
    u32 n = static_cast<u32>(m_collectedWarpStoneFragments.GetSize());
    ar->Write(&n, sizeof(n));
    for (u32 i = 0; i < n; i++) {
        u8 b = m_collectedWarpStoneFragments.GetAt(i);
        ar->Write(&b, sizeof(b));
    }
    n = static_cast<u32>(m_selectedUnitIds.GetCount());
    ar->Write(&n, sizeof(n));
    POSITION pos = m_selectedUnitIds.GetHeadPosition();
    while (pos != NULL) {
        ar->Write(m_selectedUnitIds.GetNext(pos), sizeof(Coord));
    }
    for (i32 groupIndex = 0; groupIndex < SELECTION_GROUP_COUNT; groupIndex++) {
        n = static_cast<u32>(m_selectionGroups[groupIndex].GetCount());
        ar->Write(&n, sizeof(n));
        pos = m_selectionGroups[groupIndex].GetHeadPosition();
        while (pos != NULL) {
            ar->Write(m_selectionGroups[groupIndex].GetNext(pos), sizeof(Coord));
        }
    }
    CWwdSpriteObject* cameraSprite = m_cameraSprite;
    i32 objId = 0;
    if (cameraSprite != NULL) {
        objId = cameraSprite->GetObjectId();
    }
    ar->Write(&objId, sizeof(objId));
    CWarlord* ov = m_localWarlord;
    objId = 0;
    if (ov != NULL && ov->GetSpriteObject() != NULL) {
        objId = ov->GetSpriteObject()->GetObjectId();
    }
    ar->Write(&objId, sizeof(objId));
    ar->Write(m_reserved274, sizeof(m_reserved274));
    n = static_cast<u32>(m_puddles.GetCount());
    ar->Write(&n, sizeof(n));
    b32 hasOv;
    pos = GetPuddleHeadPosition();
    while (pos != NULL) {
        CGruntPuddle* obj = GetNextPuddle(pos);
        if (obj == NULL) {
            goto fail;
        }
        objId = obj->GetSpriteObject()->GetObjectId();
        CGameObject* found = NULL;
        lvl->ChildGroup()->LookupRegisteredObject(objId, found);
        ar->Write(&objId, sizeof(objId));
    }
    hasOv = m_actionOptionsMenu != NULL;
    ar->Write(&hasOv, sizeof(hasOv));
    if (m_actionOptionsMenu != NULL) {
        if (m_actionOptionsMenu->Serialize(ar) == false) {
            goto fail;
        }
    }
    ar->Write(&m_cameraTrackingActive, sizeof(m_cameraTrackingActive));
    ar->Write(&m_levelWarpStoneCollected, sizeof(m_levelWarpStoneCollected));
    ar->Write(&m_finishState, sizeof(m_finishState));
    ar->Write(&m_cameraTargetIdentity, sizeof(m_cameraTargetIdentity));
    ar->Write(&m_countdownActive, sizeof(m_countdownActive));
    ar->Write(&m_finishReason, sizeof(m_finishReason));
    ar->Write(&m_playerControlEnabled, sizeof(m_playerControlEnabled));
    ar->Write(&g_curPlayer, sizeof(g_curPlayer));
    ar->Write(&g_defaultGruntColorIndex, sizeof(g_defaultGruntColorIndex));
    ar->Write(&m_targetingCursorId, sizeof(m_targetingCursorId));
    ar->Write(&m_lastRecalledGroup, sizeof(m_lastRecalledGroup));
    return true;
fail:
    return false;
}

// @early-stop
RVA(0x0007abc0, 0x4b6)
b32 CTriggerMgr::Load(CFileMemBase* ar) {
    if (ar == NULL) {
        return false;
    }
    CGameWorld* world = m_world;
    if (world == NULL) {
        return false;
    }
    m_rollingballLoop = NULL;
    m_teleportLoop = NULL;
    m_rollingballWanted = false;
    m_teleportWanted = false;

    for (i32 owner = 0; owner < PLAYER_SLOT_COUNT; owner++) {
        for (i32 i = 0; i < TM_UNITS_PER_PLAYER; i++) {
            i32 key;
            ar->Read(&key, sizeof(key));
            CGrunt* cell = NULL;
            if (key != 0) {
                CGameObject* found = NULL;
                if (world->ChildGroup()->LookupRegisteredObject(key, found) == false) {
                    return false;
                }
                if (found == NULL) {
                    return false;
                }
                cell = static_cast<CGrunt*>(found->GetLogicRecord()->UserLogic());
                if (cell == NULL) {
                    return false;
                }
            }
            m_units[owner * TM_UNITS_PER_PLAYER + i] = cell;
        }
    }

    ar->Read(m_unitCountByPlayer, sizeof(m_unitCountByPlayer));
    ar->Read(m_unitExited, sizeof(m_unitExited));
    ar->Read(m_gruntzExitedByPlayer, sizeof(m_gruntzExitedByPlayer));
    ar->Read(m_gruntzLostByPlayer, sizeof(m_gruntzLostByPlayer));

    i32 count;
    u32 ci;
    ar->Read(&count, sizeof(count));
    CByteArray* arr = &m_collectedWarpStoneFragments;
    arr->RemoveAll();
    for (ci = 0; ci < static_cast<u32>(count); ci++) {
        u8 fragment;
        ar->Read(&fragment, sizeof(fragment));
        arr->SetAtGrow(ci, fragment);
    }
    ClearSelectedUnitIds();

    ar->Read(&count, sizeof(count));
    for (ci = 0; ci < static_cast<u32>(count); ci++) {
        Coord* node = g_coordPool.Pop();
        ar->Read(node, sizeof(Coord));
        m_selectedUnitIds.AddTail(node);
    }

    for (i32 groupIndex = 0; groupIndex < SELECTION_GROUP_COUNT; groupIndex++) {
        ar->Read(&count, sizeof(count));
        for (ci = 0; ci < static_cast<u32>(count); ci++) {
            Coord* node = g_coordPool.Pop();
            ar->Read(node, sizeof(Coord));
            m_selectionGroups[groupIndex].AddTail(node);
        }
    }

    {
        i32 key;
        ar->Read(&key, sizeof(key));
        if (key != 0) {
            CWwdSpriteObject* obj =
                LookupSpriteObjectById(world->ChildGroup()->m_registeredGameObjectsById, key);
            m_cameraSprite = obj;
            if (obj == NULL) {
                return false;
            }
        }
    }

    {
        i32 key;
        ar->Read(&key, sizeof(key));
        if (key != 0) {
            CGameObject* found = NULL;
            CGameObject* looked = NULL;
            if (world->ChildGroup()->LookupRegisteredObject(key, found) != false) {
                looked = found;
            }
            if (looked == NULL) {
                return false;
            }
            CWarlord* obj = static_cast<CWarlord*>(looked->GetLogicRecord()->UserLogic());
            m_localWarlord = obj;
            if (obj == NULL) {
                return false;
            }
        } else {
            m_localWarlord = NULL;
        }
    }

    ar->Read(m_reserved274, sizeof(m_reserved274));
    m_puddles.RemoveAll();
    ar->Read(&count, sizeof(count));
    for (ci = 0; ci < static_cast<u32>(count); ci++) {
        i32 key;
        ar->Read(&key, sizeof(key));
        if (key == 0) {
            return false;
        }
        CGameObject* found = NULL;
        CGameObject* looked = NULL;
        if (world->ChildGroup()->LookupRegisteredObject(key, found) != false) {
            looked = found;
        }
        if (looked == NULL) {
            return false;
        }
        CGruntPuddle* obj = static_cast<CGruntPuddle*>(looked->GetLogicRecord()->UserLogic());
        if (obj == NULL) {
            return false;
        }
        m_puddles.AddTail(obj);
    }

    CActionOptionsMenuBar* old = m_actionOptionsMenu;
    if (old != NULL) {
        old->Clear();
        delete old;
        m_actionOptionsMenu = NULL;
    }
    b32 hasOverlay;
    ar->Read(&hasOverlay, sizeof(hasOverlay));
    if (hasOverlay != false) {
        CActionOptionsMenuBar* ov = new CActionOptionsMenuBar;
        m_actionOptionsMenu = ov;
        if (ov->Deserialize(ar) == false) {
            return false;
        }
    }

    ar->Read(&m_cameraTrackingActive, sizeof(m_cameraTrackingActive));
    ar->Read(&m_levelWarpStoneCollected, sizeof(m_levelWarpStoneCollected));
    ar->Read(&m_finishState, sizeof(m_finishState));
    ar->Read(&m_cameraTargetIdentity, sizeof(m_cameraTargetIdentity));
    ar->Read(&m_countdownActive, sizeof(m_countdownActive));
    ar->Read(&m_finishReason, sizeof(m_finishReason));
    ar->Read(&m_playerControlEnabled, sizeof(m_playerControlEnabled));
    ar->Read(&g_curPlayer, sizeof(g_curPlayer));
    ar->Read(&g_defaultGruntColorIndex, sizeof(g_defaultGruntColorIndex));
    ar->Read(&m_targetingCursorId, sizeof(m_targetingCursorId));
    ar->Read(&m_lastRecalledGroup, sizeof(m_lastRecalledGroup));
    return true;
}

RVA(0x0007b1b0, 0x12b)
b32 CTriggerMgr::HandleActionOptionsPointer(i32 x, i32 y) {
    CActionOptionsMenuBar* ov = m_actionOptionsMenu;
    m_targetingCursorId = 0;
    if (ov == NULL || ov->m_active == false) {
        return false;
    }
    CGrunt* cell = SoleSelectedGrunt();
    CPlay* world = static_cast<CPlay*>(g_gameReg->GetCurrentState());
    ActionOptionHit kind = ov->HitTestButtons(x, y);
    if (kind == ACTIONOPTION_HIT_PRIMARY) {
        PickupType alt = cell->GetEquippedToolType();
        if (alt == PICKUP_WAND) {
            g_gameReg->GetTriggerMgr()->HandleTargetSelection(
                cell->LastTilePx().m_x,
                cell->LastTilePx().m_y,
                0,
                0,
                0,
                TARGET_SELECTION_GRUNT,
                1
            );
        } else {
            i32 v = IDX(alt) + kPickupCursorIdBase;
            m_targetingCursorId = v;
            world->LoadCursorSprites(v, false);
        }
    } else if (kind == ACTIONOPTION_HIT_SECONDARY) {

        PickupType alt = cell->GetCarriedToyType();
        if (alt == PICKUP_SCROLL) {
            CGameObject* o = cell->GetSpriteObject();
            g_gameReg->GetTriggerMgr()->HandleTargetSelection(
                o->m_screenX,
                o->m_screenY,
                0,
                0,
                0,
                TARGET_SELECTION_TOY,
                1
            );
        } else if (alt != PICKUP_NONE) {
            i32 v = IDX(alt) + kPickupCursorIdBase;
            m_targetingCursorId = v;
            world->LoadCursorSprites(v, false);
        }
    }
    this->CloseActionOptionsMenu();
    this->UpdateTargetingCursor(x, y);
    return true;
}

RVA(0x0007b330, 0xc6)

b32 CTriggerMgr::SpawnExplosion(i32 x, i32 y, i32 killerPlayerIndex, i32 animationVariant) {
    CDDrawChildGroup* fac = m_world->ChildGroup();
    CWwdSpriteObject* spr =
        fac->CreateSprite(0, x, y, 0, "Explosion", WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE);
    if (spr) {
        i32 v = animationVariant;
        if (v == 0) {
            v = (rand(), 1);
        }
        CString key;
        key.Format("GAME_EXPLOSION%d", v);
        spr->SetAnimationByName(key, 0);
        spr->SetSmarts(killerPlayerIndex);
        spr->SetScore(1);
    }
    return spr != NULL;
}

// @early-stop
RVA(0x0007b440, 0x3f0)
b32 CTriggerMgr::ApplyExplosion(i32 centerX, i32 centerY, i32 radiusTiles, i32 killerPlayerIndex) {
    ApplyGruntAreaEffect(
        centerX,
        centerY,
        radiusTiles,
        GRUNT_AREA_EFFECT_EXPLODE,
        killerPlayerIndex
    );

    CPlay* root = static_cast<CPlay*>(g_gameReg->GetCurrentState());
    i32 tileCx = centerX >> TILE_SHIFT_PX;
    i32 tileCy = centerY >> TILE_SHIFT_PX;
    for (i32 tx = tileCx - radiusTiles; tx <= tileCx + radiusTiles; tx++) {
        i32 pxX = (tx << TILE_SHIFT_PX) + TILE_HALF_PX;
        for (i32 ty = tileCy - radiusTiles; ty <= tileCy + radiusTiles; ty++) {
            i32 pxY = (ty << TILE_SHIFT_PX) + TILE_HALF_PX;
            if (pxX < TILE_HALF_PX || pxY < TILE_HALF_PX) {
                continue;
            }
            if (tx >= m_world->GetLevel()->m_mainPlane->GetPlanePixelWidth()
                || ty >= m_world->GetLevel()->m_mainPlane->GetPlanePixelHeight()) {
                continue;
            }
            TileCollisionKind type = LookupTileOriginCollisionDirect(m_world->GetLevel(), tx, ty);

            if (type != TILEKIND_GAUNTLET_ROCK_A && type != TILEKIND_GAUNTLET_ROCK_B) {
                if (type == TILEKIND_GIANT_ROCK) {
                    CGiantRockLogic* gr = root->GetTileTriggers()->FindNearbyGiantRock(tx, ty);
                    if (gr == NULL) {
                        CString msg;
                        msg.Format(
                            "No giant rock logic found around: x=%d, y=%d",
                            centerX,
                            centerY
                        );
                        g_gameReg->ShowModalMessage(msg);
                        g_gameReg->ReportError(
                            IDX(TRIGERR_LOOKUP_MISS),
                            IDX(TRIGSITE_ROCK_SCAN_MISS)
                        );
                        return false;
                    }
                    gr->BreakRock();
                    root->GetTileTriggers()->RemoveIdleLogic(gr);
                    continue;
                }
                if (type != TILEKIND_GAUNTLET_BRICK_A && type != TILEKIND_GAUNTLET_BRICK_B
                    && type != TILEKIND_GAUNTLET_BRICK_C) {
                    continue;
                }
                CBrickStack* o = root->GetTileTriggers()->FindBrickStackAt(tx, ty);
                if (o->BreakTopBrick(NULL)) {
                    root->GetTileTriggers()->RemoveBrickStack(o);
                }
                continue;
            }

            CCoveredPowerupLogic* lo = static_cast<CCoveredPowerupLogic*>(
                root->GetTileTriggers()->FindLogic(CellKey(tx, ty), TRIGID_COVERED_POWERUP_26)
            );
            if (lo != NULL) {
                lo->UncoverPickup(type);
                root->GetTileTriggers()->RemoveIdleLogic(lo);
            } else {
                CGruntzMgr* reg = g_gameReg;
                if (type == TILEKIND_GAUNTLET_ROCK_A) {
                    SetMainPlaneTile(reg, tx, ty, 0x5a);
                } else {
                    SetMainPlaneTile(reg, tx, ty, 0x5b);
                }
            }

            CPoint pt(pxX, pxY);
            if (!PtInRect(g_gameReg->GetViewBounds(), pt)) {
                continue;
            }
            CWwdSpriteObject* spr = m_world->ChildGroup()->CreateSprite(
                0,
                pxX,
                pxY,
                SORTKEY_ACTOR_BEHIND,
                "Particlez",
                WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
            );
            if (spr == NULL) {
                continue;
            }
            spr->SetImageSetByName("LEVEL_ROCKBREAK");
            spr->SetAnimationByName("LEVEL_ROCKBREAK", 0);

            PlayRegistryCueIfElapsed(m_world->SoundRegistry(), "LEVEL_ROCKBREAK");
        }
    }
    return true;
}

// @early-stop
RVA(0x0007b930, 0x3e0)
b32 CTriggerMgr::ApplyGruntAreaEffect(
    i32 x,
    i32 y,
    i32 radiusTiles,
    GruntAreaEffectKind effect,
    i32 killerPlayerIndex
) {
    i32 radiusPx = radiusTiles << TILE_SHIFT_PX;
    RECT area;
    SET_RECT_XY_EXTENTS(
        area,
        x - radiusPx - GRUNT_BODY_HALF_PX,
        x + radiusPx + GRUNT_BODY_HALF_PX,
        y - radiusPx - GRUNT_BODY_HALF_PX,
        y + radiusPx + GRUNT_BODY_HALF_PX
    );
    i32 maxTileX = m_world->GetLevel()->m_mainPlane->GetTileColumns() - 2;
    i32 maxTileY = m_world->GetLevel()->m_mainPlane->GetTileRows() - 2;

    CGrunt** units = m_units;
    for (i32 playerIndex = 0; playerIndex < PLAYER_SLOT_COUNT; playerIndex++) {
        for (i32 unitIndex = 0; unitIndex < TM_UNITS_PER_PLAYER; unitIndex++, units++) {
            CGrunt* grunt = *units;
            if (grunt == NULL) {
                continue;
            }
            if (grunt->IsEntranceCommitted() == false) {
                continue;
            }
            if (grunt->IsSpawnProtected() != false) {
                continue;
            }
            i32 gruntX = grunt->GetSpriteObject()->m_screenX;
            i32 gruntY = grunt->GetSpriteObject()->m_screenY;
            i32 gruntLeft = gruntX - GRUNT_BODY_HALF_PX;
            i32 gruntTop = gruntY - GRUNT_BODY_HALF_PX;
            i32 gruntRight = gruntLeft + GRUNT_BODY_HALF_PX * 2;
            i32 gruntBottom = gruntTop + GRUNT_BODY_HALF_PX * 2;
            if (area.left <= gruntRight && area.right >= gruntLeft && area.top <= gruntBottom
                && area.bottom >= gruntTop) {
                switch (effect) {
                    case GRUNT_AREA_EFFECT_DROP:
                        if (grunt->GetPowerupType() != GRUNT_INVULNERABLE) {
                            StartUnitDeath(playerIndex, unitIndex, DEATH_DROP, killerPlayerIndex);
                        }
                        break;
                    case GRUNT_AREA_EFFECT_EXPLODE:
                        if (grunt->GetPowerupType() != GRUNT_INVULNERABLE) {
                            StartUnitDeath(
                                playerIndex,
                                unitIndex,
                                DEATH_EXPLODE,
                                killerPlayerIndex
                            );
                        }
                        break;
                    case GRUNT_AREA_EFFECT_SQUASH:
                        if (grunt->GetPowerupType() != GRUNT_INVULNERABLE) {
                            StartUnitDeath(playerIndex, unitIndex, DEATH_SQUASH, killerPlayerIndex);
                        }
                        break;
                    case GRUNT_AREA_EFFECT_TELEPORT: {
                        if (gruntX == x && gruntY == y) {
                            break;
                        }
                        b32 placed = false;
                        do {
                            i32 tileX = GetRandom(1, maxTileX);
                            i32 tileY = GetRandom(1, maxTileY);
                            if (grunt->TryTeleportToCell(tileX, tileY, false, true)) {
                                placed = true;
                                CGameObject* flashObject =
                                    g_gameReg->World()->ChildGroup()->CreateSprite(
                                        0,
                                        gruntX,
                                        gruntY,
                                        SORTKEY_OVERLAY,
                                        "LightFx",
                                        WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
                                    );
                                flashObject->GetLogicRecord()->Dispatch(flashObject);
                                (static_cast<CLightFx*>(flashObject->GetLogicRecord()->UserLogic()))
                                    ->Activate("GAME_LIGHTING_FLASH", "GAME_FLASH", 3, true);
                            }
                        } while (placed == false);
                        break;
                    }
                    case GRUNT_AREA_EFFECT_HEAL: {
                        if (gruntX == x && gruntY == y) {
                            break;
                        }
                        grunt->SetHealth(HEALTH_FULL);
                        grunt->CreateHealthSprite();
                        grunt->ArmCombatTimeout();
                        CreateLightFx(
                            g_gameReg->World()->ChildGroup(),
                            gruntX,
                            gruntY,
                            SORTKEY_OVERLAY,
                            "GAME_LIGHTING_FLASH",
                            "GAME_FLASH",
                            2,
                            true
                        );
                        break;
                    }
                    case GRUNT_AREA_EFFECT_GIVE_TOY: {
                        if (gruntX == x && gruntY == y) {
                            break;
                        }
                        PickupType toy =
                            static_cast<PickupType>(rand() % 9 + IDX(PICKUP_TOYZ_FIRST));
                        if (toy == PICKUP_SCROLL) {
                            toy = PICKUP_YOYO;
                        }
                        grunt->ApplyPickup(toy, 1, 0, 0);
                        CreateLightFx(
                            g_gameReg->World()->ChildGroup(),
                            gruntX,
                            gruntY,
                            SORTKEY_OVERLAY,
                            "GAME_LIGHTING_FLASH",
                            "GAME_FLASH",
                            7,
                            true
                        );
                        break;
                    }
                    case GRUNT_AREA_EFFECT_FREEZE: {
                        if (gruntX == x && gruntY == y) {
                            break;
                        }
                        grunt->BeginFreezeAnimation();
                        CGameObject* object = grunt->GetSpriteObject();
                        CreateLightFx(
                            g_gameReg->World()->ChildGroup(),
                            object->m_screenX,
                            object->m_screenY,
                            SORTKEY_OVERLAY,
                            "GAME_LIGHTING_FLASH",
                            "GAME_FLASH",
                            9,
                            true
                        );
                        break;
                    }
                }
            }
        }
    }
    return true;
}

RVA(0x0007be10, 0x34)
void CTriggerMgr::CancelTargeting() {
    CPlay* world = static_cast<CPlay*>(g_gameReg->GetCurrentState());
    if (m_targetingCursorId == 0 && world->m_cursorTargetValid == false) {
        return;
    }
    world->LoadCursorSprites(0, false);
    m_targetingCursorId = 0;
}

// @early-stop
RVA(0x0007be60, 0x21e)
b32 CTriggerMgr::ResurrectGruntsInArea(i32 centerX, i32 centerY, i32 radiusTiles) {
    i32 centerTileX = centerX >> TILE_SHIFT_PX;
    i32 centerTileY = centerY >> TILE_SHIFT_PX;
    CRect rect(
        centerTileX - radiusTiles,
        centerTileY - radiusTiles,
        centerTileX + radiusTiles,
        centerTileY + radiusTiles
    );

    POSITION pos = GetPuddleHeadPosition();
    while (pos != NULL) {
        POSITION cur = pos;
        CGruntPuddle* puddle = GetNextPuddle(pos);
        if (puddle->IsPending() != false) {
            continue;
        }
        i32 tileX = puddle->GetTileX();
        i32 tileY = puddle->GetTileY();
        CPoint pt(tileX, tileY);
        if (!rect.PtInRect(pt)) {
            continue;
        }

        i32 playerIndex = puddle->GetPlayerIndex();
        GruntzPlayer* player = &g_gameReg->GetPlayer(playerIndex);
        i32 aiType = 0;
        b32 resurrected = false;
        i32 aiRadius = 0;

        if (g_gameReg->GetGameMode() == GAMEMODE_QUESTZ) {
            if (player->IsHumanControlled() == false) {
                aiType = g_buteMgr.GetInt("Grunt", "RessurectAIType");
                aiRadius = g_buteMgr.GetInt("Grunt", "RessurectAIRadius");
            }
            if (SpawnGrunt(
                    playerIndex,
                    (tileX << TILE_SHIFT_PX) + TILE_HALF_PX,
                    (tileY << TILE_SHIFT_PX) + TILE_HALF_PX,
                    0x186a0,
                    GRUNT_ENTRANCE_RESURRECT,
                    puddle->GetColorIndex(),
                    0,
                    0,
                    aiType,
                    aiRadius,
                    0,
                    0,
                    NULL
                )
                != -1) {
                resurrected = true;
            }
        } else if (player->IsActive() != false && player->HasDropped() == false
                   && player->IsEliminated() == false) {
            if (player->IsHumanControlled() != false) {
                if (SpawnGrunt(
                        playerIndex,
                        (tileX << TILE_SHIFT_PX) + TILE_HALF_PX,
                        (tileY << TILE_SHIFT_PX) + TILE_HALF_PX,
                        0x186a0,
                        GRUNT_ENTRANCE_RESURRECT,
                        puddle->GetColorIndex(),
                        0,
                        0,
                        0,
                        0,
                        0,
                        0,
                        NULL
                    )
                    != -1) {
                    resurrected = true;
                }
            } else if (player->GetBattlezAiController()->TryResurrectGruntAt(tileX, tileY)
                       != false) {
                resurrected = true;
            }
        }

        if (resurrected) {
            puddle->SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));

            RemovePuddleAt(cur);
            CreateLightFx(
                g_gameReg->World()->ChildGroup(),
                (tileX << TILE_SHIFT_PX) + TILE_HALF_PX,
                (tileY << TILE_SHIFT_PX) + TILE_HALF_PX,
                SORTKEY_OVERLAY,
                "GAME_LIGHTING_FLASH",
                "GAME_FLASH",
                8,
                true
            );
        }
    }
    return true;
}

RVA(0x0007c110, 0x166)
b32 CTriggerMgr::ConvertGrunt(
    i32 srcPlayerIndex,
    i32 srcUnitIndex,
    i32 dstPlayerIndex,
    i32 colorIndex
) {
    CGrunt* sourceGrunt = UnitAt(srcPlayerIndex, srcUnitIndex);
    i32 freeUnitIndex = 0;
    i32 dstBaseIndex = dstPlayerIndex * TM_UNITS_PER_PLAYER;
    while (UnitAt(dstPlayerIndex, freeUnitIndex) != NULL) {
        if (freeUnitIndex >= TM_UNITS_PER_PLAYER) {
            return false;
        }
        freeUnitIndex++;
    }
    if (freeUnitIndex >= TM_UNITS_PER_PLAYER) {
        return false;
    }
    CGameObject* sourceObject = sourceGrunt->GetSpriteObject();
    DECLARE_SNAPPED_SCREEN_PIXEL_PAIR(sourceObject, spawnX, spawnY)
    PickupType toolType = EQUIPPED_TOOL_TERNARY_GT(sourceGrunt);
    PickupType carriedToyType = sourceGrunt->GetCarriedToyType();
    this->StartUnitDeath(srcPlayerIndex, srcUnitIndex, DEATH_DROP, dstPlayerIndex);
    CDDrawChildGroup* spriteGroup = m_world->ChildGroup();
    CWwdSpriteObject* sprite =
        spriteGroup
            ->CreateSprite(0, spawnX, spawnY, 0x186a0, "Grunt", WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE);
    if (sprite == NULL) {
        return false;
    }
    sprite->GetLogicRecord()->Dispatch(sprite);

    CGrunt* convertedGrunt = static_cast<CGrunt*>(sprite->GetLogicRecord()->UserLogic());

    if (convertedGrunt->Place(
            this,
            dstPlayerIndex,
            freeUnitIndex,
            static_cast<PickupType>(colorIndex),
            toolType,
            carriedToyType,
            AI_NONE,
            0,
            0,
            0,
            NULL,
            GRUNT_ENTRANCE_NONE
        )
        == false) {
        convertedGrunt->SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
        return false;
    }
    m_units[dstBaseIndex + freeUnitIndex] = convertedGrunt;
    m_unitCountByPlayer[dstPlayerIndex] += 1;
    m_unitExited[dstBaseIndex + freeUnitIndex] = false;
    return true;
}

RVA(0x0007c2e0, 0xb5)
b32 CTriggerMgr::SetRandomGruntColors(i32 skipPlayerIndex, b32 enable) {
    for (i32 playerIndex = 0; playerIndex < PLAYER_SLOT_COUNT; playerIndex++) {
        if (playerIndex != skipPlayerIndex) {
            for (i32 unitIndex = 0; unitIndex < TM_UNITS_PER_PLAYER; unitIndex++) {
                CGrunt* grunt = UnitAt(playerIndex, unitIndex);
                if (grunt != NULL) {
                    if (enable != false) {
                        i32 colorIndex = GetRandom(TINT_COUNT - 1);
                        if (grunt->m_savedColorIndex == -1) {
                            grunt->m_savedColorIndex = IDX(grunt->GetColorIndex());
                        }
                        grunt->SetColorIndex(colorIndex);
                        (static_cast<CPlay*>(g_gameReg->GetCurrentState()))
                            ->SetRandomColorsCurse(true);
                    } else if (grunt->m_savedColorIndex != -1) {
                        grunt->SetColorIndex(grunt->m_savedColorIndex);
                        grunt->m_savedColorIndex = -1;
                    }
                }
            }
        }
    }
    return true;
}

// @early-stop
RVA(0x0007c3d0, 0x1d0)
void CTriggerMgr::BeginLevelFinish(FinishLevelReason reason) {
    switch (reason) {
        case FINISH_REASON_WARPSTONE_EXIT:
            if (m_finishState != FINISH_STATE_DEFEAT) {
                SoundCue* p = m_world->SoundRegistry()->FindCue("GAME_FINISHLEVEL");
                StartFinishDelay(p->GetSound()->GetDurationMs() + 500);
                PlayRegistryCueIfElapsed(m_world->SoundRegistry(), "GAME_FINISHLEVEL");
                m_finishState = FINISH_STATE_VICTORY;
                m_playerControlEnabled = false;
                m_finishReason = reason;
                return;
            }
            break;
        case FINISH_REASON_WARPSTONE_RESET:
            m_finishState = FINISH_STATE_DEFEAT;
            StartFinishDelay(3000);
            break;
        case FINISH_REASON_BATTLEZ_VICTORY:
            m_finishState = FINISH_STATE_VICTORY;
            StartFinishDelay(3000);
            break;
        case FINISH_REASON_TIME_EXPIRED:
            m_finishState = FINISH_STATE_DEFEAT;
            StartFinishDelay(3000);
            break;
        case FINISH_REASON_NO_GRUNTZ_REMAIN:
            if (m_finishState == FINISH_STATE_ACTIVE) {
                m_finishState = FINISH_STATE_DEFEAT;
                if (m_localWarlord != NULL) {
                    m_localWarlord->ResolveDeathAnimation();
                }
            }
            StartFinishDelay(3000);
            break;
        case FINISH_REASON_BATTLEZ_DEFEAT:
            m_finishState = FINISH_STATE_DEFEAT;
            StartFinishDelay(3000);
            break;
        default:
            return;
    }
    m_playerControlEnabled = false;
    m_finishReason = reason;
}

RVA(0x0007c620, 0x500)
b32 CTriggerMgr::SpawnPickup(
    PickupType pickupType,
    i32 x,
    i32 y,
    i32 faceDirection,
    i32 warpstoneVariant,
    i32 damage
) {
    if (pickupType == PICKUP_NONE) {
        return false;
    }

    CString imageSetName;
    switch (pickupType) {
        case PICKUP_BOMB:
            imageSetName = "GAME_INGAMEICONZ_TOOLZ_BOMBZ";
            break;
        case PICKUP_BOOMERANG:
            imageSetName = "GAME_INGAMEICONZ_TOOLZ_BOOMERANGZ";
            break;
        case PICKUP_BRICK:
            imageSetName = "GAME_INGAMEICONZ_TOOLZ_BRICKZ";
            break;
        case PICKUP_CLUB:
            imageSetName = "GAME_INGAMEICONZ_TOOLZ_CLUBZ";
            break;
        case PICKUP_GAUNTLETZ:
            imageSetName = "GAME_INGAMEICONZ_TOOLZ_GAUNTLETZ";
            break;
        case PICKUP_GLOVEZ:
            imageSetName = "GAME_INGAMEICONZ_TOOLZ_GLOVEZ";
            break;
        case PICKUP_GOOBER:
            imageSetName = "GAME_INGAMEICONZ_TOOLZ_GOOBERZ";
            break;
        case PICKUP_GRAVITYBOOTZ:
            imageSetName = "GAME_INGAMEICONZ_TOOLZ_GRAVITYBOOTZ";
            break;
        case PICKUP_GUNHAT:
            imageSetName = "GAME_INGAMEICONZ_TOOLZ_GUNHATZ";
            break;
        case PICKUP_NERFGUN:
            imageSetName = "GAME_INGAMEICONZ_TOOLZ_NERFGUNZ";
            break;
        case PICKUP_ROCK:
            imageSetName = "GAME_INGAMEICONZ_TOOLZ_ROCKZ";
            break;
        case PICKUP_SHIELD:
            imageSetName = "GAME_INGAMEICONZ_TOOLZ_SHIELDZ";
            break;
        case PICKUP_SHOVEL:
            imageSetName = "GAME_INGAMEICONZ_TOOLZ_SHOVELZ";
            break;
        case PICKUP_SPRING:
            imageSetName = "GAME_INGAMEICONZ_TOOLZ_SPRINGZ";
            break;
        case PICKUP_SPY:
            imageSetName = "GAME_INGAMEICONZ_TOOLZ_SPYZ";
            break;
        case PICKUP_SWORD:
            imageSetName = "GAME_INGAMEICONZ_TOOLZ_SWORDZ";
            break;
        case PICKUP_TIMEBOMB:
            imageSetName = "GAME_INGAMEICONZ_TOOLZ_TIMEBOMBZ";
            break;
        case PICKUP_TOOB:
            imageSetName = "GAME_INGAMEICONZ_TOOLZ_TOOBZ";
            break;
        case PICKUP_WAND:
            imageSetName = "GAME_INGAMEICONZ_TOOLZ_WANDZ";
            break;
        case PICKUP_WARPSTONE:
            if (g_gameReg->GetGameMode() == GAMEMODE_QUESTZ) {

                CState* state = g_gameReg->GetCurrentState();
                CString levelKey;
                levelKey.Format("Level%i", state->m_levelIndex);
                imageSetName.Format(
                    "GAME_INGAMEICONZ_TOOLZ_WARPSTONEZ%i",
                    g_buteMgr.GetInt("WarpStone", static_cast<const char*>(levelKey))
                );
            } else {
                imageSetName.Format("GAME_INGAMEICONZ_TOOLZ_WARPSTONEZ%i", warpstoneVariant);
            }
            break;
        case PICKUP_WELDER:
            imageSetName = "GAME_INGAMEICONZ_TOOLZ_WELDERZ";
            break;
        case PICKUP_WINGZ:
            imageSetName = "GAME_INGAMEICONZ_TOOLZ_WINGZ";
            break;
        case PICKUP_BABYWALKER:
            imageSetName = "GAME_INGAMEICONZ_TOYZ_BABYWALKERZ";
            break;
        case PICKUP_BEACHBALL:
            imageSetName = "GAME_INGAMEICONZ_TOYZ_BEACHBALLZ";
            break;
        case PICKUP_BIGWHEEL:
            imageSetName = "GAME_INGAMEICONZ_TOYZ_BIGWHEELZ";
            break;
        case PICKUP_GOKART:
            imageSetName = "GAME_INGAMEICONZ_TOYZ_GOKARTZ";
            break;
        case PICKUP_JACKINTHEBOX:
            imageSetName = "GAME_INGAMEICONZ_TOYZ_JACKINTHEBOXZ";
            break;
        case PICKUP_JUMPROPE:
            imageSetName = "GAME_INGAMEICONZ_TOYZ_JUMPROPEZ";
            break;
        case PICKUP_POGOSTICK:
            imageSetName = "GAME_INGAMEICONZ_TOYZ_POGOSTICKZ";
            break;
        case PICKUP_SCROLL:
            imageSetName = "GAME_INGAMEICONZ_TOYZ_SCROLLZ";
            break;
        case PICKUP_SQUEAKTOY:
            imageSetName = "GAME_INGAMEICONZ_TOYZ_SQUEAKTOYZ";
            break;
        case PICKUP_YOYO:
            imageSetName = "GAME_INGAMEICONZ_TOYZ_YOYOZ";
            break;
        case PICKUP_MEGAPHONE:
            imageSetName = "GAME_INGAMEICONZ_POWERUPZ_MEGAPHONEZ";
            break;
        case PICKUP_HEALTH1:
            imageSetName = "GAME_INGAMEICONZ_POWERUPZ_HEALTH1";
            break;
        case PICKUP_HEALTH2:
            imageSetName = "GAME_INGAMEICONZ_POWERUPZ_HEALTH2";
            break;
        case PICKUP_HEALTH3:
            imageSetName = "GAME_INGAMEICONZ_POWERUPZ_HEALTH3";
            break;
        case PICKUP_CONVERSION:
            imageSetName = "GAME_INGAMEICONZ_POWERUPZ_CONVERSION";
            break;
        case PICKUP_DEATHTOUCH:
            imageSetName = "GAME_INGAMEICONZ_POWERUPZ_DEATHTOUCH";
            break;
        case PICKUP_GHOST:
            imageSetName = "GAME_INGAMEICONZ_POWERUPZ_GHOST";
            break;
        case PICKUP_INVULNERABILITY:
            imageSetName = "GAME_INGAMEICONZ_POWERUPZ_INVULNERABILITY";
            break;
        case PICKUP_REACTIVEARMOR:
            imageSetName = "GAME_INGAMEICONZ_POWERUPZ_REACTIVEARMOR";
            break;
        case PICKUP_ROIDZ:
            imageSetName = "GAME_INGAMEICONZ_POWERUPZ_ROIDZ";
            break;
        case PICKUP_SUPERSPEED:
            imageSetName = "GAME_INGAMEICONZ_POWERUPZ_SUPERSPEED";
            break;
        case PICKUP_W:
            imageSetName = "GAME_INGAMEICONZ_SECRETW";
            break;
        case PICKUP_A:
            imageSetName = "GAME_INGAMEICONZ_SECRETA";
            break;
        case PICKUP_R:
            imageSetName = "GAME_INGAMEICONZ_SECRETR";
            break;
        case PICKUP_P:
            imageSetName = "GAME_INGAMEICONZ_SECRETP";
            break;
        case PICKUP_STOPWATCH:
            imageSetName = "GAME_INGAMEICONZ_POWERUPZ_STOPWATCH";
            break;
        case PICKUP_COIN:
            imageSetName = "GAME_INGAMEICONZ_POWERUPZ_COIN";
            break;
        case PICKUP_COVEREDTIMEBOMB: {
            CGameObject* timeBomb = g_gameReg->World()->ChildGroup()->CreateSprite(
                0,
                x,
                y,
                SORTKEY_PROJECTILE,
                "TimeBomb",
                WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
            );
            if (timeBomb) {
                timeBomb->SetDamage(g_buteMgr.GetDword("Powerupz", "CoveredTimeBombTime", 0x7d0));
            }
            return timeBomb != NULL;
        }
        default:
            return false;
    }

    CWwdSpriteObject* pickup = g_gameReg->World()->ChildGroup()->CreateSprite(
        0,
        x,
        y,
        SORTKEY_INGAME_INFO,
        "InGameIcon",
        WWD_GAME_OBJECT_FLAGS_WORLD_SPRITE
    );
    if (!pickup) {
        return false;
    }
    pickup->SetImageSetByName(imageSetName);
    pickup->SetDamage(damage);
    pickup->SetScore(0);
    pickup->SetPoints(0);
    pickup->SetSmarts(0);
    pickup->SetPowerup(0);
    pickup->SetHealth(0);
    pickup->m_direction = 0;
    pickup->m_faceDirection = faceDirection;
    return true;
}

RVA(0x0007cc60, 0xa7)
b32 CTriggerMgr::SaveSelectionGroup(i32 idx) {
    POSITION pos = m_selectionGroups[idx].GetHeadPosition();
    while (pos != NULL) {
        Coord* payload = static_cast<Coord*>(m_selectionGroups[idx].GetNext(pos));
        if (payload != NULL) {
            g_coordPool.Push(payload);
        }
    }
    m_selectionGroups[idx].RemoveAll();
    pos = m_selectedUnitIds.GetHeadPosition();
    while (pos != NULL) {
        Coord* src = static_cast<Coord*>(m_selectedUnitIds.GetNext(pos));
        Coord* dst = g_coordPool.Pop();
        *dst = *src;
        m_selectionGroups[idx].AddTail(dst);
    }
    m_lastRecalledGroup = -1;
    return true;
}

RVA(0x0007cd40, 0x18f)
b32 CTriggerMgr::RecallSelectionGroup(i32 slot) {
    ClearSelection();
    CActionOptionsMenuBar* ov = m_actionOptionsMenu;
    if (ov != NULL && ov->IsActive() != false) {
        CloseActionOptionsMenu();
    }
    POSITION pos = m_selectionGroups[slot].GetHeadPosition();
    if (pos == NULL) {
        m_lastRecalledGroup = -1;
        return false;
    }

    RECT bbox;
    bbox.right = 0;
    bbox.bottom = 0;
    CLevelPlane* grid = g_gameReg->World()->GetLevel()->m_mainPlane;
    bbox.left = grid->GetPlanePixelWidth() - 1;
    bbox.top = grid->GetPlanePixelHeight() - 1;
    do {
        POSITION cur = pos;
        Coord* payload = static_cast<Coord*>(m_selectionGroups[slot].GetNext(pos));
        CGrunt* cell = UnitAt(payload->m_x, payload->m_y);
        if (cell != NULL) {
            SelectUnit(payload->m_x, payload->m_y, true, false);
            if (m_lastRecalledGroup == slot) {
                CGameObject* disp = cell->GetSpriteObject();
                i32 x = disp->m_screenX;
                i32 y = disp->m_screenY;
                bbox.left = min(x, bbox.left);
                bbox.right = max(x, bbox.right);
                bbox.top = min(y, bbox.top);
                bbox.bottom = max(y, bbox.bottom);
            }
        } else {
            g_coordPool.Push(payload);
            m_selectionGroups[slot].RemoveAt(cur);
        }
    } while (pos != NULL);
    if (m_lastRecalledGroup == slot) {
        (static_cast<CPlay*>(g_gameReg->GetCurrentState()))
            ->SetCameraPosition(
                bbox.left + (bbox.right - bbox.left) / 2,
                bbox.top + (bbox.bottom - bbox.top) / 2
            );
        m_lastRecalledGroup = -1;
        return true;
    }
    m_lastRecalledGroup = slot;
    return true;
}

RVA(0x0007cf40, 0x12e)
b32 CTriggerMgr::CenterOnGroup(b32 trackUnit) {
    POSITION pos = m_selectedUnitIds.GetHeadPosition();
    if (pos == NULL) {
        return false;
    }
    RECT bbox;
    i32 count = 0;
    CLevelPlane* dims = g_gameReg->World()->GetLevel()->m_mainPlane;
    bbox.left = dims->GetPlanePixelWidth() - 1;
    bbox.top = dims->GetPlanePixelHeight() - 1;
    bbox.right = 0;
    bbox.bottom = 0;
    do {
        Coord* k = static_cast<Coord*>(m_selectedUnitIds.GetNext(pos));
        CGrunt* cell = UnitAt(k->m_x, k->m_y);
        if (cell != NULL) {
            count++;
            CGameObject* g = cell->GetSpriteObject();
            i32 gx = g->m_screenX;
            i32 gy = g->m_screenY;
            bbox.left = min(gx, bbox.left);
            bbox.right = max(gx, bbox.right);
            bbox.top = min(gy, bbox.top);
            bbox.bottom = max(gy, bbox.bottom);
        }
    } while (pos != NULL);
    i32 cy = bbox.top + (bbox.bottom - bbox.top) / 2;
    i32 cx = bbox.left + (bbox.right - bbox.left) / 2;
    (static_cast<CPlay*>(g_gameReg->GetCurrentState()))->SetCameraPosition(cx, cy);
    if (trackUnit != false && count == 1) {
        CGrunt* cell2 = SoleSelectedGrunt();
        if (cell2 != NULL) {
            i32 playerIndex = cell2->GetPlayerIndex();
            i32 unitIndex = cell2->GetUnitIndex();
            if (IsUnitSelected(playerIndex, unitIndex)) {
                SetCameraTarget(playerIndex, unitIndex);
            }
        }
    }
    return true;
}

RVA(0x0007d0c0, 0x57)
void CTriggerMgr::ClearSelectionGroups() {
    for (i32 groupIndex = 0; groupIndex < SELECTION_GROUP_COUNT; groupIndex++) {
        POSITION pos = m_selectionGroups[groupIndex].GetHeadPosition();
        while (pos != NULL) {
            Coord* payload = static_cast<Coord*>(m_selectionGroups[groupIndex].GetNext(pos));
            if (payload != NULL) {
                g_coordPool.Push(payload);
            }
        }
        m_selectionGroups[groupIndex].RemoveAll();
    }
    m_lastRecalledGroup = -1;
}

RVA(0x0007d140, 0x61)
b32 CTriggerMgr::StartPlayerVictorySequence(i32 playerIndex) {
    for (i32 unitIndex = 0; unitIndex < TM_UNITS_PER_PLAYER; unitIndex++) {
        CGrunt* unit = UnitAt(playerIndex, unitIndex);
        if (unit != NULL && unit->IsDeathAnimationStarted() == false) {
            unit->StartExitAnimation();
        }
    }
    if (playerIndex == g_curPlayer) {
        m_playerControlEnabled = false;
    }
    (static_cast<CPlay*>(g_gameReg->GetCurrentState()))->CancelCursorAction();
    return true;
}

RVA(0x0007d1d0, 0x9d)
i32 CTriggerMgr::NearestOtherPlayerUnitDistSq(i32 skipPlayerIndex, i32 px, i32 py) {
    i32 tx = px >> TILE_SHIFT_PX;
    i32 ty = py >> TILE_SHIFT_PX;
    i32 best = INT_MAX;
    for (i32 playerIndex = 0; playerIndex < PLAYER_SLOT_COUNT; playerIndex++) {
        if (playerIndex != skipPlayerIndex) {
            for (i32 unitIndex = 0; unitIndex < TM_UNITS_PER_PLAYER; unitIndex++) {
                CGrunt* g = UnitAt(playerIndex, unitIndex);
                if (g != NULL && g->IsEntranceCommitted() != false) {
                    CGameObject* o = g->GetSpriteObject();
                    i32 dx = (o->m_screenX >> TILE_SHIFT_PX) - tx;
                    i32 dy = (o->m_screenY >> TILE_SHIFT_PX) - ty;
                    i32 d = abs(SquaredDistance(dx, dy));
                    best = min(d, best);
                }
            }
        }
    }
    return best;
}

RVA(0x0007d2a0, 0x64)
i32 CTriggerMgr::GetUnitSelectionGroupMarker(i32 playerIndex, i32 unitIndex) {
    if (playerIndex != g_curPlayer) {
        return 0;
    }
    i32 marker = 0;
    for (i32 groupIndex = 0; groupIndex < SELECTION_GROUP_COUNT; groupIndex++) {
        POSITION pos = m_selectionGroups[groupIndex].GetHeadPosition();
        while (pos != NULL) {
            Coord* payload = static_cast<Coord*>(m_selectionGroups[groupIndex].GetNext(pos));
            if (payload->m_x == playerIndex && payload->m_y == unitIndex) {
                if (marker != 0) {
                    return SELECTION_GROUP_MARKER_MULTIPLE;
                }
                marker = groupIndex;
            }
        }
    }
    return marker;
}

RVA(0x0007d330, 0xd3)
void CTriggerMgr::DestroyAllAnims() {
    for (i32 playerIndex = 0; playerIndex < PLAYER_SLOT_COUNT; playerIndex++) {
        for (i32 unitIndex = 0; unitIndex < TM_UNITS_PER_PLAYER; unitIndex++) {
            CGrunt* grunt = UnitAt(playerIndex, unitIndex);
            if (grunt != NULL) {
                grunt->DestroyAnims();
            }
        }
    }

    CDDrawChildGroup* children = m_world->ChildGroup();
    POSITION pos = children->GetHeadPosition();
    while (pos != NULL) {
        CGameObject* obj = children->NextChild(pos);
        if (obj != NULL) {
            CLogicRecord* record = obj->GetLogicRecord();

            if (record->GetDispatch() == DispatchProjectileLogic) {
                (static_cast<CProjectile*>(record->UserLogic()))->m_sound = NULL;
            }
        }
    }

    SoundBuffer* rollingballSound = m_rollingballLoop;
    if (rollingballSound != NULL) {
        rollingballSound->Stop();
        m_rollingballLoop = NULL;
    }
    SoundBuffer* teleportSound = m_teleportLoop;
    if (teleportSound != NULL) {
        teleportSound->Stop();
        m_teleportLoop = NULL;
    }
    CState* state = g_gameReg->PickPausedThenPlayState();
    if (state != NULL) {
        CStatusBarMgr* sub = (static_cast<CPlay*>(state))->m_statusBar;
        if (sub != NULL) {
            SoundBuffer* destructWarningSound = sub->m_destructWarningSound;
            if (destructWarningSound != NULL) {
                destructWarningSound->Stop();
                sub->m_destructWarningSound = NULL;
            }
        }
    }
}

RVA(0x0007d450, 0x112)
b32 CTriggerMgr::ToggleToolTargeting() {
    if (m_targetingCursorId != 0) {
        m_targetingCursorId = 0;
        (static_cast<CPlay*>(g_gameReg->GetCurrentState()))->LoadCursorSprites(0, false);
        return false;
    }
    m_targetingCursorId = 0;

    CGrunt* cell = SoleSelectedGrunt();
    if (cell != NULL && cell->GetPlayerIndex() == g_curPlayer) {
        if (cell->CanShowStamina() == false) {
            CloseActionOptionsMenu();
        } else {
            PickupType v = cell->GetEquippedToolType();
            if (v == PICKUP_WAND) {
                g_gameReg->GetTriggerMgr()->HandleTargetSelection(
                    cell->LastTilePx().m_x,
                    cell->LastTilePx().m_y,
                    0,
                    0,
                    0,
                    TARGET_SELECTION_GRUNT,
                    1
                );
            } else {
                m_targetingCursorId = IDX(v) + kPickupCursorIdBase;
                (static_cast<CPlay*>(g_gameReg->GetCurrentState()))
                    ->LoadCursorSprites(IDX(v) + kPickupCursorIdBase, false);
            }
            CloseActionOptionsMenu();
        }
    }
    return true;
}

RVA(0x0007d5c0, 0xdc)
b32 CTriggerMgr::ToggleToyTargeting() {
    if (m_targetingCursorId != 0) {
        m_targetingCursorId = 0;
        (static_cast<CPlay*>(g_gameReg->GetCurrentState()))->LoadCursorSprites(0, false);
        return false;
    }
    m_targetingCursorId = 0;
    CGrunt* cell = SoleSelectedGrunt();
    if (cell != NULL && cell->GetPlayerIndex() == g_curPlayer) {
        if (cell->GetActivePickupType() >= PICKUP_TOYZ_FIRST) {
            CloseActionOptionsMenu();
        } else {
            PickupType kind = cell->GetCarriedToyType();
            if (kind == PICKUP_SCROLL) {
                CGameObject* o = cell->GetSpriteObject();
                g_gameReg->GetTriggerMgr()->HandleTargetSelection(
                    o->m_screenX,
                    o->m_screenY,
                    0,
                    0,
                    0,
                    TARGET_SELECTION_TOY,
                    1
                );
            } else if (kind != PICKUP_NONE) {
                m_targetingCursorId = IDX(kind) + kPickupCursorIdBase;
                (static_cast<CPlay*>(g_gameReg->GetCurrentState()))
                    ->LoadCursorSprites(IDX(kind) + kPickupCursorIdBase, false);
            }
            CloseActionOptionsMenu();
        }
    }
    return true;
}

RVA(0x0007d6e0, 0xea)
b32 CTriggerMgr::EnqueueSelectedStop() {
    if (m_playerControlEnabled == false) {
        return false;
    }

    u8 unitIndices[0x80];
    u8 count = 0;
    char playerIndex;
    POSITION pos = m_selectedUnitIds.GetHeadPosition();
    if (pos != NULL) {
        i32 localPlayerIndex = g_curPlayer;
        do {
            Coord* identity = static_cast<Coord*>(m_selectedUnitIds.GetNext(pos));

            CGrunt* grunt = UnitAt(identity->m_x, identity->m_y);
            playerIndex = static_cast<char>(identity->m_x);
            if (grunt->GetPlayerIndex() == localPlayerIndex && grunt->IsBusy() == false) {
                unitIndices[count] = static_cast<u8>(identity->m_y);
                count++;
            }
        } while (pos != NULL);
    }
    if (count == 1) {
        g_gameReg->GetCommandMgr()->EnqueueSingle(
            true,
            playerIndex,
            static_cast<char>(unitIndices[0]),
            static_cast<char>(IDX(PLAYERCMD_STOP)),
            0,
            0,
            0,
            0
        );
    } else {
        g_gameReg->GetCommandMgr()->EnqueueMulti(
            true,
            playerIndex,
            count,
            unitIndices,
            static_cast<char>(IDX(PLAYERCMD_STOP)),
            0,
            0,
            0
        );
    }
    return true;
}
