#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/Projectile.h>

#include <ButeMgr/ButeMgr.h>
#include <DDrawMgr/DDrawChildGroup.h>
#include <DDrawMgr/DDrawSurfaceMgr.h>
#include <Dsndmgr/SoundBuffer.h>
#include <Globals.h>
#include <Gruntz/ActName.h>
#include <Gruntz/ActNameRegistry.h>
#include <Gruntz/ActReg.h>
#include <Gruntz/ActRegistry.h>
#include <Gruntz/AniAdvanceCursor.h>
#include <Gruntz/AniAdvanceCursorInline.h>
#include <Gruntz/AniElement.h>
#include <Gruntz/AnimationRegistry.h>
#include <Gruntz/Boomerang.h>
#include <Gruntz/Brickz.h>
#include <Gruntz/CoordPool.h>
#include <Gruntz/FrameClock.h>
#include <Gruntz/GameLevel.h>
#include <Gruntz/GameObjectLogicTypes.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/Grunt.h>
#include <Gruntz/GruntCoordRecycleMacros.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntMovementInline.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/HaznColl.h>
#include <Gruntz/LevelArea.h>
#include <Gruntz/LightFx.h>
#include <Gruntz/LightFxColor.h>
#include <Gruntz/LogicEventDispatch.h>
#include <Gruntz/LogicRecordHandler.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/MapCellFlags.h>
#include <Gruntz/MapCellInline.h>
#include <Gruntz/Particlez.h>
#include <Gruntz/PickupType.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/SerialCounter.h>
#include <Gruntz/SerialRefLookup.h>
#include <Gruntz/SerialWorkerRefMacros.h>
#include <Gruntz/SortKeyLayer.h>
#include <Gruntz/SoundCue.h>
#include <Gruntz/SoundCueRegistry.h>
#include <Gruntz/Sprite.h>
#include <Gruntz/SpriteStateFlags.h>
#include <Gruntz/State.h>
#include <Gruntz/StaticHazard.h>
#include <Gruntz/TimeBomb.h>
#include <Gruntz/TriggerMgr.h>
#include <Gruntz/TriggerMgrRecords.h>
#include <Gruntz/TypeKeyColl.h>
#include <Gruntz/UserLogic.h>
#include <Gruntz/WapSerializationInline.h>
#include <Ints.h>
#include <Io/FileMem.h>
#include <RectMacros.h>
#include <Utils/MapTyped.h>
#include <Utils/Square.h>
#include <Wap32/TileGeometry.h>
#include <Wwd/MoveMode.h>
#include <ZTools/BitSet.h>
#include <ZTools/ZDArray.h>

#include <math.h>
#include <stdlib.h>
#include <string.h>

inline void CProjectile::StopSound() {
    if (m_sound != NULL) {
        m_sound->Stop();
        m_sound = NULL;
    }
}

inline void CProjectile::SetFlightAnimation(i32 index) {
    if (m_wwdObject->GetAnimationCursor().GetAnimation() != m_animations[index]) {
        SwitchAnimation(m_animations[index]);
        if (m_shadow != NULL) {
            m_shadow->GetAnimationCursor().SetAnimation(m_animations[index]);
        }
    }
}

RVA(0x000de8a0, 0xf4)
i32 DispatchProjectileLogic(CGameObject* owner) {
    LOGIC_RECORD_DISPATCH(CProjectile)
}

RVA(0x000de9e0, 0xf4)
i32 DispatchBoomerangLogic(CGameObject* owner) {
    LOGIC_RECORD_DISPATCH(CBoomerang)
}

RVA(0x000deb20, 0xf1)
i32 DispatchTimeBombLogic(CGameObject* owner) {
    LOGIC_RECORD_DISPATCH(CTimeBomb)
}

RVA(0x000dec60, 0x255)
CProjectile::CProjectile(CGameObject* owner) : CMovingLogic(owner), CWapX(owner) {
    SetObjectFlags(WWD_GAME_OBJECT_FLAGS_CULL_SOUND_ALWAYS_ACTIVE);
    Hide();
    m_object->SetSortKey(SORTKEY_ACTOR);
    memset(m_animations, 0, sizeof(m_animations));
    m_sound = NULL;
    m_shadow = NULL;
}

RVA(0x000def60, 0xbc)
CProjectile::~CProjectile() {
    StopSound();
    for (POSITION pos = m_hitList.GetHeadPosition(); pos != NULL;) {
        Coord* hitGrunt = static_cast<Coord*>(m_hitList.GetNext(pos));
        if (hitGrunt != NULL) {
            g_coordPool.Push(hitGrunt);
        }
    }
    m_hitList.RemoveAll();
}

RVA(0x000df050, 0x6ed)
b32 CProjectile::LaunchProjectile(
    PickupType weaponType,
    i32 sourcePlayerIndex,
    i32 sourceUnitIndex,
    i32 targetPxX,
    i32 targetPxY,
    i32 sourcePxX,
    i32 sourcePxY
) {
    CString key;
    m_sourcePlayerIndex = sourcePlayerIndex;
    m_sourceUnitIndex = sourceUnitIndex;
    m_weaponType = weaponType;
    m_targetPxX = (targetPxX & ~TILE_MASK_PX) + TILE_HALF_PX;
    m_targetPxY = (targetPxY & ~TILE_MASK_PX) + TILE_HALF_PX;
    m_sourcePxX = sourcePxX;
    m_sourcePxY = sourcePxY;

    double dx = static_cast<double>(m_targetPxX) - m_object->m_screenX;
    double dy = static_cast<double>(m_targetPxY) - m_object->m_screenY;
    i32 tileCount = 1;

    switch (weaponType) {
        case PICKUP_ROCK:
            key = "GRUNTZ_ROCKGRUNT_PROJECTILE";
            m_timePerTile = g_buteMgr.GetDword("Projectile", "RockProjectileTimePerTile", 3000);
            m_isArcing = true;
            break;
        case PICKUP_GUNHAT:
            key = "GRUNTZ_GUNHATGRUNT_PROJECTILE";
            m_timePerTile = g_buteMgr.GetDword("Projectile", "GunhatProjectileTimePerTile", 3000);
            m_isArcing = true;
            break;
        case PICKUP_BOOMERANG:
            key = "GRUNTZ_BOOMERANGGRUNT_PROJECTILE";
            m_timePerTile =
                g_buteMgr.GetDword("Projectile", "BoomerangProjectileTimePerTile", 3000);
            m_isArcing = false;
            break;
        case PICKUP_NERFGUN:
            key = "GRUNTZ_NERFGUNGRUNT_PROJECTILE";
            m_timePerTile = g_buteMgr.GetDword("Projectile", "NerfGunProjectileTimePerTile", 3000);
            m_isArcing = true;
            break;
        case PICKUP_WELDER:
            key = "GRUNTZ_WELDERGRUNT_PROJECTILE";
            m_timePerTile = g_buteMgr.GetDword("Projectile", "WelderProjectileTimePerTile", 3000);
            m_isArcing = true;
            break;
        case PICKUP_WINGZ: {
            key = "GRUNTZ_WINGZGRUNT_PROJECTILE";
            m_timePerTile = g_buteMgr.GetDword("Projectile", "WingzProjectileTimePerTile", 3000);
            LaunchSound("GRUNTZ_WINGZGRUNT_WINGZGRUNTLOOP");
            m_isArcing = false;
            i32 tileDx =
                abs((m_targetPxX >> TILE_SHIFT_PX) - (m_object->m_screenX >> TILE_SHIFT_PX));
            i32 tileDy =
                abs((m_targetPxY >> TILE_SHIFT_PX) - (m_object->m_screenY >> TILE_SHIFT_PX));
            tileCount = Max(tileDx, tileDy);
            break;
        }
        default:
            return false;
    }

    m_animations[0] = MapFind<CAnimationSequence>(
        m_wwdObject->GetWorld()->GetAnimationRegistry()->m_animations,
        key + "1"
    );
    if (m_animations[0] == NULL) {
        return false;
    }
    m_animations[1] = MapFind<CAnimationSequence>(
        m_wwdObject->GetWorld()->GetAnimationRegistry()->m_animations,
        key + "2"
    );
    m_animations[2] = MapFind<CAnimationSequence>(
        m_wwdObject->GetWorld()->GetAnimationRegistry()->m_animations,
        key + "3"
    );
    m_animations[3] = MapFind<CAnimationSequence>(
        m_wwdObject->GetWorld()->GetAnimationRegistry()->m_animations,
        key + "4"
    );
    m_animations[4] = MapFind<CAnimationSequence>(
        m_wwdObject->GetWorld()->GetAnimationRegistry()->m_animations,
        key + "5"
    );
    m_animations[PROJECTILE_ANIM_IMPACT] = MapFind<CAnimationSequence>(
        m_wwdObject->GetWorld()->GetAnimationRegistry()->m_animations,
        key + "IMPACT"
    );
    m_animations[PROJECTILE_ANIM_FALL] = MapFind<CAnimationSequence>(
        m_wwdObject->GetWorld()->GetAnimationRegistry()->m_animations,
        key + "FALL"
    );

    SwitchAnimation(m_animations[0]);
    SetImageSetByName(key + "_OBJECT");

    u32 totalTime = tileCount * m_timePerTile;
    double len = sqrt(Sqr(dx) + Sqr(dy));
    m_flightDist = len;
    m_speed = len / totalTime;
    m_posX = m_object->m_screenX;
    m_posY = m_object->m_screenY;
    m_dirX = dx / len;
    m_dirY = dy / len;
    ROUND_BIAS_FOR_SIGN(m_roundX, m_dirX);
    ROUND_BIAS_FOR_SIGN(m_roundY, m_dirY);
    m_flightDist = fabs(len);
    m_curX = m_object->m_screenX;
    m_curY = m_object->m_screenY;
    m_arrived = false;

    m_shadow = g_gameReg->World()->ChildGroup()->CreateSprite(
        0,
        m_object->m_screenX,
        m_object->m_screenY,
        SORTKEY_ACTOR_BEHIND,
        "LightFx",
        WWD_GAME_OBJECT_FLAGS_CULL_SOUND_WORLD_SPRITE
    );
    if (m_shadow != NULL) {
        m_shadow->GetLogicRecord()->Dispatch(m_shadow);
        static_cast<CLightFx*>(m_shadow->GetLogicRecord()->UserLogic())
            ->Activate(key + "_SHADOW", key + "1", LMCT_BLACK, true);
    }

    SET_ANIMATION_ACT("A");
    return true;
}

RVA_DYNINIT(0x000df900, 0xa, CActRegPool<CProjectile>::s_table)
RVA_DYNINIT(0x000df920, 0x15, CActRegPool<CProjectile>::s_table)
RVA_DYNINIT(0x000df950, 0xe, CActRegPool<CProjectile>::s_table)
RVA_DYNINIT(0x000df970, 0x1f, CActRegPool<CProjectile>::s_table)
template<> DATA(0x0024c758)
CActReg CActRegPool<CProjectile>::s_table(ACT_ID_FIRST, ACT_ID_LAST);

RVA(0x000df9a0, 0x102)
void CProjectile::FireActivation(i32 id) {
    DispatchRegisteredAct(this, id);
}

RVA(0x000dfb00, 0x18d)
void CProjectile::RegisterType() {
    ACT_NAME_ID(id, "A")
    CActRegPool<CProjectile>::s_table[id] =
        static_cast<CActHandler>(&CProjectile::AdvanceAnimationAndDeleteWhenComplete);
}

RVA(0x000dfd00, 0x70c)
void CProjectile::AdvanceMotion() {
    if (m_arrived != false) {
        return;
    }

    if (m_weaponType == PICKUP_WINGZ) {
        if (::PtInRect(g_gameReg->GetViewBounds(), m_object->m_screenX, m_object->m_screenY)) {
            LaunchSound("GRUNTZ_WINGZGRUNT_PROJECTILELOOP");
        } else {
            StopSound();
        }
    }

    if (m_curX != m_targetPxX || m_curY != m_targetPxY) {
        if (m_weaponType == PICKUP_WINGZ) {
            ScanTargets(false);
        }
        m_posX += g_frameDelta * m_dirX * m_speed;
        m_posY += g_frameDelta * m_dirY * m_speed;
        i32 x = static_cast<i32>(m_roundX + m_posX);
        i32 y = static_cast<i32>(m_roundY + m_posY);
        if (m_dirX > 0.0) {
            if (x > m_targetPxX) {
                x = m_targetPxX;
            }
        } else if (m_dirX < 0.0) {
            if (x < m_targetPxX) {
                x = m_targetPxX;
            }
        }
        if (m_dirY > 0.0) {
            if (y > m_targetPxY) {
                y = m_targetPxY;
            }
        } else if (m_dirY < 0.0) {
            if (y < m_targetPxY) {
                y = m_targetPxY;
            }
        }
        m_curX = x;
        m_curY = y;
        i32 offX = 0;
        i32 offY = 0;
        if (m_isArcing != false) {
            double dx = fabs(m_targetPxX - m_posX);
            double dy = fabs(m_targetPxY - m_posY);
            double dist = sqrt(Sqr(dx) + Sqr(dy));
            if (dist >= m_flightDist * 0.9 || dist < m_flightDist * 0.1) {
                offX = 4;
                offY = -4;
                SetFlightAnimation(0);
            } else if (dist >= m_flightDist * 0.8 || dist < m_flightDist * 0.2) {
                offX = 8;
                offY = -8;
                SetFlightAnimation(1);
            } else if (dist >= m_flightDist * 0.7 || dist < m_flightDist * 0.3) {
                offX = 12;
                offY = -12;
                SetFlightAnimation(2);
            } else if (dist >= m_flightDist * 0.6 || dist < m_flightDist * 0.4) {
                offX = 16;
                offY = -16;
                SetFlightAnimation(3);
            } else {
                offX = 20;
                offY = -20;
                SetFlightAnimation(4);
            }
        }
        SET_SCREEN_POS(m_object, offX + m_curX, offY + m_curY);
        if (m_shadow != NULL) {
            SET_SCREEN_POS(m_shadow, x, y);
        }
        return;
    }

    StopSound();
    ScanTargets(false);
    if (m_shadow != NULL) {
        m_shadow->AddFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
        m_shadow = NULL;
    }
    m_arrived = true;
    b32 falls = false;
    if (m_weaponType != PICKUP_WINGZ) {
        i32 cellFlags = g_gameReg->GetTileGrid()->CellFlagsAt(
            m_targetPxX >> TILE_SHIFT_PX,
            m_targetPxY >> TILE_SHIFT_PX
        );
        if ((cellFlags & IDX(CELL_FLAG_WATER | CELL_FLAG_SINK_HAZARD)) == 0) {
            if ((cellFlags & IDX(CELL_FLAG_SPECIAL)) != 0) {
                if ((cellFlags & IDX(CELL_FLAG_REVEALED_POWERUP)) != 0) {
                    falls = true;
                } else {
                    switch (g_gameReg->GetCurrentState()->GetLevelArea()) {
                        case AREA_HIGH_ON_SWEETZ:
                        case AREA_HIGH_ROLLERZ:
                        case AREA_GRUNTZ_IN_SPACE:
                            falls = true;
                            break;
                        case AREA_HONEY_I_SHRUNK_THE_GRUNTZ:
                            break;
                        default:
                            if (::PtInRect(g_gameReg->GetViewBounds(), m_targetPxX, m_targetPxY)) {
                                CreateParticlez(
                                    g_gameReg->World()->ChildGroup(),
                                    m_targetPxX,
                                    m_targetPxY,
                                    "LEVEL_DEATHSPLASH",
                                    "LEVEL_DEATHSPLASH"
                                );
                            }
                            SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
                            return;
                    }
                }
            }
        } else {
            if (::PtInRect(g_gameReg->GetViewBounds(), m_targetPxX, m_targetPxY)) {
                CreateParticlez(
                    g_gameReg->World()->ChildGroup(),
                    m_targetPxX,
                    m_targetPxY,
                    "GAME_WATER",
                    "GAME_WATER"
                );
            }
            SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
            return;
        }
    }
    if (falls != false) {
        if (m_animations[PROJECTILE_ANIM_FALL] != NULL) {
            SwitchAnimation(m_animations[PROJECTILE_ANIM_FALL]);
        } else {
            SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
        }
    } else {
        if (m_animations[PROJECTILE_ANIM_IMPACT] != NULL) {
            SwitchAnimation(m_animations[PROJECTILE_ANIM_IMPACT]);
        } else {
            SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
        }
    }
}

RVA(0x000e05e0, 0x4e)
i32 CProjectile::AdvanceAnimationAndDeleteWhenComplete() {
    Show();
    m_wwdObject->GetAnimationCursor().Advance(g_engineFrameDelta);
    if (m_wwdObject->GetAnimationCursor().IsComplete()) {
        SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
    }
    return 0;
}

RVA(0x000e0650, 0x2b)
CBoomerang::CBoomerang(CGameObject* owner) : CProjectile(owner) {
    SetObjectFlags(WWD_GAME_OBJECT_FLAGS_CULL_SOUND_ALWAYS_ACTIVE);
}

RVA(0x000e0690, 0x1a9)
b32 CBoomerang::LaunchProjectile(
    PickupType weaponType,
    i32 sourcePlayerIndex,
    i32 sourceUnitIndex,
    i32 targetPxX,
    i32 targetPxY,
    i32 sourcePxX,
    i32 sourcePxY
) {
    if (CProjectile::LaunchProjectile(
            weaponType,
            sourcePlayerIndex,
            sourceUnitIndex,
            targetPxX,
            targetPxY,
            sourcePxX,
            sourcePxY
        )
        == false) {
        return false;
    }
    double timePerTile = m_timePerTile;
    double angularRate = 3.1415927 / ((timePerTile / 32.0) * m_flightDist);
    m_launchX = m_object->m_screenX;
    m_launchY = m_object->m_screenY;
    double orbitCenterY = (static_cast<double>(m_targetPxY) + m_object->m_screenY) / 2;
    m_orbitCenterX = (static_cast<double>(m_targetPxX) + m_object->m_screenX) / 2;
    m_orbitCenterY = orbitCenterY;
    m_orbitRadiusX = m_orbitCenterX - m_launchX;
    m_orbitRadiusY = orbitCenterY - m_launchY;
    m_orbitAngle = 0.0;
    m_speed = angularRate;
    CGrunt* sourceGrunt = g_gameReg->GetTriggerMgr()->UnitAt(sourcePlayerIndex, sourceUnitIndex);
    if (sourceGrunt != NULL) {
        double holdMs = timePerTile * m_flightDist * 0.0625;
        sourceGrunt->StartHold(static_cast<i32>(holdMs + 500));
        sourceGrunt->RecycleCoords();
    }
    m_returning = false;
    return true;
}

RVA(0x000e08b0, 0x1de)
void CBoomerang::AdvanceMotion() {
    double sinAngle;
    double cosAngle;
    if (m_returning == false && m_orbitAngle > 3.1415927) {
        SET_SCREEN_POS(m_object, m_targetPxX, m_targetPxY);
        if (m_shadow != NULL) {
            SET_SCREEN_POS(m_shadow, m_targetPxX, m_targetPxY);
        }
        m_returning = true;
    } else if (m_orbitAngle > 6.2831854 && m_returning != false) {
        ScanTargets(true);
        if (m_shadow != NULL) {
            m_shadow->AddFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
            m_shadow = NULL;
        }
        SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
        return;
    }
    ScanTargets(false);

    sinAngle = sin(m_orbitAngle);
    cosAngle = cos(m_orbitAngle);
    double radiusX = m_orbitRadiusX;
    double radiusY = -m_orbitRadiusY;
    double angleDelta = g_frameDelta * m_speed;
    double xSin = radiusY * sinAngle;
    double xCos = radiusX * cosAngle;
    double ySin = radiusX * sinAngle;
    double yCos = radiusY * cosAngle;
    m_posX = xSin - xCos;
    m_posY = ySin + yCos;
    m_posX += m_orbitCenterX;
    m_posY += m_orbitCenterY;
    m_orbitAngle += angleDelta;
    SET_SCREEN_POS(m_object, static_cast<i32>(m_posX), static_cast<i32>(m_posY));
    if (m_shadow != NULL) {
        SET_SCREEN_POS(m_shadow, static_cast<i32>(m_posX), static_cast<i32>(m_posY));
    }
}

RVA(0x000e0b10, 0x1bd)
void CProjectile::ScanTargets(b32 returned) {
    RECT box;
    SET_RECT_XY_EXTENTS(
        box,
        m_object->m_screenX - TILE_HALF_PX,
        box.left + TILE_SIZE_PX,
        m_object->m_screenY - TILE_HALF_PX,
        box.top + TILE_SIZE_PX
    );
    for (i32 playerIndex = 0; playerIndex < PLAYER_SLOT_COUNT; playerIndex++) {
        for (i32 unitIndex = 0; unitIndex < TM_UNITS_PER_PLAYER; unitIndex++) {
            CGrunt* grunt = g_gameReg->GetTriggerMgr()->UnitAt(playerIndex, unitIndex);
            if (grunt == NULL || grunt->IsEntranceCommitted() == false) {
                continue;
            }
            i32 left = grunt->GetSpriteObject()->m_screenX - GRUNT_BODY_HALF_PX;
            i32 top = grunt->GetSpriteObject()->m_screenY - GRUNT_BODY_HALF_PX;
            i32 right = left + GRUNT_BODY_HALF_PX * 2;
            i32 bottom = top + GRUNT_BODY_HALF_PX * 2;
            if (box.left > right || box.right < left || box.top > bottom || box.bottom < top) {
                continue;
            }
            if (m_sourcePlayerIndex == playerIndex && m_sourceUnitIndex == unitIndex) {
                if (returned != false && grunt->IsEntranceCommitted() != false
                    && grunt->GetActivePickupType() == PICKUP_NONE) {
                    grunt->ApplyPickup(PICKUP_BOOMERANG, true, 0, false);
                }
                return;
            }

            i32 hitPlayerIndex = grunt->GetPlayerIndex();
            i32 hitUnitIndex = grunt->GetUnitIndex();
            for (POSITION pos = m_hitList.GetHeadPosition(); pos != NULL;) {
                Coord* hitGrunt = static_cast<Coord*>(m_hitList.GetNext(pos));
                if (hitGrunt->m_x == hitPlayerIndex && hitGrunt->m_y == hitUnitIndex) {
                    return;
                }
            }

            Coord identity;
            m_hitList.AddTail(g_coordPool.PopCopy(*identity.Set(hitPlayerIndex, hitUnitIndex)));
            grunt->StepCombatReaction(
                m_weaponType,
                GRUNT_STRUCK2,
                m_sourcePlayerIndex,
                m_sourceUnitIndex,
                m_sourcePxX,
                m_sourcePxY,
                true,
                PICKUP_NONE
            );
        }
    }
}

RVA(0x000e0d40, 0x6c2)
b32 CProjectile::SerializeDispatch(
    CFileMemBase* ar,
    SerialMode mode,
    LogicTypeId typeId,
    CGameObject* object
) {
    CGameWorld* world = g_gameReg->World();
    if (world == NULL) {
        return false;
    }

    switch (mode) {
        case SERIAL_LOAD: {
            m_sound = NULL;
            ar->Read(&m_weaponType, sizeof(m_weaponType));
            ar->Read(&m_sourcePlayerIndex, sizeof(m_sourcePlayerIndex));
            ar->Read(&m_sourceUnitIndex, sizeof(m_sourceUnitIndex));
            ar->Read(&m_targetPxX, sizeof(m_targetPxX));
            ar->Read(&m_targetPxY, sizeof(m_targetPxY));
            ar->Read(&m_flightDist, sizeof(m_flightDist));
            ar->Read(&m_timePerTile, sizeof(m_timePerTile));
            ar->Read(&m_speed, sizeof(m_speed));
            ar->Read(&m_posX, sizeof(m_posX));
            ar->Read(&m_posY, sizeof(m_posY));
            ar->Read(&m_dirX, sizeof(m_dirX));
            ar->Read(&m_dirY, sizeof(m_dirY));
            ar->Read(&m_roundX, sizeof(m_roundX));
            ar->Read(&m_roundY, sizeof(m_roundY));
            ar->Read(&m_curX, sizeof(m_curX));
            ar->Read(&m_curY, sizeof(m_curY));
            ar->Read(&m_isArcing, sizeof(m_isArcing));
            ar->Read(&m_arrived, sizeof(m_arrived));
            ar->Read(&m_sourcePxX, sizeof(m_sourcePxX));
            ar->Read(&m_sourcePxY, sizeof(m_sourcePxY));

            for (i32 i = 0; i < PROJECTILE_ANIM_COUNT; i++) {
                char name[SERIAL_NAME_LEN];
                SERIAL_READ_ANIMATION(ar, world, name, m_animations[i]);
            }

            SERIAL_READ_OBJECT_REF(ar, world, m_shadow);

            i32 hitCount;
            ar->Read(&hitCount, sizeof(hitCount));
            for (i32 hit = 0; hit < hitCount; hit++) {
                Coord* hitGrunt = g_coordPool.Pop();
                ar->Read(hitGrunt, sizeof(Coord));
                m_hitList.AddTail(hitGrunt);
            }
            break;
        }

        case SERIAL_SAVE: {
            ar->Write(&m_weaponType, sizeof(m_weaponType));
            ar->Write(&m_sourcePlayerIndex, sizeof(m_sourcePlayerIndex));
            ar->Write(&m_sourceUnitIndex, sizeof(m_sourceUnitIndex));
            ar->Write(&m_targetPxX, sizeof(m_targetPxX));
            ar->Write(&m_targetPxY, sizeof(m_targetPxY));
            ar->Write(&m_flightDist, sizeof(m_flightDist));
            ar->Write(&m_timePerTile, sizeof(m_timePerTile));
            ar->Write(&m_speed, sizeof(m_speed));
            ar->Write(&m_posX, sizeof(m_posX));
            ar->Write(&m_posY, sizeof(m_posY));
            ar->Write(&m_dirX, sizeof(m_dirX));
            ar->Write(&m_dirY, sizeof(m_dirY));
            ar->Write(&m_roundX, sizeof(m_roundX));
            ar->Write(&m_roundY, sizeof(m_roundY));
            ar->Write(&m_curX, sizeof(m_curX));
            ar->Write(&m_curY, sizeof(m_curY));
            ar->Write(&m_isArcing, sizeof(m_isArcing));
            ar->Write(&m_arrived, sizeof(m_arrived));
            ar->Write(&m_sourcePxX, sizeof(m_sourcePxX));
            ar->Write(&m_sourcePxY, sizeof(m_sourcePxY));

            for (i32 i = 0; i < PROJECTILE_ANIM_COUNT; i++) {
                char name[SERIAL_NAME_LEN];
                SERIAL_WRITE_ANIMATION(ar, world, name, m_animations[i]);
            }

            SERIAL_WRITE_OBJECT_REF(ar, m_shadow);

            i32 hitCount = m_hitList.GetCount();
            ar->Write(&hitCount, sizeof(hitCount));
            for (POSITION pos = m_hitList.GetHeadPosition(); pos != NULL;) {
                ar->Write(m_hitList.GetNext(pos), sizeof(Coord));
            }
            break;
        }
    }

    if (!CMovingLogic::SerializeDispatch(ar, mode, typeId, object)) {
        return false;
    }
    if (!SerializeAnimationState(ar, mode, typeId, object)) {
        return false;
    }
    return true;
}

RVA(0x000e15d0, 0x155)
b32 CBoomerang::SerializeDispatch(
    CFileMemBase* ar,
    SerialMode mode,
    LogicTypeId typeId,
    CGameObject* object
) {
    if (g_gameReg->World() == NULL) {
        return false;
    }
    switch (mode) {
        case SERIAL_LOAD:
            ar->Read(&m_launchX, sizeof(m_launchX));
            ar->Read(&m_launchY, sizeof(m_launchY));
            ar->Read(&m_orbitRadiusX, sizeof(m_orbitRadiusX));
            ar->Read(&m_orbitRadiusY, sizeof(m_orbitRadiusY));
            ar->Read(&m_orbitCenterX, sizeof(m_orbitCenterX));
            ar->Read(&m_orbitCenterY, sizeof(m_orbitCenterY));
            ar->Read(&m_orbitAngle, sizeof(m_orbitAngle));
            ar->Read(&m_returning, sizeof(m_returning));
            break;
        case SERIAL_SAVE:
            ar->Write(&m_launchX, sizeof(m_launchX));
            ar->Write(&m_launchY, sizeof(m_launchY));
            ar->Write(&m_orbitRadiusX, sizeof(m_orbitRadiusX));
            ar->Write(&m_orbitRadiusY, sizeof(m_orbitRadiusY));
            ar->Write(&m_orbitCenterX, sizeof(m_orbitCenterX));
            ar->Write(&m_orbitCenterY, sizeof(m_orbitCenterY));
            ar->Write(&m_orbitAngle, sizeof(m_orbitAngle));
            ar->Write(&m_returning, sizeof(m_returning));
            break;
    }
    return CProjectile::SerializeDispatch(ar, mode, typeId, object) != false;
}

RVA_DYNINIT(0x000e1790, 0xa, CActRegPool<CTimeBomb>::s_table)
RVA_DYNINIT(0x000e17b0, 0x15, CActRegPool<CTimeBomb>::s_table)
RVA_DYNINIT(0x000e17e0, 0xe, CActRegPool<CTimeBomb>::s_table)
RVA_DYNINIT(0x000e1800, 0x1f, CActRegPool<CTimeBomb>::s_table)
template<> DATA(0x0024c780)
CActReg CActRegPool<CTimeBomb>::s_table(ACT_ID_FIRST, ACT_ID_LAST);

RVA(0x000e1830, 0x102)
void CTimeBomb::FireActivation(i32 id) {
    DispatchRegisteredAct(this, id);
}

RVA(0x000e1990, 0x18d)
void CTimeBomb::RegisterActs() {
    ACT_NAME_ID(id, "A")
    CActRegPool<CTimeBomb>::s_table[id] = static_cast<CActHandler>(&CTimeBomb::UpdateCountdown);
}

// @early-stop
RVA(0x000e1b90, 0x23d)
CTimeBomb::CTimeBomb(CGameObject* obj) : CUserLogic(obj, CUserLogic::INLINE_BASE), CWapX(obj) {
    SetObjectFlags(WWD_GAME_OBJECT_FLAGS_CULL_SOUND_ALWAYS_ACTIVE);
    m_object->SetSortKey(SORTKEY_PROJECTILE);
    SetImageSetByName("GAME_TIMEBOMB");
    SET_ANIMATION_ACT("A");
    i32 fuseMs = m_object->m_damage;
    m_previousAnimation = m_wwdObject->m_animationCursor.GetAnimation();
    if (fuseMs > 0) {
        m_wwdObject->SetAnimationByName("GAME_TIMEBOMBFAST", false);
        m_phaseTimer.Start(m_object->m_damage);
        m_fastPhase = true;
    } else {
        m_wwdObject->SetAnimationByName("GAME_TIMEBOMBSLOW", false);
        m_phaseTimer.Start(g_buteMgr.GetDword("Projectile", "TimeBombSlowTime", 4000));
        m_fastPhase = false;
    }
    Coord tileCoord;
    tileCoord.Set(m_object->m_screenX, m_object->m_screenY);
    ScreenTile(&tileCoord);
    CMapMgr* tileGrid = g_gameReg->GetTileGrid();
    if (tileCoord.m_x < tileGrid->GetWidth() && tileCoord.m_y < tileGrid->GetHeight()) {
        tileGrid->CellFlagsAtUnchecked(tileCoord.m_x, tileCoord.m_y) |= IDX(CELL_FLAG_TIME_BOMB);
    }
    m_object->m_smarts = -1;
}

RVA(0x000e1e60, 0x1ac)
i32 CTimeBomb::UpdateCountdown() {
    i32 cellFlags = g_gameReg->GetTileGrid()->CellFlagsAt(
        m_object->m_screenX >> TILE_SHIFT_PX,
        m_object->m_screenY >> TILE_SHIFT_PX
    );
    if ((cellFlags & BRICKZ_BLOCKED_MASK) != 0 || (cellFlags & IDX(CELL_FLAG_SPECIAL)) != 0) {
        SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
        TBombGridClear(m_object);
        return 0;
    }
    m_wwdObject->GetAnimationCursor().Advance(g_engineFrameDelta);

    if (m_phaseTimer.Expired()) {
        if (m_fastPhase == false) {
            SwitchAnimationByName("GAME_TIMEBOMBFAST", false);
            m_phaseTimer.Start(g_buteMgr.GetDword("Projectile", "TimeBombFastTime", 1000));
            m_fastPhase = true;
        } else {
            SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
            TBombGridClear(m_object);
            g_gameReg->GetTriggerMgr()->SpawnExplosion(
                m_object->m_screenX,
                m_object->m_screenY,
                m_object->GetSmarts(),
                1
            );
        }
    }
    return 0;
}

RVA(0x000e2080, 0xc1)
b32 CTimeBomb::SerializeDispatch(
    CFileMemBase* ar,
    SerialMode mode,
    LogicTypeId typeId,
    CGameObject* object
) {
    if (g_gameReg->World() == NULL) {
        return false;
    }
    m_phaseTimer.Serialize(ar, mode, typeId, object);
    switch (mode) {
        case SERIAL_LOAD:
            ar->Read(&m_fastPhase, sizeof(m_fastPhase));
            break;
        case SERIAL_SAVE:
            ar->Write(&m_fastPhase, sizeof(m_fastPhase));
            break;
    }
    SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE(ar, mode, typeId, object)
}

RVA(0x000e2190, 0x83)
b32 CProjectile::LaunchSound(const char* key) {
    if (m_sound == NULL && g_gameReg->IsSoundEnabled() != false) {
        SoundCue* cue = g_gameReg->World()->SoundRegistry()->FindCue(key);
        if (cue != NULL && cue->GetSound() != NULL) {
            m_sound = cue->GetSound()->AcquireInstance();
            if (m_sound != NULL) {
                m_sound->ApplyAndPlay(g_gameReg->GetSoundVolume(), 0, 0, true);
                return true;
            }
        }
    }
    return false;
}
