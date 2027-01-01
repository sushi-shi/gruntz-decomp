#ifndef GRUNTZ_WWD_WWDGAMEOBJECTFAMILYINLINE_H
#define GRUNTZ_WWD_WWDGAMEOBJECTFAMILYINLINE_H

#include <rva.h>

#include <DDrawMgr/DynamicMgr.h>
#include <DDrawMgr/Logic.h>
#include <Gruntz/AniAdvanceCursor.h>
#include <Gruntz/ResolveNode.h>
#include <Gruntz/WwdGridIter.h>
#include <Image/CImage.h>
#include <Ints.h>
#include <Wap32/CoordUnset.h>
#include <Wap32/WapObj.h>
#include <Wap32/WapObjInline.h>
#include <Wwd/LogicRecordEvent.h>
#include <Wwd/WwdGameObjectFamily.h>

RVA(0x0015b2a0, 0xb)
inline WwdGridNode::WwdGridNode() {
    m_bucket = NULL;
    m_reserved08 = 0;
}

RVA(0x0015b2b0, 0xe)
inline WwdRegion::WwdRegion() {
    m_object = NULL;
}

RVA(0x0015b2c0, 0x3d)
inline CRenderState::CRenderState(CWap* owner, i32 id, i32 flags) : CWapObj(owner, id, flags) {
    m_screenX = COORD_UNSET;
    m_clip.left = COORD_UNSET;
    m_level = NULL;
    m_stateFlags = SPRITE_STATE_NONE;
}

RVA(0x0015b300, 0x40)
inline CLogic::CLogic(CWap* owner, i32 id, i32 logicFlags) : CWapObj(owner, id, logicFlags) {
    m_dispatch = NULL;
    m_payload = NULL;
    m_userLogic = NULL;
    m_target = NULL;
    m_eventCode = 0;
    m_targetId = 0;
    m_payloadSize = 0;
}

RVA(0x0015b340, 0x2b)
inline b32 CLogic::Consume(u32 elapsedMs) {
    if (m_timeDelay == 0) {
        return false;
    }
    if (elapsedMs >= m_timeDelay) {
        m_timeDelay = 0;
        return false;
    }
    m_timeDelay -= elapsedMs;
    return true;
}

inline void CLogic::Update(CDynamic* object, u32 elapsedMs) {
    if (!Consume(elapsedMs)) {
        if (m_frameDelay != 0) {
            --m_frameDelay;
        } else {
            Dispatch(object);
        }
    }
}

RVA(0x0015b370, 0x1d)
inline b32 CDynamic::IsValid() {
    if (m_logicRecord == NULL) {
        return false;
    }
    return CRenderState::IsValid();
}

RVA(0x0015b390, 0x128)
inline CDynamic::CDynamic(CWap* owner, i32 id, i32 objectFlags)
    : CRenderState(owner, id, objectFlags) {
    m_screenX = COORD_UNSET;
    m_posCache = NULL;
    m_logicRecord = new CLogic(owner, id, 0);
    m_carrier = NULL;
    m_hitLogic = NULL;
    m_attackLogic = NULL;
    m_collisionLogic = NULL;
    m_objectId = g_wwdObjIdCounter++;
}

RVA(0x0015b4f0, 0xde)
inline CDynamic::~CDynamic() {
    Unload();
}

RVA(0x0015b5d0, 0x7c)
inline void CDynamic::Unload() {
    if (m_logicRecord) {
        delete m_logicRecord;
        m_logicRecord = NULL;
    }
    if (m_hitLogic) {
        delete m_hitLogic;
        m_hitLogic = NULL;
    }
    if (m_attackLogic) {
        delete m_attackLogic;
        m_attackLogic = NULL;
    }
    if (m_collisionLogic) {
        delete m_collisionLogic;
        m_collisionLogic = NULL;
    }
    m_shadow.Reset();
    CRenderState::Unload();
}

RVA(0x0015b650, 0x4d)
inline void CDynamic::Notify(CDynamic* p) {
    if (HasFlags(WWD_GAME_OBJECT_FLAG_AUTO_HIT_DAMAGE)) {
        SetHealth(GetHealth() - p->GetDamage());
        if (GetHealth() <= 0) {
            GetLogicRecord()->SetLogicEvent(ACT_HEALTH_DEPLETED);
        }
    } else {
        CLogic* hitLogic = m_hitLogic;
        if (hitLogic != NULL) {
            m_hitSource = p;
            hitLogic->Dispatch(this);
        }
    }
}

inline void CDynamic::NotifyAttack(CDynamic* target) {
    CLogic* attackLogic = m_attackLogic;
    if (attackLogic != NULL) {
        m_attackTarget = target;
        attackLogic->Dispatch(this);
    }
}

RVA(0x0015b6a0, 0xb)
inline i32 CAniAdvanceCursor::IsValid() {
    return m_boundObject != NULL;
}

RVA(0x0015b6d0, 0x5b)
inline CAniAdvanceCursor::~CAniAdvanceCursor() {
    Unload();
}

RVA(0x0015b730, 0x2b)
inline CAniAdvanceCursor::CAniAdvanceCursor(CWap* owner, i32 id, i32 flags)
    : CWapObj(owner, id, flags) {
    m_boundObject = NULL;
    m_animation = NULL;
    m_currentRecord = NULL;
}

RVA(0x0015b760, 0x6)
inline unsigned long CSprite::GetType() {
    return CLASSID_WWD_SPRITE_OBJECT;
}

inline CSprite::CSprite(CWap* owner, i32 id, i32 objectFlags)
    : CDynamic(owner, id, objectFlags), m_animationCursor(owner, id, objectFlags) {
    m_reserved18c = -1;
    m_frameIndex = -1;
    m_frameImage = NULL;
    m_imageSet = NULL;
    m_soundCue = NULL;
}

RVA(0x0015b790, 0x1a6)
inline CSprite::~CSprite() {
    Unload();
}

RVA(0x0015b940, 0x38)
inline b32 CSprite::Setup(i32 x, i32 y, i32 sortKey, CLogic* logicTemplate) {
    m_soundCue = NULL;
    m_animationCursor.BindSprite(this);
    return CDynamic::Setup(x, y, sortKey, logicTemplate);
}

RVA(0x0015b980, 0x96)
inline void CSprite::Unload() {
    m_reserved18c = -1;
    m_frameIndex = -1;
    m_frameImage = NULL;
    m_imageSet = NULL;
    CDynamic::Unload();
}

RVA(0x0015ba20, 0x1c)
inline void CSprite::Render(CVirtPage* pair) {
    if (m_frameImage) {
        m_frameImage->RenderImage(this, pair);
    }
}

RVA(0x0015ba40, 0x1d)
inline b32 CDeferredObject::IsValid() {
    return CDynamic::IsValid();
}

RVA(0x0015ba60, 0x6)
inline unsigned long CDeferredObject::GetType() {
    return CLASSID_WWD_DEFERRED_OBJECT;
}

RVA(0x0015ba70, 0x3)
inline void CDeferredObject::Render(CVirtPage*) {}

RVA(0x0015ba80, 0x3)
inline void CDeferredObject::BltDirty(CVirtPage*, CVirtPage*) {}

RVA(0x0015ba90, 0x3)
inline void CDeferredObject::BltDirtyEx(CRenderSurface*, CVirtPage*, CVirtPage*) {}

RVA(0x0015baa0, 0x3)
inline void CDeferredObject::BltDirtyRegions(CVirtPage*, CVirtPage*, CVirtPage*) {}

inline CDeferredObject::CDeferredObject(CWap* owner, i32 id, i32 objectFlags)
    : CDynamic(owner, id, objectFlags) {}

RVA(0x0015bad0, 0x153)
inline CDeferredObject::~CDeferredObject() {
    Unload();
}

RVA(0x0015bc30, 0x16)
inline b32 CDeferredObject::SetupDeferred(i32 sortKey, CLogic* logicTemplate) {
    return CDynamic::Setup(0, 0, sortKey, logicTemplate);
}

RVA(0x0015bc50, 0x7c)
inline void CDeferredObject::Unload() {
    CDynamic::Unload();
}

RVA(0x0015bcd0, 0xb)
inline b32 CContainerObject::IsValid() {
    return m_logicRecord != NULL;
}

RVA(0x0015bce0, 0x6)
inline unsigned long CContainerObject::GetType() {
    return CLASSID_WWD_CONTAINER_OBJECT;
}

inline CContainerObject::CContainerObject(CWap* owner, i32 id, i32 objectFlags)
    : CSprite(owner, id, objectFlags), m_children(0xa) {
    m_reserved1f8 = 0;
}

RVA(0x0015bd10, 0x1ef)
inline CContainerObject::~CContainerObject() {
    Unload();
}

RVA(0x0015bf00, 0xa1)
inline void CContainerObject::Unload() {
    Clear();
    m_reserved1f8 = 0;
    CSprite::Unload();
}

RVA(0x0015bfb0, 0x4a)
inline b32 CDynamicMgr::RectsOverlap(RECT* a, RECT* b) {
    if (a->left > b->right) {
        return false;
    }
    if (a->right < b->left) {
        return false;
    }
    if (a->top > b->bottom) {
        return false;
    }
    return a->bottom >= b->top;
}

RVA(0x0015c000, 0x1d)
inline b32 CDotObject::IsValid() {
    return CDynamic::IsValid();
}

RVA(0x0015c020, 0x6)
inline unsigned long CDotObject::GetType() {
    return CLASSID_WWD_DOT_OBJECT;
}

RVA(0x0015c030, 0x7)
inline u8 CDotObject::GetDotColor() {
    return m_dotColor;
}

RVA(0x0015c040, 0xd)
inline void CDotObject::SetDotColor(u8 dotColor) {
    m_dotColor = dotColor;
}

inline CDotObject::CDotObject(CWap* owner, i32 id, i32 objectFlags)
    : CDynamic(owner, id, objectFlags) {
    m_dotColor = 0;
}

RVA(0x0015c070, 0x159)
inline CDotObject::~CDotObject() {
    Unload();
}

RVA(0x0015c1d0, 0x26)
inline b32 CDotObject::SetupDot(i32 x, i32 y, i32 sortKey, CLogic* logicTemplate, i32 dotColor) {
    m_dotColor = static_cast<u8>(dotColor);
    return CDynamic::Setup(x, y, sortKey, logicTemplate);
}

RVA(0x0015c200, 0x82)
inline void CDotObject::Unload() {
    m_dotColor = 0;
    CDynamic::Unload();
}

#endif // GRUNTZ_WWD_WWDGAMEOBJECTFAMILYINLINE_H
