#ifndef GRUNTZ_WAP_DYNAMIC_H
#define GRUNTZ_WAP_DYNAMIC_H

#include <rva.h>

#include <Enums.h>
#include <Gruntz/FrameClock.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Ints.h>
#include <Wap/ImageSet.h>
#include <Wap/WwdGridIter.h>
#include <Wap32/CoordUnset.h>
#include <Wap32/WapObj.h>
#include <Wwd/AniAdvanceCursor.h>
#include <Wwd/DynamicMgr.h>
#include <Wwd/Logic.h>
#include <Wwd/RenderState.h>
#include <Wwd/WwdGameObjectFlags.h>
#include <Wwd/WwdObjectType.h>

GZ_ENUM_FORWARD(MoveMode);

class CVirtPage;
class CPage;
class CContainerObject;
class CImageSet;

class CImage;
class CSound;
class CAni;

extern i32 g_wwdObjIdCounter;

GZ_ENUM_CONST_BEGIN(SpriteFrameIndex)
    SPRITE_FRAME_NONE = -1
GZ_ENUM_CONST_END(SpriteFrameIndex)

class CDynamic : public CRenderState {
public:
    CDynamic(CWap* owner, i32 id, i32 objectFlags);
    virtual ~CDynamic() OVERRIDE;

    virtual b32 IsValid() OVERRIDE;

    virtual void Term() OVERRIDE;

    virtual b32 Setup(i32 x, i32 y, i32 sortKey, CLogic* logicTemplate);

    virtual void Render(CVirtPage* ctx) = 0;
    virtual void BltDirty(CVirtPage* dst, CVirtPage* src) = 0;
    virtual void BltDirtyEx(CPage* dst, CVirtPage* src, CVirtPage* restoreSrc) = 0;
    virtual void BltDirtyRegions(CVirtPage* dst, CVirtPage* src, CVirtPage* restoreSrc) = 0;

    virtual b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long object);

    void NotifyHit(CDynamic* p);
    void NotifyAttack(CDynamic* target);
    i32 NotifyBump(CDynamic* other) {
        m_bumpSource = other;
        LogicDispatchFn dispatch = m_bumpLogic->GetDispatch();
        return dispatch(this);
    }

    MoveMode GetMoveMode() const {
        return m_moveMode;
    }
    void SetMoveMode(MoveMode mode) {
        m_moveMode = mode;
    }

    void SetObjectType(WwdObjectType type) {
        m_objectType = type;
    }
    void SetHitTypeFlags(WwdObjectType flags) {
        m_hitTypeFlags = flags;
    }
    i32 GetDirection() const {
        return m_direction;
    }
    void SetDirection(i32 direction) {
        m_direction = direction;
    }

    i32 GetFaceDirection() const {
        return m_faceDirection;
    }

    i32 GetPowerup() const {
        return m_powerup;
    }
    void SetPowerup(i32 powerup) {
        m_powerup = powerup;
    }

    i32 GetDamage() const {
        return m_damage;
    }
    void SetDamage(i32 damage) {
        m_damage = damage;
    }

    i32 GetScore() const {
        return m_score;
    }
    void SetScore(i32 score) {
        m_score = score;
    }

    i32 GetPoints() const {
        return m_points;
    }
    void SetPoints(i32 points) {
        m_points = points;
    }

    i32 GetSpeedX() const {
        return m_speedX;
    }
    i32 GetSpeedY() const {
        return m_speedY;
    }
    void SetSpeedX(i32 speed) {
        m_speedX = speed;
    }
    void SetSpeedY(i32 speed) {
        m_speedY = speed;
    }

    i32 GetObjectId() const {
        return m_objectId;
    }

    b32 HasMoveRect() const {
        return m_moveRect.left != COORD_UNSET;
    }
    b32 HasHitRect() const {
        return m_hitRect.left != COORD_UNSET;
    }
    b32 HasAttackRect() const {
        return m_attackRect.left != COORD_UNSET;
    }

    i32 HasFlags(WwdGameObjectFlags flags) const {
        return m_flags & IDX(flags);
    }
    i32 HitBits(CDynamic* attacker) const {
        return static_cast<i32>(attacker->m_objectType) & IDX(m_hitTypeFlags);
    }
    i32 AttackBits(CDynamic* target) const {
        return static_cast<i32>(target->m_objectType) & IDX(m_attackTypeMask);
    }
    i32 BumpBits(CDynamic* target) const {
        return static_cast<i32>(target->m_objectType) & IDX(m_bumpTypeMask);
    }
    RECT& MoveRectAt(const i32& x, const i32& y, RECT& bounds) const {
        i32 left = m_moveRect.left + x;
        i32 top = y;
        top += m_moveRect.top;
        i32 right = x + m_moveRect.right;
        i32 bottom = m_moveRect.bottom + y;
        bounds.left = left;
        bounds.top = top;
        bounds.right = right;
        bounds.bottom = bottom;
        return bounds;
    }

    b32 MoveRectsOverlapAt(const i32& x, const i32& y, CDynamic* b, RECT& bounds) const {
        const RECT& aBounds = MoveRectAt(x, y, bounds);
        i32 bLeft = b->m_screenX + b->m_moveRect.left;
        i32 bTop = b->m_moveRect.top + b->m_screenY;
        i32 bBottom = b->m_screenY + b->m_moveRect.bottom;
        i32 bRight = b->m_screenX + b->m_moveRect.right;
        return aBounds.left <= bRight && aBounds.right >= bLeft && aBounds.top <= bBottom
               && aBounds.bottom >= bTop;
    }

    b32 PrepareSave(CArchiver* ar);
    b32 Serialize(CArchiver* ar);
    b32 WriteSnapshot(CArchiver* ar, u32 flags);
    b32 Deserialize(CArchiver* ar);
    b32 ResolveCarrier(CArchiver* ar);

    b32 EnsureHitLogic(CLogic* logicTemplate);
    b32 EnsureAttackLogic(CLogic* logicTemplate);
    b32 EnsureBumpLogic(CLogic* logicTemplate);
    void AddLogicHit(char* key);
    void AddLogicAttack(char* key);
    void AddLogicBump(char* key);
    b32 DispatchState(i32 eventCode);

    const i32& GetSortKey() const {
        return m_sortKey;
    }

    void SetSortKey(i32 key) {
        if (m_sortKey != key) {
            m_sortKey = key;
            AddFlags(IDX(WWD_GAME_OBJECT_FLAG_SORT_PENDING));
        }
    }

    i32 m_sortKey;

    POSITION m_listPos;

    CLogic* GetLogicRecord() const {
        return m_logicRecord;
    }

    CLogic* m_logicRecord;
    CLogic* m_hitLogic;
    CDynamic* m_hitSource;
    CLogic* m_attackLogic;
    CDynamic* m_attackTarget;
    CLogic* m_bumpLogic;
    CDynamic* m_bumpSource;

    CDynamic* m_carrier;

    WwdRegion m_region;

    WwdDirtyRect m_lastDirty;

    CString m_name;

    CDynamic* m_attachedObject;

    MoveMode m_moveMode;
    GZ_ENUM_STORAGE(WwdObjectType, u32) m_objectType;

    WwdObjectType m_hitTypeFlags;
    WwdObjectType m_attackTypeMask;

    GZ_ENUM_STORAGE(WwdObjectType, u32) m_bumpTypeMask;
    i32 m_moveResX;
    i32 m_moveResY;
    i32 m_unusedMoveRes;
    i32 m_spawnX;
    i32 m_spawnY;
    i32 m_spawnSortKey;
    i32 m_unusedSpawnValue;
    i32 m_score;
    i32 m_points;
    i32 m_powerup;
    i32 m_damage;

    const i32& GetSmarts() const {
        return m_smarts;
    }
    void SetSmarts(i32 value) {
        m_smarts = value;
    }

    i32 m_smarts;
    i32 GetHealth() const {
        return m_health;
    }
    void SetHealth(i32 health) {
        m_health = health;
    }

    i32 m_health;

    i32 m_direction;
    i32 m_faceDirection;

    RECT m_moveRect;

    RECT m_hitRect;

    RECT m_attackRect;

    i32 m_speedX;
    i32 m_speedY;
    i32 m_unusedSpeed1;
    i32 m_unusedSpeed2;
    i32 m_deltaX;
    i32 m_deltaY;
    i32 m_unusedDelta;
    i32 m_gameFlags;
    i32 m_carrierId;
    i32 m_objectId;
};

class CSprite : public CDynamic {
public:
    CSprite(CWap* owner, i32 id, i32 objectFlags);
    virtual ~CSprite() OVERRIDE;
    virtual void Term() OVERRIDE;
    virtual unsigned long GetType() OVERRIDE;
    virtual b32 Setup(i32 x, i32 y, i32 sortKey, CLogic* logicTemplate) OVERRIDE;
    virtual void Render(CVirtPage* ctx) OVERRIDE;
    virtual void BltDirty(CVirtPage* dst, CVirtPage* src) OVERRIDE;
    virtual void BltDirtyEx(CPage* dst, CVirtPage* src, CVirtPage* restoreSrc) OVERRIDE;
    virtual void BltDirtyRegions(CVirtPage* dst, CVirtPage* src, CVirtPage* restoreSrc) OVERRIDE;
    virtual b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long object) OVERRIDE;

    CAniAdvanceCursor& GetAnimationCursor() {
        return m_animationCursor;
    }

    CImageSet* GetImageSet() const {
        return m_imageSet;
    }

    CSound* GetSoundCue() const {
        return m_soundCue;
    }

    i32 GetFrameIndex() const {
        return m_frameIndex;
    }
    CImage* GetFrameImage() const {
        return m_frameImage;
    }

    void SetImageFrame(i32 frame) {
        CImageSet* imageSet = m_imageSet;
        if (imageSet != NULL) {
            CImage* image = imageSet->GetAt(frame);
            m_frameImage = image;
            m_frameIndex = frame;
        }
    }
    void SetImageFrameByName(const char* key, i32 frame);
    void SetImageSetByName(const char* name);
    b32 SetAnimationByName(const char* key, b32 advanceImmediately);
    b32 SetSoundCueByName(const char* name);
    RVA(0x00058b60, 0x2d)
    void SetAni(CAni* animation, b32 advanceImmediately) {
        m_animationCursor.SetAnimation(animation);
        if (advanceImmediately) {
            m_animationCursor.Advance(g_engineFrameDelta);
        }
    }
    b32 IntersectsViewport();

    void SetImageOffset(i32 x, i32 y) {
        m_imageOffsetX = x;
        m_imageOffsetY = y;
    }
    void MoveBy(i32 dx, i32 dy) {
        m_screenX += dx;
        m_screenY += dy;
    }
    void MoveByMirrored(i32 dx, i32 dy) {
        m_screenX -= dx;
        m_screenY += dy;
    }
    RVA(0x0015cc50, 0x38)
    void ClampToFirstFrame() {
        if (m_imageSet != NULL) {
            m_frameIndex = m_imageSet->GetMinIndex();
            m_frameImage = m_imageSet->GetAt(m_frameIndex);
        }
    }
    RVA(0x0015cc90, 0x38)
    void ClampToLastFrame() {
        if (m_imageSet != NULL) {
            m_frameIndex = m_imageSet->GetMaxIndex();
            m_frameImage = m_imageSet->GetAt(m_frameIndex);
        }
    }
    void NextFrame() {
        if (m_imageSet != NULL) {
            m_frameIndex++;
            m_frameImage = m_imageSet->GetAt(m_frameIndex);
            if (m_frameImage == NULL) {
                m_frameIndex = m_imageSet->GetMinIndex();
                m_frameImage = m_imageSet->GetAt(m_frameIndex);
            }
        }
    }
    void PrevFrame() {
        if (m_imageSet != NULL) {
            if (m_frameIndex == m_imageSet->GetMinIndex()) {
                m_frameIndex = m_imageSet->GetMaxIndex();
            } else {
                m_frameIndex--;
            }
            m_frameImage = m_imageSet->GetAt(m_frameIndex);
        }
    }
    void SetFrame(i32 frame) {
        if (m_imageSet != NULL) {
            m_frameImage = m_imageSet->GetAt(frame);
            m_frameIndex = frame;
        }
    }
    void AdvanceFrame(i32 count) {
        if (m_imageSet != NULL) {
            m_frameIndex += count;
            m_frameImage = m_imageSet->GetAt(m_frameIndex);
            if (m_frameImage == NULL) {
                ClampToLastFrame();
            }
        }
    }
    void RewindFrame(i32 count) {
        if (m_imageSet != NULL) {
            m_frameIndex -= count;
            m_frameImage = m_imageSet->GetAt(m_frameIndex);
            if (m_frameImage == NULL) {
                ClampToFirstFrame();
            }
        }
    }
    b32 ReadSpriteState(CArchiver* stream);
    b32 WriteSpriteState(CArchiver* stream);

    i32 m_unusedFrameIndex;
    i32 m_frameIndex;
    CImageSet* m_imageSet;
    CImage* m_frameImage;
    CSound* m_soundCue;
    CAniAdvanceCursor m_animationCursor;
};

class CContainerObject : public CSprite {
public:
    CContainerObject(CWap* owner, i32 id, i32 objectFlags);
    virtual ~CContainerObject() OVERRIDE;
    virtual b32 IsValid() OVERRIDE;
    virtual void Term() OVERRIDE;
    virtual unsigned long GetType() OVERRIDE;

    virtual b32 Setup(i32 x, i32 y, i32 sortKey, CLogic* logicTemplate) OVERRIDE;
    virtual void Render(CVirtPage* ctx) OVERRIDE;
    virtual void BltDirty(CVirtPage* dst, CVirtPage* src) OVERRIDE;
    virtual void BltDirtyEx(CPage* dst, CVirtPage* src, CVirtPage* restoreSrc) OVERRIDE;
    virtual void BltDirtyRegions(CVirtPage* dst, CVirtPage* src, CVirtPage* restoreSrc) OVERRIDE;

    void Clear();
    b32 AddChild(CDynamic* child);
    b32 RemoveChild(CDynamic* child);
    i32 DispatchChildLogic();

    CSprite*
    CreateObject(int id, int x, int y, int sortKey, CLogic* logicTemplate, int objectFlags);
    CSprite* CreateNamed(int id, int x, int y, int sortKey, const char* name, int objectFlags);

    CObList m_children;

    i32 m_unused;
};

class CDeferredObject : public CDynamic {
public:
    CDeferredObject(CWap* owner, i32 id, i32 objectFlags);
    virtual ~CDeferredObject() OVERRIDE;
    virtual b32 IsValid() OVERRIDE;
    virtual void Term() OVERRIDE;
    virtual unsigned long GetType() OVERRIDE;
    virtual void Render(CVirtPage* ctx) OVERRIDE;
    virtual void BltDirty(CVirtPage* dst, CVirtPage* src) OVERRIDE;
    virtual void BltDirtyEx(CPage* dst, CVirtPage* src, CVirtPage* restoreSrc) OVERRIDE;
    virtual void BltDirtyRegions(CVirtPage* dst, CVirtPage* src, CVirtPage* restoreSrc) OVERRIDE;

    virtual b32 SetupDeferred(i32 sortKey, CLogic* logicTemplate);
};

class CDotObject : public CDynamic {
public:
    CDotObject(CWap* owner, i32 id, i32 objectFlags);
    virtual ~CDotObject() OVERRIDE;
    virtual b32 IsValid() OVERRIDE;
    virtual void Term() OVERRIDE;
    virtual unsigned long GetType() OVERRIDE;
    virtual void Render(CVirtPage* ctx) OVERRIDE;
    virtual void BltDirty(CVirtPage* dst, CVirtPage* src) OVERRIDE;
    virtual void BltDirtyEx(CPage* dst, CVirtPage* src, CVirtPage* restoreSrc) OVERRIDE;
    virtual void BltDirtyRegions(CVirtPage* dst, CVirtPage* src, CVirtPage* restoreSrc) OVERRIDE;

    virtual b32 SetupDot(i32 x, i32 y, i32 sortKey, CLogic* logicTemplate, i32 dotColor);
    virtual u8 GetDotColor();
    virtual void SetDotColor(u8 dotColor);

    u8 m_dotColor;
};

inline CDynamic* CDynamicMgr::GetNextObject(POSITION& pos) {
    return static_cast<CDynamic*>(m_list.GetNext(pos));
}
inline CSprite* CDynamicMgr::GetSpriteById(i32 objectId) {
    CDynamic* found = NULL;
    if (MapLookupById(m_objectsById, objectId, found) == false) {
        return NULL;
    }
    if (found == NULL) {
        return NULL;
    }
    return found->GetType() == CLASSID_WWD_SPRITE_OBJECT ? static_cast<CSprite*>(found) : NULL;
}
inline CDynamic* CDynamicMgr::HeadChild() const {
    return static_cast<CDynamic*>(m_list.GetHead());
}

#endif // GRUNTZ_WAP_DYNAMIC_H
