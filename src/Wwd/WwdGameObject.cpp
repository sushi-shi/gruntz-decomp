#include <StdAfx.h>

#include <rva.h>

#include <DDrawMgr/ColorDepth.h>
#include <DDrawMgr/DDrawChildGroup.h>
#include <DDrawMgr/DDrawShadeBlit.h>
#include <DDrawMgr/DDrawSubMgrPages.h>
#include <DDrawMgr/DDrawSurfaceMgr.h>
#include <DDrawMgr/DDrawSurfacePair.h>
#include <DDrawMgr/DDrawWorker.h>
#include <DDrawMgr/DDrawWorkerRegistry.h>
#include <DDrawMgr/DDSurface.h>
#include <DDrawMgr/DrawSubWorkerInline.h>
#include <DDrawMgr/LogicRecord.h>
#include <DDrawMgr/LogicRecordRegistry.h>
#include <DDrawMgr/WorkerLookup.h>
#include <Enums.h>
#include <Globals.h>
#include <Gruntz/AniAdvanceCursor.h>
#include <Gruntz/AniElement.h>
#include <Gruntz/AnimationRegistry.h>
#include <Gruntz/FrameClock.h>
#include <Gruntz/GameLevel.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/SoundCue.h>
#include <Gruntz/SoundCueRegistry.h>
#include <Gruntz/Sprite.h>
#include <Gruntz/UserLogic.h>
#include <Gruntz/WwdGameObject.h>
#include <Image/CImage.h>
#include <Image/ImageSet.h>
#include <Ints.h>
#include <Io/FileMem.h>
#include <RezMgr/rezmgr.h>
#include <SafeDelete.h>
#include <Utils/MapTyped.h>
#include <Wap32/CoordUnset.h>
#include <Wap32/Object.h>
#include <Wap32/WapObj.h>
#include <Wwd/LogicRecordEvent.h>
#include <Wwd/WwdGameObjectFamily.h>
#include <Wwd/WwdGameObjectInline.h>
#include <Wwd/WwdSpriteAnimationInline.h>

#include <ddraw.h>
#include <stdlib.h>
#include <string.h>

DATA(0x002bf674)
b32 g_logicTypesRegistered;

RVA(0x001504d0, 0x6c)
void CWwdSpriteObject::SetImageFrameByName(const char* name, i32 frame) {
    CImageSet* spr = GetWorld()->FindImageSet(name);
    m_imageSet = spr;
    SetImageFrame(frame);
}

RVA(0x00150540, 0x65)
void CWwdSpriteObject::SetImageSetByName(const char* name) {
    CImageSet* spr = GetWorld()->FindImageSet(name);
    m_imageSet = spr;
    if (spr) {
        i32 n = spr->GetMinIndex();
        m_frameIndex = n;
        m_frameImage = spr->GetAt(n);
    }
}

RVA(0x001505b0, 0x5e)
BOOL CWwdSpriteObject::SetAnimationByName(const char* name, BOOL advanceImmediately) {
    CAnimationSequence* animation =
        MapFind<CAnimationSequence>(GetWorld()->GetAnimationRegistry()->m_animations, name);
    if (!animation) {
        return FALSE;
    }
    SET_ANIMATION_AND_MAYBE_ADVANCE(this, animation, advanceImmediately)
    return TRUE;
}

RVA(0x00150610, 0x41)
BOOL CWwdSpriteObject::SetSoundCueByName(const char* name) {
    SoundCue* cue = GetWorld()->SoundRegistry()->FindCue(name);
    if (cue == NULL) {
        return FALSE;
    }
    m_soundCue = cue;
    return TRUE;
}

RVA(0x00150660, 0x49)
void CWwdSpriteObject::BltDirty(CRenderBuffer* dst, CRenderBuffer* src) {

    m_shadow = m_dirty;
    if (m_dirty.m_armed != -1) {
        RECT* r = &m_dirty.m_rect;
        dst->GetSurface()->BltFast(r->left, r->top, src->GetSurface(), r, DDBLTFAST_WAIT);
        m_dirty.Invalidate();
    }
}

RVA(0x001506b0, 0x1ec)
void CWwdSpriteObject::BltDirtyEx(
    CRenderSurface* dst,
    CRenderBuffer* src,
    CRenderBuffer* restoreSrc
) {
    if (m_dirty.IsValid() && m_shadow.IsValid()) {
        RECT ir;
        if (IntersectRect(&ir, &m_dirty.m_rect, &m_shadow.m_rect)) {
            UnionRect(&ir, &m_dirty.m_rect, &m_shadow.m_rect);
            CPoint pos;
            CSize size;
            pos = CPoint(ir.left, ir.top);
            size = CSize(ir.right - ir.left + 1, ir.bottom - ir.top + 1);
            dst->BlitDirtyRect(src, pos, size);
        } else {
            dst->BlitDirtyRect(src, m_dirty.m_position, m_dirty.m_size);
            dst->BlitDirtyRect(src, m_shadow.m_position, m_shadow.m_size);
        }
    } else if (m_dirty.IsValid()) {
        dst->BlitDirtyRect(src, m_dirty.m_position, m_dirty.m_size);
    } else if (m_shadow.IsValid()) {
        dst->BlitDirtyRect(src, m_shadow.m_position, m_shadow.m_size);
    }
}

RVA(0x001508a0, 0x117)
void CWwdSpriteObject::BltDirtyRegions(
    CRenderBuffer* dst,
    CRenderBuffer* src,
    CRenderBuffer* restoreSrc
) {
    if (m_dirty.IsValid() && m_shadow.IsValid()) {
        RECT ir;
        if (IntersectRect(&ir, &m_dirty.m_rect, &m_shadow.m_rect)) {
            UnionRect(&ir, &m_dirty.m_rect, &m_shadow.m_rect);
            CPoint pos(ir.left, ir.top);
            CSize size(ir.right - ir.left + 1, ir.bottom - ir.top + 1);
            dst->BlitDirtyRect(src, pos, size);
        } else {
            dst->BlitDirtyRect(src, m_dirty.m_position, m_dirty.m_size);
            dst->BlitDirtyRect(src, m_shadow.m_position, m_shadow.m_size);
        }
    } else if (m_dirty.IsValid()) {
        dst->BlitDirtyRect(src, m_dirty.m_position, m_dirty.m_size);
    } else if (m_shadow.IsValid()) {
        dst->BlitDirtyRect(src, m_shadow.m_position, m_shadow.m_size);
    }
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x001509c0, 0xab)
BOOL CWwdSpriteObject::IntersectsViewport() {
    if (m_frameImage == NULL) {
        return FALSE;
    }
    i32 left = m_screenX - m_frameImage->GetAnchorX();
    i32 right = m_screenX + m_frameImage->GetAnchorX();
    i32 top = m_screenY - m_frameImage->GetAnchorY();
    i32 bottom = m_screenY + m_frameImage->GetAnchorY();
    if (HAS(static_cast<WwdGameObjectFlags>(m_flags), WWD_GAME_OBJECT_FLAG_WORLD_SPACE)) {

        RECT* r = GetWorld()->GetLevel()->m_mainPlane->GetPlaneViewRect();
        if (right < r->left) {
            return FALSE;
        }
        if (left > r->right) {
            return FALSE;
        }
        if (bottom < r->top) {
            return FALSE;
        }
        return top <= r->bottom;
    } else {

        CDDrawFrontSurface* g = GetWorld()->GetDisplayBuffers()->GetFrontSurface();

        i32 gw = g->GetWidth();
        i32 gh = g->GetHeight();
        if (right < 0) {
            return FALSE;
        }
        if (left >= gw) {
            return FALSE;
        }
        if (bottom < 0) {
            return FALSE;
        }
        return top < gh;
    }
}

RVA(0x00150a70, 0x89)
BOOL CWwdSpriteObject::SerializeDispatch(
    CFileMemBase* ar,
    SerialMode mode,
    LogicTypeId typeId,
    CGameObject* object
) {
    if (ar == NULL) {
        return FALSE;
    }
    if (m_animationCursor.SerializeDispatch(ar, mode, typeId, object) == 0) {
        return FALSE;
    }
    switch (mode) {
        case SERIAL_SAVE:
            if (WriteSpriteState(ar) == 0) {
                return FALSE;
            }
            break;
        case SERIAL_LOAD:
            if (ReadSpriteState(ar) == 0) {
                return FALSE;
            }
            break;
    }
    return CGameObject::SerializeDispatch(ar, mode, typeId, object) != 0;
}

RVA(0x00150b00, 0x12b)
BOOL CWwdSpriteObject::WriteSpriteState(CFileMemBase* stream) {
    CFileMemBase* ar = stream;
    if (ar == NULL) {
        return FALSE;
    }
    ar->Write(&m_reserved18c, sizeof(m_reserved18c));
    ar->Write(&m_frameIndex, sizeof(m_frameIndex));
    BOOL hasFrameImage = FALSE;
    if (m_frameImage != NULL) {
        hasFrameImage = TRUE;
    }
    ar->Write(&hasFrameImage, sizeof(hasFrameImage));

    char tmp[0x100];
    memset(tmp, 0, SERIAL_NAME_LEN);
    if (m_imageSet != NULL) {
        strcpy(tmp, m_imageSet->GetName());
    }
    ar->Write(tmp, SERIAL_NAME_LEN);

    memset(tmp, 0, SERIAL_NAME_LEN);
    {
        strcpy(tmp, GetWorld()->SoundRegistry()->FindCueKey(m_soundCue));
    }
    ar->Write(tmp, SERIAL_NAME_LEN);
    return TRUE;
}

RVA(0x00150c30, 0x130)
BOOL CWwdSpriteObject::ReadSpriteState(CFileMemBase* stream) {
    CFileMemBase* ar = stream;
    if (ar == NULL) {
        return FALSE;
    }
    ar->Read(&m_reserved18c, sizeof(m_reserved18c));
    ar->Read(&m_frameIndex, sizeof(m_frameIndex));
    BOOL hasFrameImage;
    ar->Read(&hasFrameImage, sizeof(hasFrameImage));
    m_imageSet = NULL;

    char name[0x100];
    ar->Read(name, SERIAL_NAME_LEN);
    if (strlen(name) != 0) {

        CImageSet* imageSet = GetWorld()->FindImageSet(name);
        m_imageSet = imageSet;
        if (imageSet != NULL && hasFrameImage == TRUE) {
            i32 idx = m_frameIndex;
            CImage* frame = imageSet->GetAt(idx);
            m_frameImage = frame;
        }
    }

    m_soundCue = NULL;
    ar->Read(name, SERIAL_NAME_LEN);
    if (strlen(name) != 0) {

        CGameWorld* mgr = GetWorld();
        SoundCue* found = mgr->SoundRegistry()->FindCue(name);
        m_soundCue = found;
    }
    return TRUE;
}

// @early-stop
RVA(0x00150d60, 0x14d)
BOOL CGameObject::Setup(i32 x, i32 y, i32 sortKey, CLogicRecord* logicTemplate) {
    CRenderState::SetPosition(x, y);
    m_screenX = x;
    m_screenY = y;
    m_sortKey = sortKey;
    m_spawnX = x;
    CLogicRecord* record = m_logicRecord;
    m_spawnY = y;
    m_spawnSortKey = sortKey;
    m_strideX = 10;
    m_strideY = 10;
    m_points = 0;
    m_score = 0;
    m_health = 0;
    m_smarts = 0;
    m_powerup = 0;
    m_damage = 0;
    m_direction = 0;
    m_faceDirection = 0;
    m_speedX = 0;
    m_speedY = 0;
    m_reservede0 = 0;
    m_reserved180 = 0;

    if (record->Init(logicTemplate->GetDispatch(), logicTemplate->m_flags) == 0) {
        return FALSE;
    }
    m_hitLogic = NULL;
    m_attackLogic = NULL;
    m_collisionLogic = NULL;
    m_hitSource = NULL;
    m_attackTarget = NULL;
    m_hitOther = NULL;
    m_objectType = WWD_OBJECT_TYPE_NONE;
    m_hitTypeFlags = WWD_OBJECT_TYPE_NONE;
    m_attackTypeMask = WWD_OBJECT_TYPE_NONE;
    m_collMask = WWD_OBJECT_TYPE_NONE;
    m_extent.left = COORD_UNSET;
    m_area.left = COORD_UNSET;
    m_switchRect.left = COORD_UNSET;
    m_region.m_object = this;
    m_region.m_x = m_screenX;
    m_region.m_y = m_screenY;
    LogicRecordFlags logicFlags = static_cast<LogicRecordFlags>(m_logicRecord->m_flags);
    if (HAS(logicFlags, LOGIC_RECORD_FLAG_LARGE_ACTIVE_REGION)) {
        m_flags |= IDX(WWD_GAME_OBJECT_FLAG_LARGE_ACTIVE_REGION);
        return TRUE;
    }
    if (HAS(logicFlags, LOGIC_RECORD_FLAG_SMALL_ACTIVE_REGION)) {
        m_flags |= IDX(WWD_GAME_OBJECT_FLAG_SMALL_ACTIVE_REGION);
    }
    return TRUE;
}

RVA(0x00150eb0, 0x98)
BOOL CGameObject::EnsureHitLogic(CLogicRecord* logicTemplate) {
    if (logicTemplate == NULL) {
        return FALSE;
    }
    if (m_hitLogic != NULL) {
        m_hitLogic->Unload();
    } else {
        m_hitLogic = new CLogicRecord(m_world, m_id);
    }
    if (m_hitLogic == NULL) {
        return FALSE;
    }

    return m_hitLogic->Init(logicTemplate->GetDispatch(), 0);
}

RVA(0x00150f50, 0x35)
void CGameObject::AddLogicHit(char* key) {
    EnsureHitLogic(MapFind<CLogicRecord>(GetWorld()->GetLogicRegistry()->m_templatesByName, key));
}

RVA(0x00150f90, 0x98)
BOOL CGameObject::EnsureAttackLogic(CLogicRecord* logicTemplate) {
    if (logicTemplate == NULL) {
        return FALSE;
    }
    if (m_attackLogic != NULL) {
        m_attackLogic->Unload();
    } else {
        m_attackLogic = new CLogicRecord(m_world, m_id);
    }
    if (m_attackLogic == NULL) {
        return FALSE;
    }

    return m_attackLogic->Init(logicTemplate->GetDispatch(), 0);
}

RVA(0x00151030, 0x35)
void CGameObject::AddLogicAttack(char* key) {
    EnsureAttackLogic(
        MapFind<CLogicRecord>(GetWorld()->GetLogicRegistry()->m_templatesByName, key)
    );
}

RVA(0x00151070, 0x98)
BOOL CGameObject::EnsureBumpLogic(CLogicRecord* logicTemplate) {
    if (logicTemplate == NULL) {
        return FALSE;
    }
    if (m_collisionLogic != NULL) {
        m_collisionLogic->Unload();
    } else {
        m_collisionLogic = new CLogicRecord(m_world, m_id);
    }
    if (m_collisionLogic == NULL) {
        return FALSE;
    }

    return m_collisionLogic->Init(logicTemplate->GetDispatch(), 0);
}

RVA(0x00151110, 0x35)
void CGameObject::AddLogicBump(char* key) {
    EnsureBumpLogic(MapFind<CLogicRecord>(GetWorld()->GetLogicRegistry()->m_templatesByName, key));
}

// @early-stop
RVA(0x00151150, 0x190)
BOOL CGameObject::SerializeDispatch(
    CFileMemBase* ar,
    SerialMode mode,
    LogicTypeId typeId,
    CGameObject* object
) {
    if (ar == NULL) {
        return FALSE;
    }

    switch (mode) {
        case SERIAL_PRESAVE:
            m_carrierId = 0;
            if (m_carrier != NULL) {
                m_carrierId = m_carrier->GetObjectId();
            }
            if (!NotifyLogicForEventCode(this, ACT_PREPARE_SAVE)) {
                return FALSE;
            }
            break;
        case SERIAL_SAVE:
            if (Serialize(ar) == 0) {
                return FALSE;
            }
            if (!NotifyLogicForEventCode(this, ACT_AFTER_SAVE)) {
                return FALSE;
            }
            break;
        case SERIAL_LOAD:
            if (SerializeObjectState(ar) == 0) {
                return FALSE;
            }
            if (!NotifyLogicForEventCode(this, ACT_AFTER_LOAD)) {
                return FALSE;
            }
            break;
        case SERIAL_POSTLOAD: {
            i32 node = m_carrierId;
            if (node != 0) {
                CWwdGameObject* found = NULL;
                if (MapLookup(
                        GetWorld()->ChildGroup()->m_registeredGameObjectsById,
                        reinterpret_cast<void*>(node), // API-forced: id-keyed map
                        found
                    )
                    == FALSE) {
                    found = NULL;
                }
                m_carrier = found;
            } else {
                m_carrier = NULL;
            }
            if (!NotifyLogicForEventCode(this, ACT_AFTER_LOAD_REFERENCES)) {
                return FALSE;
            }
            break;
        }
    }
    return m_logicRecord->SerializeDispatch(ar, mode, typeId, object) != 0;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x001512e0, 0x35)
BOOL CGameObject::PrepareSave(CFileMemBase* ar) {
    if (ar == NULL) {
        return FALSE;
    }
    m_carrierId = 0;
    if (m_carrier != NULL) {
        m_carrierId = m_carrier->GetObjectId();
    }
    return TRUE;
}

RVA(0x00151320, 0x454)
BOOL CGameObject::Serialize(CFileMemBase* arParam) {
    CFileMemBase* ar = arParam;
    if (ar == NULL) {
        return FALSE;
    }

    ar->Write(&m_shadow, sizeof(m_shadow));

    char tmp[SERIAL_NAME_LEN];
    memset(tmp, 0, sizeof(tmp));
    strcpy(tmp, m_name);
    ar->Write(tmp, SERIAL_NAME_LEN);

    ar->Write(&m_moveMode, sizeof(m_moveMode));
    ar->Write(&m_objectType, sizeof(m_objectType));
    ar->Write(&m_hitTypeFlags, sizeof(m_hitTypeFlags));
    ar->Write(&m_attackTypeMask, sizeof(m_attackTypeMask));
    ar->Write(&m_collMask, sizeof(m_collMask));
    ar->Write(&m_strideX, sizeof(m_strideX));
    ar->Write(&m_strideY, sizeof(m_strideY));
    ar->Write(&m_reserved100, sizeof(m_reserved100));
    ar->Write(&m_spawnX, sizeof(m_spawnX));
    ar->Write(&m_spawnY, sizeof(m_spawnY));
    ar->Write(&m_spawnSortKey, sizeof(m_spawnSortKey));
    ar->Write(&m_reserved110, sizeof(m_reserved110));
    ar->Write(&m_score, sizeof(m_score));
    ar->Write(&m_points, sizeof(m_points));
    ar->Write(&m_powerup, sizeof(m_powerup));
    ar->Write(&m_damage, sizeof(m_damage));
    ar->Write(&m_smarts, sizeof(m_smarts));
    ar->Write(&m_health, sizeof(m_health));
    ar->Write(&m_direction, sizeof(m_direction));
    ar->Write(&m_faceDirection, sizeof(m_faceDirection));
    ar->Write(&m_extent.left, sizeof(m_extent));
    ar->Write(&m_area.left, sizeof(m_area));
    ar->Write(&m_switchRect.left, sizeof(m_switchRect));
    ar->Write(&m_speedX, sizeof(m_speedX));
    ar->Write(&m_speedY, sizeof(m_speedY));
    ar->Write(&m_reserved16c, sizeof(m_reserved16c));
    ar->Write(&m_reserved170, sizeof(m_reserved170));
    ar->Write(&m_deltaX, sizeof(m_deltaX));
    ar->Write(&m_deltaY, sizeof(m_deltaY));
    ar->Write(&m_reserved17c, sizeof(m_reserved17c));
    ar->Write(&m_reserved180, sizeof(m_reserved180));
    ar->Write(&m_imageOffsetX, sizeof(m_imageOffsetX));
    ar->Write(&m_imageOffsetY, sizeof(m_imageOffsetY));
    ar->Write(&m_dirty, sizeof(m_dirty));
    ar->Write(&m_stateFlags, sizeof(m_stateFlags));
    ar->Write(&m_flashCountdown, sizeof(m_flashCountdown));
    ar->Write(&m_flashInterval, sizeof(m_flashInterval));
    ar->Write(&m_shadeMode, sizeof(m_shadeMode));
    ar->Write(&m_fillFraction, sizeof(m_fillFraction));
    ar->Write(&m_hasShadeOverride, sizeof(m_hasShadeOverride));
    ar->Write(&m_clip.left, sizeof(m_clip));
    ar->Write(&m_id, sizeof(m_id));
    ar->Write(&m_flags, sizeof(m_flags));
    ar->Write(&m_carrierId, sizeof(m_carrierId));

    memset(tmp, 0, sizeof(tmp));
    if (m_hitLogic != NULL) {
        strcpy(tmp, GetWorld()->GetLogicRegistry()->FindLogicTypeKey(m_hitLogic));
    }
    ar->Write(tmp, SERIAL_NAME_LEN);

    memset(tmp, 0, sizeof(tmp));
    if (m_attackLogic != NULL) {
        strcpy(tmp, GetWorld()->GetLogicRegistry()->FindLogicTypeKey(m_attackLogic));
    }
    ar->Write(tmp, SERIAL_NAME_LEN);

    memset(tmp, 0, sizeof(tmp));
    if (m_collisionLogic != NULL) {
        strcpy(tmp, GetWorld()->GetLogicRegistry()->FindLogicTypeKey(m_collisionLogic));
    }
    ar->Write(tmp, SERIAL_NAME_LEN);
    return TRUE;
}

RVA(0x00151780, 0x40d)
BOOL CGameObject::SerializeObjectState(CFileMemBase* arParam) {
    CFileMemBase* ar = arParam;
    if (ar == NULL) {
        return FALSE;
    }

    ar->Read(&m_shadow, sizeof(m_shadow));

    char name[SERIAL_NAME_LEN];
    ar->Read(name, SERIAL_NAME_LEN);
    m_name = name;

    ar->Read(&m_moveMode, sizeof(m_moveMode));
    ar->Read(&m_objectType, sizeof(m_objectType));
    ar->Read(&m_hitTypeFlags, sizeof(m_hitTypeFlags));
    ar->Read(&m_attackTypeMask, sizeof(m_attackTypeMask));
    ar->Read(&m_collMask, sizeof(m_collMask));
    ar->Read(&m_strideX, sizeof(m_strideX));
    ar->Read(&m_strideY, sizeof(m_strideY));
    ar->Read(&m_reserved100, sizeof(m_reserved100));
    ar->Read(&m_spawnX, sizeof(m_spawnX));
    ar->Read(&m_spawnY, sizeof(m_spawnY));
    ar->Read(&m_spawnSortKey, sizeof(m_spawnSortKey));
    ar->Read(&m_reserved110, sizeof(m_reserved110));
    ar->Read(&m_score, sizeof(m_score));
    ar->Read(&m_points, sizeof(m_points));
    ar->Read(&m_powerup, sizeof(m_powerup));
    ar->Read(&m_damage, sizeof(m_damage));
    ar->Read(&m_smarts, sizeof(m_smarts));
    ar->Read(&m_health, sizeof(m_health));
    ar->Read(&m_direction, sizeof(m_direction));
    ar->Read(&m_faceDirection, sizeof(m_faceDirection));
    ar->Read(&m_extent.left, sizeof(m_extent));
    ar->Read(&m_area.left, sizeof(m_area));
    ar->Read(&m_switchRect.left, sizeof(m_switchRect));
    ar->Read(&m_speedX, sizeof(m_speedX));
    ar->Read(&m_speedY, sizeof(m_speedY));
    ar->Read(&m_reserved16c, sizeof(m_reserved16c));
    ar->Read(&m_reserved170, sizeof(m_reserved170));
    ar->Read(&m_deltaX, sizeof(m_deltaX));
    ar->Read(&m_deltaY, sizeof(m_deltaY));
    ar->Read(&m_reserved17c, sizeof(m_reserved17c));
    ar->Read(&m_reserved180, sizeof(m_reserved180));
    ar->Read(&m_imageOffsetX, sizeof(m_imageOffsetX));
    ar->Read(&m_imageOffsetY, sizeof(m_imageOffsetY));
    ar->Read(&m_dirty, sizeof(m_dirty));
    ar->Read(&m_stateFlags, sizeof(m_stateFlags));
    ar->Read(&m_flashCountdown, sizeof(m_flashCountdown));
    ar->Read(&m_flashInterval, sizeof(m_flashInterval));
    ar->Read(&m_shadeMode, sizeof(m_shadeMode));
    ar->Read(&m_fillFraction, sizeof(m_fillFraction));
    ar->Read(&m_hasShadeOverride, sizeof(m_hasShadeOverride));
    ar->Read(&m_clip.left, sizeof(m_clip));
    ar->Read(&m_id, sizeof(m_id));
    ar->Read(&m_flags, sizeof(m_flags));
    ar->Read(&m_carrierId, sizeof(m_carrierId));

    ar->Read(name, SERIAL_NAME_LEN);
    if (strlen(name) != 0) {
        CObject* found = NULL;
        GetWorld()->GetLogicRegistry()->m_templatesByName.Lookup(name, found);
        if (this->EnsureHitLogic(static_cast<CLogicRecord*>(found)) == 0) {
            return FALSE;
        }
    }

    ar->Read(name, SERIAL_NAME_LEN);
    if (strlen(name) != 0) {
        CObject* found = NULL;
        GetWorld()->GetLogicRegistry()->m_templatesByName.Lookup(name, found);
        if (this->EnsureAttackLogic(static_cast<CLogicRecord*>(found)) == 0) {
            return FALSE;
        }
    }

    ar->Read(name, SERIAL_NAME_LEN);
    if (strlen(name) != 0) {
        CObject* found = NULL;
        GetWorld()->GetLogicRegistry()->m_templatesByName.Lookup(name, found);
        if (this->EnsureBumpLogic(static_cast<CLogicRecord*>(found)) == 0) {
            return FALSE;
        }
    }
    return TRUE;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00151b90, 0x70)
BOOL CGameObject::ResolveLinkedObject(BOOL gate) {
    if (gate == FALSE) {
        return FALSE;
    }
    CWwdGameObject* found;
    if (m_carrierId != 0) {
        if (LookupLinkedObject(
                GetWorld()->ChildGroup()->m_registeredGameObjectsById,
                m_carrierId,
                found
            )
            == FALSE) {
            found = NULL;
        }
        m_carrier = found;
        return TRUE;
    }
    m_carrier = NULL;
    return TRUE;
}

RVA(0x00151c00, 0x118)
BOOL CGameObject::WriteSnapshot(CFileMemBase* dst, LogicTypeId unused) {
    CFileMemBase* ar = dst;
    if (ar == NULL) {
        return FALSE;
    }
    CLogicRecord* record = m_logicRecord;
    if (record == NULL) {
        return FALSE;
    }
    if (record->m_eventCode == 0) {
        record->Dispatch(this);
    }

    i32 serialTypeId = 0;

    if (this->GetClassId() == CLASSID_CALLBACKOBJ) {
        serialTypeId = static_cast<CWwdGameObjectSerial*>(this)->GetSerialTypeId();
    }

    record = m_logicRecord;
    CUserLogic* logic = record->UserLogic();
    LogicTypeId logicTypeId = LOGIC_UNSET;
    if (logic != NULL) {
        logicTypeId = logic->GetTypeTag();
    }

    WwdSnapshot snapshot;
    snapshot.m_id = m_id;
    snapshot.m_classId = this->GetClassId();
    snapshot.m_objectId = m_objectId;
    snapshot.m_screenX = m_screenX;
    snapshot.m_screenY = m_screenY;
    snapshot.m_sortKey = m_sortKey;
    snapshot.m_serialTypeId = serialTypeId;
    snapshot.m_logicTypeId = logicTypeId;

    {
        strcpy(
            snapshot.m_logicTypeName,
            GetWorld()->GetLogicRegistry()->FindLogicTypeKey(m_logicRecord)
        );
    }
    ar->Write(&snapshot, sizeof(snapshot));
    return TRUE;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00151d20, 0x3a)
BOOL CGameObject::NotifyForEventCode(i32 eventCode) {
    return NotifyLogicForEventCode(this, eventCode);
}

RVA(0x00151d60, 0xb)
i32 CLogicRecord::IsLoaded() {
    return m_dispatch != NULL;
}

RVA(0x00151d70, 0x6)
LoadableClassId CLogicRecord::GetClassId() {
    return CLASSID_LOGICRECORD;
}

RVA_COMPGEN(0x00151d80, 0x1e, ??_GCLogicRecord@@UAEPAXI@Z)

RVA(0x00151da0, 0x80)
CLogicRecord::~CLogicRecord() {
    m_dispatch = NULL;
    if (m_payload) {
        delete[] m_payload;
        m_payload = NULL;
        m_payloadSize = 0;
    }
    SAFE_DELETE(m_userLogic);
    m_target = NULL;
}

RVA(0x00151e20, 0x46)
i32 CLogicRecord::Init(LogicRecordDispatchFn dispatch, i32 flags) {
    if (dispatch == NULL) {
        return 0;
    }
    m_dispatch = dispatch;
    m_flags = flags;
    m_payload = NULL;
    m_userLogic = NULL;
    m_timeDelay = 0;
    m_frameDelay = 0;
    m_minX = 0;
    m_minY = 0;
    m_maxX = 0;
    m_maxY = 0;
    m_positionedSound = NULL;
    m_reserved16c = 0;
    m_userFlags = 0;
    return 1;
}

RVA(0x00151e70, 0x3b)
void CLogicRecord::Unload() {
    m_dispatch = NULL;
    if (m_payload) {
        delete[] m_payload;
        m_payload = NULL;
        m_payloadSize = 0;
    }
    SAFE_DELETE(m_userLogic);
    m_target = NULL;
}

RVA(0x00151eb0, 0x43)
void CImageSet::Unload() {
    for (i32 i = 0; i < m_frames.GetSize(); i++) {
        CImage* el = static_cast<CImage*>(m_frames.GetAt(i));
        if (el != NULL) {
            delete el;
        }
    }
    m_frames.RemoveAll();

    m_minIndex = 99999;
    m_maxIndex = 0;
}

RVA(0x00151f00, 0xa4)
CImage* CImageSet::InsertFrame(CRezItm* src, i32 n, i32 mode) {
    if (n < m_frames.GetSize() && static_cast<CImage*>(m_frames.GetAt(n)) != NULL) {
        return NULL;
    }

    CImage* worker = new CImage(n, Owner());
    if (!worker->Resolve(src, mode)) {
        if (worker) {
            delete worker;
        }
        return NULL;
    }
    ADD_FRAME_AT(static_cast<CObject*>(worker), n)
    return worker;
}

RVA(0x00151fb0, 0xa4)
CImage* CImageSet::LoadFrame(char* path, i32 index, i32 keyed) {
    if (index < m_frames.GetSize() && static_cast<CImage*>(m_frames.GetAt(index)) != NULL) {
        return NULL;
    }

    CImage* nf = new CImage(index, Owner());

    if (nf->Create(path, keyed) == 0) {
        if (nf != NULL) {
            delete nf;
        }
        return NULL;
    }

    ADD_FRAME_AT(static_cast<CObject*>(nf), index)
    return nf;
}

RVA(0x00152060, 0xab)
CImage*
CImageSet::CreateDescriptorFrame(PidHeader* desc, FileImageFormat mode, i32 index, u32 size) {
    if (index < m_frames.GetSize() && static_cast<CImage*>(m_frames.GetAt(index)) != NULL) {
        return NULL;
    }

    CImage* nf = new CImage(index, Owner());

    if (nf->LoadDispatch(desc, mode, size, 1) == 0) {
        if (nf != NULL) {
            delete nf;
        }
        return NULL;
    }

    ADD_FRAME_AT(static_cast<CObject*>(nf), index)
    return nf;
}

RVA(0x00152110, 0xa9)
CImage* CImageSet::CreateBlankFrame(i32 width, i32 height, i32 index, i32 keyed) {
    if (index < m_frames.GetSize() && static_cast<CImage*>(m_frames.GetAt(index)) != NULL) {
        return NULL;
    }

    CImage* nf = new CImage(index, Owner());

    if (nf->CreateBlankSurface(width, height, keyed) == 0) {
        if (nf != NULL) {
            delete nf;
        }
        return NULL;
    }

    ADD_FRAME_AT(static_cast<CObject*>(nf), index)
    return nf;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x001521c0, 0x2b)
void CImageSet::AddFrameAt(CObject* elem, i32 index){ADD_FRAME_AT(elem, index)}

RVA(0x001521f0, 0xbc)
i32 CImageSet::BuildFramesFromArchive(CRezDir* tab) {
    i32 count = 0;
    CRezTyp* sym = tab->GetFirstType();
    while (sym != NULL) {
        CRezItm* val = tab->GetFirstItem(sym);
        while (val != NULL) {
            char* p = val->GetName();
            while (*p != 0) {
                if (*p >= '0' && *p <= '9') {
                    break;
                }
                p++;
            }
            i32 fi = atoi(p);
            if (InsertFrame(val, fi, 1) != NULL) {
                count++;
            }
            val = tab->GetNextItem(val);
            if ((GetWorld()->m_flags & SURFACEMGR_SINGLE_FRAME_IMAGE_SETS) && count > 0) {
                val = NULL;
            }
        }
        sym = tab->GetNextType(sym);
        if ((GetWorld()->m_flags & SURFACEMGR_SINGLE_FRAME_IMAGE_SETS) && count > 0) {
            sym = NULL;
        }
    }
    return count;
}

RVA(0x001522b0, 0xf7)
i32 CImageSet::ReloadFramesFromArchive(CRezDir* tab) {

    i32 matched = 0;
    i32 liveFrames = 0;
    i32 n = m_frames.GetSize();
    for (i32 i = 0; i < n; i++) {
        if (GetAt(i) != NULL) {
            liveFrames++;
        }
    }
    CRezTyp* sym = tab->GetFirstType();
    while (sym != NULL) {
        CRezItm* val = tab->GetFirstItem(sym);
        while (val != NULL) {
            GZ_ENUM_RETURN(RezTypeTag, u32)
            tag = (static_cast<CRezItm*>(val))->GetType();
            if (tag == IMGTAG_XCP || tag == IMGTAG_PMB || tag == IMGTAG_DIR || tag == IMGTAG_DIP) {
                char* p = val->GetName();
                while (*p != 0) {
                    if (*p >= '0' && *p <= '9') {
                        break;
                    }
                    p++;
                }
                i32 fi = atoi(p);
                if (0 == ReloadFrame(static_cast<CRezItm*>(val), fi, 1)) {
                    return -1;
                }
                matched++;
            }
            val = tab->GetNextItem(val);
        }
        sym = tab->GetNextType(sym);
    }
    return (matched >= liveFrames) ? matched : -1;
}

RVA(0x001523b0, 0x3b)
i32 CImageSet::ReloadFrame(CRezItm* rec, i32 n, i32 flag) {
    CImage* el = GetAt(n);
    if (el == NULL) {
        return 0;
    }
    return el->Reload(rec, flag) != 0;
}

RVA(0x001523f0, 0x82)
i32 CImageSet::GetMemoryUsage(i32 raw) {
    i32 sum = 0;
    for (i32 i = m_minIndex; i <= m_maxIndex; i++) {
        CImage* frame = GetAt(i);
        if (frame) {
            i32 size = frame->GetHeight() * frame->GetWidth();
            if (frame->m_surface && frame->m_surface->GetBitDepth() == BPP_RGB_16) {
                size += size;
            }
            if (frame->m_surface && frame->m_surface->GetBitDepth() == BPP_RGB_24) {
                size = size * 3;
            }
            if (frame->GetShadeBlitter()) {
                size = frame->GetShadeBlitter()->m_rleLen;
            }
            if (raw == 0) {
                size += 0x34;
            }
            sum += size;
        }
    }
    return sum;
}

RVA(0x00152480, 0x4e)
i32 CImageSet::SetAllShadeModes(ShadeMode mode) {
    i32 count = 0;
    for (i32 i = m_minIndex; i <= m_maxIndex; i++) {
        CImage* frame = GetAt(i);
        if (frame && frame->GetShadeBlitter()) {
            frame->GetShadeBlitter()->Select(mode, NULL);
            count++;
        }
    }
    return count;
}

RVA(0x001524d0, 0x41)
i32 CImageSet::SetAllLightLevels(i32 value) {
    i32 count = 0;
    for (i32 i = m_minIndex; i <= m_maxIndex; i++) {
        CImage* frame = GetAt(i);
        if (frame && frame->GetShadeBlitter()) {
            frame->GetShadeBlitter()->m_light = value;
            count++;
        }
    }
    return count;
}

RVA(0x00152520, 0x4b)
i32 CImageSet::SetAllShadeTables(CShadeTable* shadeTable) {
    if (!shadeTable) {
        return 0;
    }
    i32 count = 0;
    for (i32 i = m_minIndex; i <= m_maxIndex; i++) {
        CImage* frame = GetAt(i);
        if (frame && frame->GetShadeBlitter()) {
            frame->GetShadeBlitter()->m_palDescr = shadeTable;
            count++;
        }
    }
    return count;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00152570, 0x24)
ShadeMode CImageSet::GetFirstFrameShadeMode() {
    CImage* frame = static_cast<CImage*>(m_frames.GetAt(m_minIndex));
    if (frame == NULL) {
        return SHADE_COPY;
    }
    CDDrawShadeBlit* fmt = frame->GetShadeBlitter();
    if (fmt == NULL) {
        return SHADE_COPY;
    }
    return fmt->m_drawType;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x001525a0, 0x1f)
i32 CImageSet::GetFirstFrameLightLevel() {
    CImage* frame = static_cast<CImage*>(m_frames.GetAt(m_minIndex));
    if (frame == NULL) {
        return 1;
    }
    CDDrawShadeBlit* fmt = frame->GetShadeBlitter();
    if (fmt == NULL) {
        return 0;
    }
    return fmt->m_light;
}

RVA(0x001525c0, 0x76)
i32 CImageSet::FindFrame(CImage* frame, char* outName, i32* outIndex) {
    if (frame) {
        for (i32 i = 0; i < m_frames.GetSize(); i++) {
            CImage* cur = static_cast<CImage*>(m_frames.GetAt(i));
            if (cur && cur == frame) {
                if (outName) {
                    strcpy(outName, m_name);
                }
                if (outIndex) {
                    *outIndex = i;
                }
                return 1;
            }
        }
    }
    return 0;
}
