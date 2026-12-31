#include <StdAfx.h>

#include <rva.h>

#include <Gruntz/Projectile.h>

#include <Bute/ButeMgr.h>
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
#include <Gruntz/TypeKeyColl.h>
#include <Gruntz/UserLogic.h>
#include <Gruntz/WapSerializationInline.h>
#include <Ints.h>
#include <Io/FileMem.h>
#include <RectMacros.h>
#include <Rez/FrameClock.h>
#include <Utils/MapTyped.h>
#include <Utils/Square.h>
#include <Wap32/TileGeometry.h>
#include <Wwd/MoveMode.h>
#include <ZTools/BitSet.h>
#include <ZTools/ZDArray.h>

#include <math.h>
#include <stdlib.h>
#include <string.h>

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

DATA(0x001f04b0)
const double g_movingLogicMin = -2147483647.0;
DATA(0x001f04b8)
const double g_movingLogicMax = 2147483646.0;
DATA(0x001f04e8)
const u32 g_defaultMaxStep = 24;

// @early-stop
RVA(0x000dec60, 0x255)
CProjectile::CProjectile(CGameObject* owner) : CMovingLogic(owner), CWapX(owner) {
    SetObjectFlags(0x2000002);
    HIDE_OBJECT_INLINE();
    CWwdSpriteObject* o = m_object;
    o->SetSortKey(SORTKEY_ACTOR);
    memset(&m_animations[0], 0, sizeof(m_animations));
    m_sound = NULL;
    m_shadow = NULL;
}

RVA(0x000def60, 0xbc)
CProjectile::~CProjectile() {
    if (m_sound != NULL) {
        m_sound->StopAndRewind();
        m_sound = NULL;
    }
    for (POSITION pos = m_hitList.GetHeadPosition(); pos != NULL;) {
        Coord* hitPoint = static_cast<Coord*>(m_hitList.GetNext(pos));
        if (hitPoint != NULL) {

            g_coordPool.Push(hitPoint);
        }
    }
    m_hitList.RemoveAll();
}

RVA(0x000df050, 0x6ed)
i32 CProjectile::LaunchProjectile(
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
    m_targetPxX = (targetPxX & ~TILE_MASK_PX) + TILE_HALF_PX;
    m_targetPxY = (targetPxY & ~TILE_MASK_PX) + TILE_HALF_PX;
    m_weaponType = weaponType;
    m_sourcePxX = sourcePxX;
    m_sourcePxY = sourcePxY;

    double dx = static_cast<double>(m_targetPxX) - m_object->m_screenX;
    double dy = static_cast<double>(m_targetPxY) - m_object->m_screenY;
    i32 count = 1;

    switch (weaponType) {
        case PICKUP_ROCK:
            key = "GRUNTZ_ROCKGRUNT_PROJECTILE";
            m_timePerTile = g_buteMgr.GetDword("Projectile", "RockProjectileTimePerTile", 0xbb8);
            m_isArcing = true;
            break;
        case PICKUP_GUNHAT:
            key = "GRUNTZ_GUNHATGRUNT_PROJECTILE";
            m_timePerTile = g_buteMgr.GetDword("Projectile", "GunhatProjectileTimePerTile", 0xbb8);
            m_isArcing = true;
            break;
        case PICKUP_BOOMERANG:
            key = "GRUNTZ_BOOMERANGGRUNT_PROJECTILE";
            m_timePerTile =
                g_buteMgr.GetDword("Projectile", "BoomerangProjectileTimePerTile", 0xbb8);
            m_isArcing = false;
            break;
        case PICKUP_NERFGUN:
            key = "GRUNTZ_NERFGUNGRUNT_PROJECTILE";
            m_timePerTile = g_buteMgr.GetDword("Projectile", "NerfGunProjectileTimePerTile", 0xbb8);
            m_isArcing = true;
            break;
        case PICKUP_WELDER:
            key = "GRUNTZ_WELDERGRUNT_PROJECTILE";
            m_timePerTile = g_buteMgr.GetDword("Projectile", "WelderProjectileTimePerTile", 0xbb8);
            m_isArcing = true;
            break;
        case PICKUP_WINGZ: {
            key = "GRUNTZ_WINGZGRUNT_PROJECTILE";
            m_timePerTile = g_buteMgr.GetDword("Projectile", "WingzProjectileTimePerTile", 0xbb8);
            LaunchSound("GRUNTZ_WINGZGRUNT_WINGZGRUNTLOOP");
            m_isArcing = false;
            i32 ddx = abs((m_targetPxX >> TILE_SHIFT_PX) - (m_object->m_screenX >> TILE_SHIFT_PX));
            i32 ddy = abs((m_targetPxY >> TILE_SHIFT_PX) - (m_object->m_screenY >> TILE_SHIFT_PX));
            count = Max(ddx, ddy);
            break;
        }
        default:
            return 0;
    }

    m_animations[0] = MapFind<CAnimationSequence>(
        m_wwdObject->GetWorld()->GetAnimationRegistry()->m_animations,
        key + "1"
    );
    if (m_animations[0] == NULL) {
        return 0;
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

    u32 totalTime = count * m_timePerTile;
    double len = sqrt(Sqr(dx) + Sqr(dy));
    double t = static_cast<double>(totalTime);
    double vx = dx / len;
    m_flightDist = len;
    m_velScale = len / t;
    m_posX = m_object->m_screenX;
    m_posY = m_object->m_screenY;
    m_velX = vx;
    dy /= len;
    m_velY = dy;

    ROUND_BIAS_FOR_SIGN(m_roundX, vx);
    ROUND_BIAS_FOR_SIGN(m_roundY, dy);
    m_flightDist = fabs(len);
    m_curX = m_object->m_screenX;
    m_curY = m_object->m_screenY;
    m_arrived = false;

    CDDrawChildGroup* factory = g_gameReg->World()->ChildGroup();
    m_shadow = (factory->CreateSprite(
        0,
        m_object->m_screenX,
        m_object->m_screenY,
        SORTKEY_ACTOR_BEHIND,
        "LightFx",
        WWD_GAME_OBJECT_FLAGS_CULL_SOUND_WORLD_SPRITE
    ));
    if (m_shadow != NULL) {
        m_shadow->GetLogicRecord()->Dispatch(m_shadow);
        (static_cast<CLightFx*>(m_shadow->GetLogicRecord()->UserLogic()))
            ->Activate(
                static_cast<const char*>(key + "_SHADOW"),
                static_cast<const char*>(key + "1"),
                5,
                true
            );
    }

    SET_ANIMATION_ACT("A");
    return 1;
}

RVA_DYNINIT(0x000df900, 0xa, CActRegPool<CProjectile>::s_table)
RVA_DYNINIT(0x000df920, 0x15, CActRegPool<CProjectile>::s_table)
RVA_DYNINIT(0x000df950, 0xe, CActRegPool<CProjectile>::s_table)
RVA_DYNINIT(0x000df970, 0x1f, CActRegPool<CProjectile>::s_table)
template<> DATA(0x0024c758)
CActReg CActRegPool<CProjectile>::s_table(ACT_ID_FIRST, ACT_ID_LAST);

RVA(0x000df9a0, 0x102)
void CProjectile::FireActivation(i32 coord) {
    DispatchRegisteredAct(this, coord);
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
        CWwdSpriteObject* owner = m_object;
        CGruntzMgr* reg = g_gameReg;
        if (::PtInRect(reg->GetViewBounds(), owner->m_screenX, owner->m_screenY)) {
            LaunchSound("GRUNTZ_WINGZGRUNT_PROJECTILELOOP");
        } else if (m_sound != NULL) {
            m_sound->StopAndRewind();
            m_sound = NULL;
        }
    }

    if (m_curX != m_targetPxX || m_curY != m_targetPxY) {

        if (m_weaponType == PICKUP_WINGZ) {
            ScanTargets(0);
        }
        m_posX = m_posX + static_cast<double>(g_frameDelta) * m_velX * m_velScale;
        m_posY = m_posY + static_cast<double>(g_frameDelta) * m_velY * m_velScale;
        i32 xRes = static_cast<i32>((m_roundX + m_posX));
        i32 localX = xRes;
        i32 yRes = static_cast<i32>((m_roundY + m_posY));
        if (m_velX > 0.0) {
            xRes = Min(xRes, m_targetPxX);
            localX = xRes;
        } else if (m_velX < 0.0) {
            xRes = Max(xRes, m_targetPxX);
            localX = xRes;
        }
        if (m_velY > 0.0) {
            yRes = Min(yRes, m_targetPxY);
        } else if (m_velY < 0.0) {
            yRes = Max(yRes, m_targetPxY);
        }
        m_curX = xRes;
        m_curY = yRes;
        i32 offX = 0;
        i32 offY = 0;
        if (m_isArcing != false) {
            double dx = fabs(static_cast<double>(m_targetPxX) - m_posX);
            double dy = fabs(static_cast<double>(m_targetPxY) - m_posY);
            double dist = sqrt(Sqr(dx) + Sqr(dy));
            if (dist >= m_flightDist * 0.9 || dist < m_flightDist * 0.1) {
                offX = 0x4;
                offY = -0x4;
                if (m_wwdObject->GetAnimationCursor().GetAnimation() != m_animations[0]) {
                    SwitchAnimation(m_animations[0]);
                    if (m_shadow != NULL) {
                        m_shadow->GetAnimationCursor().SetAnimation(m_animations[0]);
                    }
                }
            } else if (dist >= m_flightDist * 0.8 || dist < m_flightDist * 0.2) {
                offX = 0x8;
                offY = -0x8;
                if (m_wwdObject->GetAnimationCursor().GetAnimation() != m_animations[1]) {
                    SwitchAnimation(m_animations[1]);
                    if (m_shadow != NULL) {
                        m_shadow->GetAnimationCursor().SetAnimation(m_animations[1]);
                    }
                }
            } else if (dist >= m_flightDist * 0.7 || dist < m_flightDist * 0.3) {
                offX = 0xc;
                offY = -0xc;
                if (m_wwdObject->GetAnimationCursor().GetAnimation() != m_animations[2]) {
                    SwitchAnimation(m_animations[2]);
                    if (m_shadow != NULL) {
                        m_shadow->GetAnimationCursor().SetAnimation(m_animations[2]);
                    }
                }
            } else if (dist >= m_flightDist * 0.6 || dist < m_flightDist * 0.4) {
                offX = 0x10;
                offY = -0x10;
                if (m_wwdObject->GetAnimationCursor().GetAnimation() != m_animations[3]) {
                    SwitchAnimation(m_animations[3]);
                    if (m_shadow != NULL) {
                        m_shadow->GetAnimationCursor().SetAnimation(m_animations[3]);
                    }
                }
            } else {
                offX = 0x14;
                offY = -0x14;
                if (m_wwdObject->GetAnimationCursor().GetAnimation() != m_animations[4]) {
                    SwitchAnimation(m_animations[4]);
                    if (m_shadow != NULL) {
                        m_shadow->GetAnimationCursor().SetAnimation(m_animations[4]);
                    }
                }
            }
        }
        SET_SCREEN_POS(m_object, offX + m_curX, offY + m_curY);
        if (m_shadow != NULL) {
            SET_SCREEN_POS(m_shadow, localX, yRes);
        }
        return;
    }

    if (m_sound != NULL) {
        m_sound->StopAndRewind();
        m_sound = NULL;
    }
    ScanTargets(0);
    if (m_shadow != NULL) {
        m_shadow->AddFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
        m_shadow = NULL;
    }
    m_arrived = true;
    i32 tier = 0;
    if (m_weaponType != PICKUP_WINGZ) {
        CGruntzMgr* reg = g_gameReg;
        CMapMgr* plane = reg->GetTileGrid();
        i32 tileY = m_targetPxY >> TILE_SHIFT_PX;
        i32 tileX = m_targetPxX >> TILE_SHIFT_PX;
        u32 flags = plane->CellFlagsAt(tileX, tileY);
        if ((flags & 0x900) == 0) {
            if (flags & IDX(CELL_FLAG_SPECIAL)) {
                if (flags & IDX(CELL_FLAG_REVEALED_POWERUP)) {
                    tier = 1;
                } else {
                    switch (reg->GetCurrentState()->GetLevelArea()) {
                        case AREA_HIGH_ON_SWEETZ:
                        case AREA_HIGH_ROLLERZ:
                        case AREA_GRUNTZ_IN_SPACE:
                            tier = 1;
                            break;
                        case AREA_HONEY_I_SHRUNK_THE_GRUNTZ:
                            break;
                        default:

                            if (::PtInRect(reg->GetViewBounds(), m_targetPxX, m_targetPxY)) {
                                CreateParticlez(
                                    reg->World()->ChildGroup(),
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
            if (::PtInRect(reg->GetViewBounds(), m_targetPxX, m_targetPxY)) {
                CreateParticlez(
                    reg->World()->ChildGroup(),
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
    CAnimationSequence* sprite;
    if (tier != 0) {
        sprite = m_animations[PROJECTILE_ANIM_FALL];
        if (sprite != NULL) {
            goto animate;
        }
    } else {
        sprite = m_animations[PROJECTILE_ANIM_IMPACT];
        if (sprite != NULL) {
            goto animate;
        }
    }
    SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
    return;

animate:
    SwitchAnimation(sprite);
}

RVA(0x000e05e0, 0x4e)
i32 CProjectile::AdvanceAnimationAndDeleteWhenComplete() {
    m_wwdObject->Show();

    m_wwdObject->GetAnimationCursor().Advance(g_engineFrameDelta);
    CWwdSpriteObject* sprite = m_wwdObject;
    if (sprite->GetAnimationCursor().IsComplete()) {
        sprite->AddFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
    }
    return 0;
}

RVA(0x000e0650, 0x2b)
CBoomerang::CBoomerang(CGameObject* owner) : CProjectile(owner) {

    SetObjectFlags(WWD_GAME_OBJECT_FLAGS_CULL_SOUND_ALWAYS_ACTIVE);
}

RVA(0x000e0690, 0x1a9)
i32 CBoomerang::LaunchProjectile(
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
        == 0) {
        return 0;
    }
    double timePerTile = static_cast<double>(m_timePerTile);
    double angularRate = 3.1415927 / ((timePerTile / 32.0) * m_flightDist);
    CWwdSpriteObject* projectileObject = m_object;
    m_launchX = projectileObject->m_screenX;
    m_launchY = projectileObject->m_screenY;
    double orbitCenterY =
        (static_cast<double>(m_targetPxY) + static_cast<double>(projectileObject->m_screenY)) * 0.5;
    m_orbitCenterX =
        (static_cast<double>(m_targetPxX) + static_cast<double>(projectileObject->m_screenX)) * 0.5;
    m_orbitCenterY = orbitCenterY;
    m_orbitRadiusX = m_orbitCenterX - static_cast<double>(m_launchX);
    m_orbitRadiusY = orbitCenterY - static_cast<double>(m_launchY);
    m_orbitAngle = 0.0;
    m_velScale = angularRate;
    CGrunt* sourceGrunt = g_gameReg->GetTriggerMgr()->UnitAt(sourcePlayerIndex, sourceUnitIndex);
    if (sourceGrunt != NULL) {
        sourceGrunt->StartHold(static_cast<i32>((timePerTile * m_flightDist * 0.0625 - (-500.0))));
        sourceGrunt->RecycleCoords();
    }
    m_returning = false;
    return 1;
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
        ScanTargets(1);
        if (m_shadow != NULL) {
            m_shadow->AddFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
            m_shadow = NULL;
        }
        SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
        return;
    }
    ScanTargets(0);

    sinAngle = sin(m_orbitAngle);
    cosAngle = cos(m_orbitAngle);
    double radiusX = m_orbitRadiusX;
    double negRadiusY = -m_orbitRadiusY;
    double angleDelta = static_cast<double>(g_frameDelta) * m_velScale;
    double xSinTerm = negRadiusY * sinAngle;
    double xCosTerm = radiusX * cosAngle;
    double ySinTerm = radiusX * sinAngle;
    double yCosTerm = negRadiusY * cosAngle;
    m_posX = xSinTerm - xCosTerm;
    m_posY = ySinTerm + yCosTerm;
    m_posX = m_orbitCenterX + m_posX;
    m_posY = m_orbitCenterY + m_posY;
    m_orbitAngle = angleDelta + m_orbitAngle;
    SET_SCREEN_POS(m_object, static_cast<i32>(m_posX), static_cast<i32>(m_posY));
    if (m_shadow != NULL) {
        SET_SCREEN_POS(m_shadow, static_cast<i32>(m_posX), static_cast<i32>(m_posY));
    }
}

RVA(0x000e0b10, 0x1bd)
void CProjectile::ScanTargets(i32 impact) {
    i32 playerIndex = 0;
    RECT box;
    SET_RECT_XY_EXTENTS(
        box,
        m_object->m_screenX - 0x10,
        box.left + 0x20,
        m_object->m_screenY - 0x10,
        box.top + 0x20
    );
    i32 playerBase = 0;
    i32 gridIndex;
    i32 unitIndex;
    while (playerBase < 0x3c) {
        unitIndex = 0;
        gridIndex = playerBase;
        for (; unitIndex < 0xf; unitIndex++, gridIndex++) {
            CGrunt* g = g_gameReg->GetTriggerMgr()->m_units[gridIndex];
            if (g == NULL) {
                continue;
            }
            if (g->IsEntranceCommitted() == false) {
                continue;
            }
            i32 gx = g->GetSpriteObject()->m_screenX - 7;
            i32 gy = g->GetSpriteObject()->m_screenY - 7;
            i32 gxhi = gx + 0xe;
            i32 gyhi = gy + 0xe;
            if (box.left > gxhi) {
                continue;
            }
            if (box.right < gx) {
                continue;
            }
            if (box.top > gyhi) {
                continue;
            }
            if (box.bottom < gy) {
                continue;
            }
            if (m_sourcePlayerIndex == playerIndex && m_sourceUnitIndex == unitIndex) {

                if (impact != 0 && g->IsEntranceCommitted() != false
                    && g->GetActivePickupType() == PICKUP_NONE) {
                    g->ApplyPickup(PICKUP_BOOMERANG, 1, 0, 0);
                }
                return;
            }

            i32 hitPlayerIndex = g->GetPlayerIndex();
            i32 hitUnitIndex = g->GetUnitIndex();
            for (POSITION pos = m_hitList.GetHeadPosition(); pos != NULL;) {

                Coord* k = static_cast<Coord*>(m_hitList.GetNext(pos));
                if (k->m_x == hitPlayerIndex && k->m_y == hitUnitIndex) {
                    return;
                }
            }

            Coord identity;
            Coord* slot = g_coordPool.PopCopy(*identity.Set(hitPlayerIndex, hitUnitIndex));
            m_hitList.AddTail(slot);
            g->StepCombatReaction(
                m_weaponType,
                1,
                m_sourcePlayerIndex,
                m_sourceUnitIndex,
                m_sourcePxX,
                m_sourcePxY,
                1,
                PICKUP_NONE
            );
        }
        playerIndex++;
        playerBase += TM_UNITS_PER_PLAYER;
    }
}

// @early-stop
RVA(0x000e0d40, 0x6c2)
i32 CProjectile::SerializeDispatch(
    CFileMemBase* s,
    SerialMode mode,
    LogicTypeId typeId,
    CGameObject* object
) {
    CGameWorld* reg = g_gameReg->World();
    if (reg == NULL) {
        return 0;
    }

    char buf[SERIAL_NAME_LEN];

    switch (mode) {
        case SERIAL_LOAD: {
            m_sound = NULL;
            s->Read(&m_weaponType, sizeof(m_weaponType));
            s->Read(&m_sourcePlayerIndex, sizeof(m_sourcePlayerIndex));
            s->Read(&m_sourceUnitIndex, sizeof(m_sourceUnitIndex));
            s->Read(&m_targetPxX, sizeof(m_targetPxX));
            s->Read(&m_targetPxY, sizeof(m_targetPxY));
            s->Read(&m_flightDist, sizeof(m_flightDist));
            s->Read(&m_timePerTile, sizeof(m_timePerTile));
            s->Read(&m_velScale, sizeof(m_velScale));
            s->Read(&m_posX, sizeof(m_posX));
            s->Read(&m_posY, sizeof(m_posY));
            s->Read(&m_velX, sizeof(m_velX));
            s->Read(&m_velY, sizeof(m_velY));
            s->Read(&m_roundX, sizeof(m_roundX));
            s->Read(&m_roundY, sizeof(m_roundY));
            s->Read(&m_curX, sizeof(m_curX));
            s->Read(&m_curY, sizeof(m_curY));
            s->Read(&m_isArcing, sizeof(m_isArcing));
            s->Read(&m_arrived, sizeof(m_arrived));
            s->Read(&m_sourcePxX, sizeof(m_sourcePxX));
            s->Read(&m_sourcePxY, sizeof(m_sourcePxY));

            for (i32 ni = 0; ni < 7; ni++) {
                SERIAL_READ_ANIMATION(s, reg, buf, m_animations[ni]);
            }

            g_serialCounter++;
            i32 count;
            s->Read(&count, sizeof(count));
            m_shadow =
                LookupSpriteObjectById(reg->ChildGroup()->m_registeredGameObjectsById, count);
            if (m_shadow == NULL && count != 0) {
                return 0;
            }

            s->Read(&count, sizeof(count));
            for (i32 ci = 0; ci < count; ci++) {
                Coord* payload = g_coordPool.Pop();
                s->Read(payload, sizeof(Coord));
                m_hitList.AddTail(payload);
            }
            break;
        }

        case SERIAL_SAVE: {
            s->Write(&m_weaponType, sizeof(m_weaponType));
            s->Write(&m_sourcePlayerIndex, sizeof(m_sourcePlayerIndex));
            s->Write(&m_sourceUnitIndex, sizeof(m_sourceUnitIndex));
            s->Write(&m_targetPxX, sizeof(m_targetPxX));
            s->Write(&m_targetPxY, sizeof(m_targetPxY));
            s->Write(&m_flightDist, sizeof(m_flightDist));
            s->Write(&m_timePerTile, sizeof(m_timePerTile));
            s->Write(&m_velScale, sizeof(m_velScale));
            s->Write(&m_posX, sizeof(m_posX));
            s->Write(&m_posY, sizeof(m_posY));
            s->Write(&m_velX, sizeof(m_velX));
            s->Write(&m_velY, sizeof(m_velY));
            s->Write(&m_roundX, sizeof(m_roundX));
            s->Write(&m_roundY, sizeof(m_roundY));
            s->Write(&m_curX, sizeof(m_curX));
            s->Write(&m_curY, sizeof(m_curY));
            s->Write(&m_isArcing, sizeof(m_isArcing));
            s->Write(&m_arrived, sizeof(m_arrived));
            s->Write(&m_sourcePxX, sizeof(m_sourcePxX));
            s->Write(&m_sourcePxY, sizeof(m_sourcePxY));

            CAnimationSequence** fp = m_animations;
            for (i32 fi = 0; fi < 7; fi++) {
                SERIAL_WRITE_ANIMATION(s, reg, buf, *fp);
                fp++;
            }

            g_serialCounter++;
            i32 count = 0;
            if (m_shadow != NULL) {
                count = m_shadow->GetObjectId();
            }
            s->Write(&count, sizeof(count));

            count = m_hitList.GetCount();
            s->Write(&count, sizeof(count));

            POSITION pos = m_hitList.GetHeadPosition();
            while (pos != NULL) {
                s->Write(m_hitList.GetNext(pos), sizeof(Coord));
            }
            break;
        }
    }

    i32 ok = CMovingLogic::SerializeDispatch(s, mode, typeId, object);
    if (ok == 0) {
        return ok;
    }
    if (!SerializeAnimationState(s, mode, typeId, object)) {
        return 0;
    }
    return 1;
}

RVA(0x000e15d0, 0x155)
i32 CBoomerang::SerializeDispatch(
    CFileMemBase* ar,
    SerialMode mode,
    LogicTypeId typeId,
    CGameObject* object
) {
    if (g_gameReg->World() == NULL) {
        return 0;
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
    return CProjectile::SerializeDispatch(ar, mode, typeId, object) ? 1 : 0;
}

RVA_DYNINIT(0x000e1790, 0xa, CActRegPool<CTimeBomb>::s_table)
RVA_DYNINIT(0x000e17b0, 0x15, CActRegPool<CTimeBomb>::s_table)
RVA_DYNINIT(0x000e17e0, 0xe, CActRegPool<CTimeBomb>::s_table)
RVA_DYNINIT(0x000e1800, 0x1f, CActRegPool<CTimeBomb>::s_table)
template<> DATA(0x0024c780)
CActReg CActRegPool<CTimeBomb>::s_table(ACT_ID_FIRST, ACT_ID_LAST);

RVA(0x000e1830, 0x102)
void CTimeBomb::FireActivation(i32 coord) {
    DispatchRegisteredAct(this, coord);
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
    CWwdSpriteObject* sprite = m_object;
    sprite->SetSortKey(SORTKEY_PROJECTILE);
    SetImageSetByName("GAME_TIMEBOMB");
    SET_ANIMATION_ACT("A");
    i32 fastPhaseDurationMs = m_object->m_damage;
    m_previousAnimation = m_wwdObject->m_animationCursor.GetAnimation();
    if (fastPhaseDurationMs > 0) {
        m_wwdObject->SetAnimationByName("GAME_TIMEBOMBFAST", 0);
        m_phaseTimer.Start(m_object->m_damage);
        m_fastPhase = true;
    } else {
        m_wwdObject->SetAnimationByName("GAME_TIMEBOMBSLOW", 0);
        m_phaseTimer.Start(g_buteMgr.GetDword("Projectile", "TimeBombSlowTime", 0xfa0));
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

// @early-stop
RVA(0x000e1e60, 0x1ac)
i32 CTimeBomb::UpdateCountdown() {
    i32 cellFlags = g_gameReg->GetTileGrid()->CellFlagsAt(
        m_object->m_screenX >> TILE_SHIFT_PX,
        m_object->m_screenY >> TILE_SHIFT_PX
    );
    if ((cellFlags & BRICKZ_BLOCKED_MASK) || (cellFlags & IDX(CELL_FLAG_SPECIAL))) {
        SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_PENDING_DELETE));
        TBombGridClear(m_object);
        return 0;
    }
    m_wwdObject->GetAnimationCursor().Advance(g_engineFrameDelta);

    if (m_phaseTimer.Expired()) {
        if (m_fastPhase == false) {
            SwitchAnimationByName("GAME_TIMEBOMBFAST", 0);
            m_phaseTimer.Start(g_buteMgr.GetDword("Projectile", "TimeBombFastTime", 0x3e8));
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
i32 CTimeBomb::SerializeDispatch(
    CFileMemBase* arc,
    SerialMode mode,
    LogicTypeId typeId,
    CGameObject* object
) {
    if (g_gameReg->World() == NULL) {
        return 0;
    }
    CFileMemBase* sa = static_cast<CFileMemBase*>(arc);
    m_phaseTimer.Serialize(sa, mode, typeId, object);
    switch (mode) {
        case SERIAL_LOAD:
            sa->Read(&m_fastPhase, sizeof(m_fastPhase));
            break;
        case SERIAL_SAVE:
            sa->Write(&m_fastPhase, sizeof(m_fastPhase));
            break;
    }
    SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE_FROM(arc, sa, mode, typeId, object)
}

RVA(0x000e2190, 0x83)
i32 CProjectile::LaunchSound(const char* key) {
    CGruntzMgr* gameMgr;
    CGameWorld* world;
    SoundCue* cue;
    if (m_sound != NULL) {
        goto fail;
    }
    gameMgr = g_gameReg;
    if (gameMgr->IsSoundEnabled() == false) {
        goto fail;
    }
    world = gameMgr->World();
    cue = world->SoundRegistry()->FindCue(key);
    if (cue == NULL) {
        goto fail;
    }
    if (cue->GetSound() == NULL) {
        goto fail;
    }

    m_sound = static_cast<SoundBuffer*>(cue->GetSound()->AcquireInstance());
    if (m_sound != NULL) {
        m_sound->ApplyAndPlay(g_gameReg->GetSoundVolume(), 0, 0, true);
        return 1;
    }
fail:
    return 0;
}
