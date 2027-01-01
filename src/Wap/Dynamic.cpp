#include <StdAfx.h>

#include <rva.h>

#include <Wap/Dynamic.h>

#include <DDrawMgr/DynamicMgr.h>
#include <DDrawMgr/Logic.h>
#include <DDrawMgr/LogicMgr.h>
#include <DDrawMgr/LogicMgrFindInline.h>
#include <Enums.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/UserLogic.h>
#include <Image/CImage.h>
#include <Ints.h>
#include <Io/FileMem.h>
#include <SafeDelete.h>
#include <Wap/CallbackObject.h>
#include <Wap/Wap.h>
#include <Wap32/CoordUnset.h>
#include <Wap32/WapObj.h>
#include <Wwd/DynamicMgrLookupInline.h>
#include <Wwd/LogicRecordEvent.h>

#include <string.h>

DATA(0x0021ab14)
i32 g_wwdObjIdCounter = 1;

// @early-stop
RVA(0x00150d60, 0x14d)
b32 CDynamic::Setup(i32 x, i32 y, i32 sortKey, CLogic* logicTemplate) {
    CRenderState::SetPosition(x, y);
    m_screenX = x;
    m_screenY = y;
    m_sortKey = sortKey;
    m_spawnX = x;
    CLogic* record = m_logicRecord;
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

    if (!record->Init(logicTemplate->GetDispatch(), logicTemplate->m_flags)) {
        return false;
    }
    m_hitLogic = NULL;
    m_attackLogic = NULL;
    m_bumpLogic = NULL;
    m_hitSource = NULL;
    m_attackTarget = NULL;
    m_bumpSource = NULL;
    m_objectType = WWD_OBJECT_TYPE_NONE;
    m_hitTypeFlags = WWD_OBJECT_TYPE_NONE;
    m_attackTypeMask = WWD_OBJECT_TYPE_NONE;
    m_collMask = WWD_OBJECT_TYPE_NONE;
    m_extent.left = COORD_UNSET;
    m_area.left = COORD_UNSET;
    m_switchRect.left = COORD_UNSET;
    m_region.m_object = this;
    m_region.m_position.x = m_screenX;
    m_region.m_position.y = m_screenY;
    LogicRecordFlags logicFlags = static_cast<LogicRecordFlags>(GetLogicRecord()->m_flags);
    if (HAS(logicFlags, LOGIC_RECORD_FLAG_LARGE_ACTIVE_REGION)) {
        AddFlags(IDX(WWD_GAME_OBJECT_FLAG_LARGE_ACTIVE_REGION));
    } else if (HAS(logicFlags, LOGIC_RECORD_FLAG_SMALL_ACTIVE_REGION)) {
        AddFlags(IDX(WWD_GAME_OBJECT_FLAG_SMALL_ACTIVE_REGION));
    }
    return true;
}

RVA(0x00150eb0, 0x98)
b32 CDynamic::EnsureHitLogic(CLogic* logicTemplate) {
    if (logicTemplate == NULL) {
        return false;
    }
    if (m_hitLogic != NULL) {
        m_hitLogic->Unload();
    } else {
        m_hitLogic = new CLogic(m_world, m_id);
    }
    if (m_hitLogic == NULL) {
        return false;
    }

    return m_hitLogic->Init(logicTemplate->GetDispatch(), 0);
}

RVA(0x00150f50, 0x35)
void CDynamic::AddLogicHit(char* key) {
    EnsureHitLogic(GetWorld()->GetLogicRegistry()->FindTemplate(key));
}

RVA(0x00150f90, 0x98)
b32 CDynamic::EnsureAttackLogic(CLogic* logicTemplate) {
    if (logicTemplate == NULL) {
        return false;
    }
    if (m_attackLogic != NULL) {
        m_attackLogic->Unload();
    } else {
        m_attackLogic = new CLogic(m_world, m_id);
    }
    if (m_attackLogic == NULL) {
        return false;
    }

    return m_attackLogic->Init(logicTemplate->GetDispatch(), 0);
}

RVA(0x00151030, 0x35)
void CDynamic::AddLogicAttack(char* key) {
    EnsureAttackLogic(GetWorld()->GetLogicRegistry()->FindTemplate(key));
}

RVA(0x00151070, 0x98)
b32 CDynamic::EnsureBumpLogic(CLogic* logicTemplate) {
    if (logicTemplate == NULL) {
        return false;
    }
    if (m_bumpLogic != NULL) {
        m_bumpLogic->Unload();
    } else {
        m_bumpLogic = new CLogic(m_world, m_id);
    }
    if (m_bumpLogic == NULL) {
        return false;
    }

    return m_bumpLogic->Init(logicTemplate->GetDispatch(), 0);
}

RVA(0x00151110, 0x35)
void CDynamic::AddLogicBump(char* key) {
    EnsureBumpLogic(GetWorld()->GetLogicRegistry()->FindTemplate(key));
}

// @early-stop
RVA(0x00151150, 0x190)
b32 CDynamic::Archive(CArchiver* ar, i32 mode, u32 typeId, long object) {
    if (ar == NULL) {
        return false;
    }

    switch (mode) {
        case SERIAL_PRESAVE:
            if (!PrepareSave(ar)) {
                return false;
            }
            if (!NotifyForEventCode(ACT_PREPARE_SAVE)) {
                return false;
            }
            break;
        case SERIAL_SAVE:
            if (!Serialize(ar)) {
                return false;
            }
            if (!NotifyForEventCode(ACT_AFTER_SAVE)) {
                return false;
            }
            break;
        case SERIAL_LOAD:
            if (!Deserialize(ar)) {
                return false;
            }
            if (!NotifyForEventCode(ACT_AFTER_LOAD)) {
                return false;
            }
            break;
        case SERIAL_POSTLOAD: {
            if (!ResolveCarrier(ar)) {
                return false;
            }
            if (!NotifyForEventCode(ACT_AFTER_LOAD_REFERENCES)) {
                return false;
            }
            break;
        }
    }
    return m_logicRecord->Archive(ar, mode, typeId, object) != 0;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x001512e0, 0x35)
b32 CDynamic::PrepareSave(CArchiver* ar) {
    if (ar == NULL) {
        return false;
    }
    m_carrierId = 0;
    if (m_carrier != NULL) {
        m_carrierId = m_carrier->GetObjectId();
    }
    return true;
}

RVA(0x00151320, 0x454)
b32 CDynamic::Serialize(CArchiver* ar) {
    if (ar == NULL) {
        return false;
    }

    ar->Write(&m_lastDirty, sizeof(m_lastDirty));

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
    if (m_bumpLogic != NULL) {
        strcpy(tmp, GetWorld()->GetLogicRegistry()->FindLogicTypeKey(m_bumpLogic));
    }
    ar->Write(tmp, SERIAL_NAME_LEN);
    return true;
}

RVA(0x00151780, 0x40d)
b32 CDynamic::Deserialize(CArchiver* ar) {
    if (ar == NULL) {
        return false;
    }

    ar->Read(&m_lastDirty, sizeof(m_lastDirty));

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
        if (!EnsureHitLogic(GetWorld()->GetLogicRegistry()->FindTemplate(name))) {
            return false;
        }
    }

    ar->Read(name, SERIAL_NAME_LEN);
    if (strlen(name) != 0) {
        if (!EnsureAttackLogic(GetWorld()->GetLogicRegistry()->FindTemplate(name))) {
            return false;
        }
    }

    ar->Read(name, SERIAL_NAME_LEN);
    if (strlen(name) != 0) {
        if (!EnsureBumpLogic(GetWorld()->GetLogicRegistry()->FindTemplate(name))) {
            return false;
        }
    }
    return true;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00151b90, 0x70)
b32 CDynamic::ResolveCarrier(CArchiver* ar) {
    if (ar == NULL) {
        return false;
    }
    if (m_carrierId != 0) {
        m_carrier =
            LookupObjectById(GetWorld()->ChildGroup()->m_registeredGameObjectsById, m_carrierId);
    } else {
        m_carrier = NULL;
    }
    return true;
}

RVA(0x00151c00, 0x118)
b32 CDynamic::WriteSnapshot(CArchiver* ar, u32 flags) {
    if (ar == NULL) {
        return false;
    }
    if (GetLogicRecord() == NULL) {
        return false;
    }
    if (GetLogicRecord()->EventCode() == 0) {
        GetLogicRecord()->Dispatch(this);
    }

    i32 serialTypeId = 0;

    if (GetType() == CLASSID_CALLBACKOBJ) {
        serialTypeId = static_cast<CCallbackObject*>(this)->GetSerialTypeId();
    }

    CUserLogic* logic = GetLogicRecord()->UserLogic();
    LogicTypeId logicTypeId = LOGIC_UNSET;
    if (logic != NULL) {
        logicTypeId = static_cast<LogicTypeId>(logic->GetUserClassType());
    }

    WwdSnapshot snapshot;
    snapshot.m_id = m_id;
    snapshot.m_classId = static_cast<LoadableClassId>(GetType());
    snapshot.m_objectId = m_objectId;
    snapshot.m_screenX = m_screenX;
    snapshot.m_screenY = m_screenY;
    snapshot.m_sortKey = m_sortKey;
    snapshot.m_serialTypeId = serialTypeId;
    snapshot.m_logicTypeId = logicTypeId;

    strcpy(
        snapshot.m_logicTypeName,
        GetWorld()->GetLogicRegistry()->FindLogicTypeKey(m_logicRecord)
    );
    ar->Write(&snapshot, sizeof(snapshot));
    return true;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00151d20, 0x3a)
b32 CDynamic::NotifyForEventCode(i32 eventCode) {
    CLogic* record = GetLogicRecord();
    if (record == NULL) {
        return false;
    }
    i32 savedEventCode = record->EventCode();
    record->SetEventCode(eventCode);
    GetLogicRecord()->Dispatch(this);
    if (GetLogicRecord()->EventCode() == eventCode) {
        GetLogicRecord()->SetEventCode(savedEventCode);
    }
    return true;
}

RVA(0x00151d60, 0xb)
b32 CLogic::IsValid() {
    return m_dispatch != NULL;
}

RVA(0x00151d70, 0x6)
unsigned long CLogic::GetType() {
    return CLASSID_LOGICRECORD;
}

RVA_COMPGEN(0x00151d80, 0x1e, ??_GCLogic@@UAEPAXI@Z)

RVA(0x00151da0, 0x80)
CLogic::~CLogic() {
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
b32 CLogic::Init(LogicRecordDispatchFn dispatch, i32 flags) {
    if (dispatch == NULL) {
        return false;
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
    return true;
}

RVA(0x00151e70, 0x3b)
void CLogic::Unload() {
    m_dispatch = NULL;
    if (m_payload) {
        delete[] m_payload;
        m_payload = NULL;
        m_payloadSize = 0;
    }
    SAFE_DELETE(m_userLogic);
    m_target = NULL;
}
