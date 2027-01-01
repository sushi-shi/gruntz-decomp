#include <Wwd/StdAfx.h>

#include <rva.h>

#include <DDrawMgr/DynamicMgr.h>
#include <DDrawMgr/Logic.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/UserLogic.h>
#include <Io/FileMem.h>
#include <Wap/Wap.h>
#include <Wwd/DynamicMgrLookupInline.h>

RVA(0x00164830, 0xec)
b32 CLogic::Archive(CArchiver* archive, i32 mode, u32 typeId, long object) {
    if (archive == NULL) {
        return false;
    }
    switch (mode) {
        case SERIAL_PRESAVE:
            if (!CacheTargetId(archive)) {
                return false;
            }
            break;
        case SERIAL_SAVE:
            if (!Save(archive)) {
                return false;
            }
            break;
        case SERIAL_LOAD:
            if (!Load(archive)) {
                return false;
            }
            break;
        case SERIAL_POSTLOAD:
            if (!ResolveTarget(archive)) {
                return false;
            }
            break;
    }
    if (m_userLogic != NULL) {
        if (!m_userLogic->Archive(archive, mode, typeId, object)) {
            return false;
        }
    }
    return true;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00164920, 0x35)
b32 CLogic::CacheTargetId(void* context) {
    if (context == NULL) {
        return false;
    }
    m_targetId = 0;
    if (m_target != NULL) {
        m_targetId = m_target->GetObjectId();
    }
    return true;
}

RVA(0x00164960, 0x41a)
b32 CLogic::Save(CArchiver* ar) {
    if (ar == NULL) {
        return false;
    }
    ar->Write(&m_eventCode, sizeof(m_eventCode));
    ar->Write(&m_timeDelay, sizeof(m_timeDelay));
    ar->Write(&m_frameDelay, sizeof(m_frameDelay));
    ar->Write(&m_userFlags, sizeof(m_userFlags));
    ar->Write(&m_minX, sizeof(m_minX));
    ar->Write(&m_maxX, sizeof(m_maxX));
    ar->Write(&m_minY, sizeof(m_minY));
    ar->Write(&m_maxY, sizeof(m_maxY));
    ar->Write(&m_minZ, sizeof(m_minZ));
    ar->Write(&m_maxZ, sizeof(m_maxZ));
    ar->Write(&m_tweakX, sizeof(m_tweakX));
    ar->Write(&m_tweakY, sizeof(m_tweakY));
    ar->Write(&m_scrollTargetX, sizeof(m_scrollTargetX));
    ar->Write(&m_scrollTargetY, sizeof(m_scrollTargetY));
    ar->Write(&m_sortKeyOffset, sizeof(m_sortKeyOffset));
    ar->Write(&m_offsetX, sizeof(m_offsetX));
    ar->Write(&m_offsetY, sizeof(m_offsetY));
    ar->Write(&m_offsetZ, sizeof(m_offsetZ));
    ar->Write(&m_user1, sizeof(m_user1));
    ar->Write(&m_user2, sizeof(m_user2));
    ar->Write(&m_user3, sizeof(m_user3));
    ar->Write(&m_user4, sizeof(m_user4));
    ar->Write(&m_user5, sizeof(m_user5));
    ar->Write(&m_user6, sizeof(m_user6));
    ar->Write(&m_user7, sizeof(m_user7));
    ar->Write(&m_user8, sizeof(m_user8));
    ar->Write(&m_scratch1, sizeof(m_scratch1));
    ar->Write(&m_scratch2, sizeof(m_scratch2));
    ar->Write(&m_scratch3, sizeof(m_scratch3));
    ar->Write(&m_scratch4, sizeof(m_scratch4));
    ar->Write(&m_scratch5, sizeof(m_scratch5));
    ar->Write(&m_scratch6, sizeof(m_scratch6));
    ar->Write(&m_scratch7, sizeof(m_scratch7));
    ar->Write(&m_scratch8, sizeof(m_scratch8));
    ar->Write(&m_scratch9, sizeof(m_scratch9));
    ar->Write(&m_scratch10, sizeof(m_scratch10));
    ar->Write(&m_scratch11, sizeof(m_scratch11));
    ar->Write(&m_scratch12, sizeof(m_scratch12));
    ar->Write(&m_scratch13, sizeof(m_scratch13));
    ar->Write(&m_counter, sizeof(m_counter));
    ar->Write(&m_speed, sizeof(m_speed));
    ar->Write(&m_scratch14, sizeof(m_scratch14));
    ar->Write(&m_scratch15, sizeof(m_scratch15));
    ar->Write(&m_width, sizeof(m_width));
    ar->Write(&m_height, sizeof(m_height));
    ar->Write(&m_scratchRect1, sizeof(m_scratchRect1));
    ar->Write(&m_scratchRect2, sizeof(m_scratchRect2));
    ar->Write(&m_userRect1, sizeof(m_userRect1));
    ar->Write(&m_userRect2, sizeof(m_userRect2));
    ar->Write(&m_scratchRect3, sizeof(m_scratchRect3));
    ar->Write(&m_scratchRect4, sizeof(m_scratchRect4));
    ar->Write(&m_sparkleDelay, sizeof(m_sparkleDelay));
    ar->Write(&m_scratchDelay1, sizeof(m_scratchDelay1));
    ar->Write(&m_scratchDelay2, sizeof(m_scratchDelay2));
    ar->Write(&m_scratchDelay3, sizeof(m_scratchDelay3));
    ar->Write(&m_scratchFloat1, sizeof(m_scratchFloat1));
    ar->Write(&m_scratchFloat2, sizeof(m_scratchFloat2));
    ar->Write(&m_scratchFloat3, sizeof(m_scratchFloat3));
    ar->Write(&m_scratchFloat4, sizeof(m_scratchFloat4));
    ar->Write(&m_scratchFloat5, sizeof(m_scratchFloat5));
    ar->Write(&m_scratchFloat6, sizeof(m_scratchFloat6));
    ar->Write(&m_scratchFloat7, sizeof(m_scratchFloat7));
    ar->Write(&m_scratchFloat8, sizeof(m_scratchFloat8));
    ar->Write(&m_scratchFloat9, sizeof(m_scratchFloat9));
    ar->Write(&m_scratchFloat10, sizeof(m_scratchFloat10));
    ar->Write(&m_targetId, sizeof(m_targetId));
    ar->Write(&m_payloadSize, sizeof(m_payloadSize));
    if (m_payload != NULL && m_payloadSize > 0) {
        ar->Write(m_payload, m_payloadSize);
    }
    return true;
}

RVA(0x00164d80, 0x421)
b32 CLogic::Load(CArchiver* ar) {
    if (ar == NULL) {
        return false;
    }
    ar->Read(&m_eventCode, sizeof(m_eventCode));
    ar->Read(&m_timeDelay, sizeof(m_timeDelay));
    ar->Read(&m_frameDelay, sizeof(m_frameDelay));
    ar->Read(&m_userFlags, sizeof(m_userFlags));
    ar->Read(&m_minX, sizeof(m_minX));
    ar->Read(&m_maxX, sizeof(m_maxX));
    ar->Read(&m_minY, sizeof(m_minY));
    ar->Read(&m_maxY, sizeof(m_maxY));
    ar->Read(&m_minZ, sizeof(m_minZ));
    ar->Read(&m_maxZ, sizeof(m_maxZ));
    ar->Read(&m_tweakX, sizeof(m_tweakX));
    ar->Read(&m_tweakY, sizeof(m_tweakY));
    ar->Read(&m_scrollTargetX, sizeof(m_scrollTargetX));
    ar->Read(&m_scrollTargetY, sizeof(m_scrollTargetY));
    ar->Read(&m_sortKeyOffset, sizeof(m_sortKeyOffset));
    ar->Read(&m_offsetX, sizeof(m_offsetX));
    ar->Read(&m_offsetY, sizeof(m_offsetY));
    ar->Read(&m_offsetZ, sizeof(m_offsetZ));
    ar->Read(&m_user1, sizeof(m_user1));
    ar->Read(&m_user2, sizeof(m_user2));
    ar->Read(&m_user3, sizeof(m_user3));
    ar->Read(&m_user4, sizeof(m_user4));
    ar->Read(&m_user5, sizeof(m_user5));
    ar->Read(&m_user6, sizeof(m_user6));
    ar->Read(&m_user7, sizeof(m_user7));
    ar->Read(&m_user8, sizeof(m_user8));
    ar->Read(&m_scratch1, sizeof(m_scratch1));
    ar->Read(&m_scratch2, sizeof(m_scratch2));
    ar->Read(&m_scratch3, sizeof(m_scratch3));
    ar->Read(&m_scratch4, sizeof(m_scratch4));
    ar->Read(&m_scratch5, sizeof(m_scratch5));
    ar->Read(&m_scratch6, sizeof(m_scratch6));
    ar->Read(&m_scratch7, sizeof(m_scratch7));
    ar->Read(&m_scratch8, sizeof(m_scratch8));
    ar->Read(&m_scratch9, sizeof(m_scratch9));
    ar->Read(&m_scratch10, sizeof(m_scratch10));
    ar->Read(&m_scratch11, sizeof(m_scratch11));
    ar->Read(&m_scratch12, sizeof(m_scratch12));
    ar->Read(&m_scratch13, sizeof(m_scratch13));
    ar->Read(&m_counter, sizeof(m_counter));
    ar->Read(&m_speed, sizeof(m_speed));
    ar->Read(&m_scratch14, sizeof(m_scratch14));
    ar->Read(&m_scratch15, sizeof(m_scratch15));
    ar->Read(&m_width, sizeof(m_width));
    ar->Read(&m_height, sizeof(m_height));
    ar->Read(&m_scratchRect1, sizeof(m_scratchRect1));
    ar->Read(&m_scratchRect2, sizeof(m_scratchRect2));
    ar->Read(&m_userRect1, sizeof(m_userRect1));
    ar->Read(&m_userRect2, sizeof(m_userRect2));
    ar->Read(&m_scratchRect3, sizeof(m_scratchRect3));
    ar->Read(&m_scratchRect4, sizeof(m_scratchRect4));
    ar->Read(&m_sparkleDelay, sizeof(m_sparkleDelay));
    ar->Read(&m_scratchDelay1, sizeof(m_scratchDelay1));
    ar->Read(&m_scratchDelay2, sizeof(m_scratchDelay2));
    ar->Read(&m_scratchDelay3, sizeof(m_scratchDelay3));
    ar->Read(&m_scratchFloat1, sizeof(m_scratchFloat1));
    ar->Read(&m_scratchFloat2, sizeof(m_scratchFloat2));
    ar->Read(&m_scratchFloat3, sizeof(m_scratchFloat3));
    ar->Read(&m_scratchFloat4, sizeof(m_scratchFloat4));
    ar->Read(&m_scratchFloat5, sizeof(m_scratchFloat5));
    ar->Read(&m_scratchFloat6, sizeof(m_scratchFloat6));
    ar->Read(&m_scratchFloat7, sizeof(m_scratchFloat7));
    ar->Read(&m_scratchFloat8, sizeof(m_scratchFloat8));
    ar->Read(&m_scratchFloat9, sizeof(m_scratchFloat9));
    ar->Read(&m_scratchFloat10, sizeof(m_scratchFloat10));
    ar->Read(&m_targetId, sizeof(m_targetId));
    ar->Read(&m_payloadSize, sizeof(m_payloadSize));
    if (m_payloadSize > 0) {
        m_payload = new u8[m_payloadSize];
        ar->Read(m_payload, m_payloadSize);
    }
    return true;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x001651b0, 0x5d)
b32 CLogic::ResolveTarget(void* context) {
    if (context == NULL) {
        return false;
    }
    if (m_targetId != 0) {
        m_target = LookupObjectById(m_world->GetDynamicMgr()->m_objectsById, m_targetId);
    }
    return true;
}
