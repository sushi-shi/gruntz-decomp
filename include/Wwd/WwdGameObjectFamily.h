#ifndef GRUNTZ_WWD_WWDGAMEOBJECTFAMILY_H
#define GRUNTZ_WWD_WWDGAMEOBJECTFAMILY_H

#include <rva.h>

#include <DDrawMgr/DDrawWorker.h>
#include <DDrawMgr/DynamicMgr.h>
#include <DDrawMgr/Logic.h>
#include <Enums.h>
#include <Gruntz/AniAdvanceCursor.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/ResolveNode.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/WwdGridIter.h>
#include <Ints.h>
#include <Wap32/CoordUnset.h>
#include <Wap32/WapObj.h>
#include <Wwd/WwdGameObjectFlags.h>
#include <Wwd/WwdObjectType.h>
#include <Wwd/WwdObjMgr.h>

GZ_ENUM_FORWARD(MoveMode);

class CVirtPage;
class CRenderSurface;
class CWwdGameObject;
class CImageSet;

class CImage;
class CSound;
class CAni;

class CDynamic : public CRenderState {
public:
    CDynamic(CWap* owner, i32 id, i32 objectFlags);
    virtual ~CDynamic() OVERRIDE;

    virtual b32 IsValid() OVERRIDE;

    virtual void Unload() OVERRIDE;

    virtual b32 Setup(i32 x, i32 y, i32 sortKey, CLogic* logicTemplate);

    virtual void Render(CVirtPage* ctx) = 0;
    virtual void BltDirty(CVirtPage* dst, CVirtPage* src) = 0;
    virtual void BltDirtyEx(CRenderSurface* dst, CVirtPage* src, CVirtPage* restoreSrc) = 0;
    virtual void BltDirtyRegions(CVirtPage* dst, CVirtPage* src, CVirtPage* restoreSrc) = 0;

    virtual b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long object);

    void Notify(CDynamic* p);
    void NotifyAttack(CDynamic* target);
    i32 NotifyCollision(CDynamic* other) {
        m_hitOther = other;
        LogicRecordDispatchFn dispatch = m_collisionLogic->GetDispatch();
        return dispatch(this);
    }

    MoveMode GetMoveMode() const {
        return m_moveMode;
    }
    void SetMoveMode(MoveMode mode) {
        m_moveMode = mode;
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

    b32 HasMovementBounds() const {
        return m_extent.left != COORD_UNSET;
    }
    b32 HasHitBounds() const {
        return m_area.left != COORD_UNSET;
    }
    b32 HasAttackBounds() const {
        return m_switchRect.left != COORD_UNSET;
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
    i32 CollisionBits(CDynamic* target) const {
        return static_cast<i32>(target->m_objectType) & IDX(m_collMask);
    }
    RECT& ExtentAt(const i32& x, const i32& y, RECT& bounds) const {
        i32 left = m_extent.left + x;
        i32 top = y;
        top += m_extent.top;
        i32 right = x + m_extent.right;
        i32 bottom = m_extent.bottom + y;
        bounds.left = left;
        bounds.top = top;
        bounds.right = right;
        bounds.bottom = bottom;
        return bounds;
    }

    b32 ExtentsOverlapAt(const i32& x, const i32& y, CDynamic* b, RECT& bounds) const {
        const RECT& aBounds = ExtentAt(x, y, bounds);
        i32 bLeft = b->m_screenX + b->m_extent.left;
        i32 bTop = b->m_extent.top + b->m_screenY;
        i32 bBottom = b->m_screenY + b->m_extent.bottom;
        i32 bRight = b->m_screenX + b->m_extent.right;
        return aBounds.left <= bRight && aBounds.right >= bLeft && aBounds.top <= bBottom
               && aBounds.bottom >= bTop;
    }

    b32 PrepareSave(CArchiver* ar);
    b32 Serialize(CArchiver* ar);
    b32 WriteSnapshot(CArchiver* dst, LogicTypeId unused);
    b32 Deserialize(CArchiver* ar);
    b32 ResolveCarrier(b32 gate);

    b32 EnsureHitLogic(CLogic* logicTemplate);
    b32 EnsureAttackLogic(CLogic* logicTemplate);
    b32 EnsureBumpLogic(CLogic* logicTemplate);
    void AddLogicHit(char* key);
    void AddLogicAttack(char* key);
    void AddLogicBump(char* key);
    b32 NotifyForEventCode(i32 eventCode);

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

    POSITION m_posCache;

    CLogic* const& GetLogicRecord() const {
        return m_logicRecord;
    }

    CLogic* m_logicRecord;
    CLogic* m_hitLogic;
    CDynamic* m_hitSource;
    CLogic* m_attackLogic;
    CDynamic* m_attackTarget;
    CLogic* m_collisionLogic;
    CDynamic* m_hitOther;

    CDynamic* m_carrier;

    WwdRegion m_region;

    WwdDirtyRect m_shadow;

    CString m_name;

    // @identity-TODO: this word is only initialized; the later reserved scalar
    // members are save-streamed without a game-object operation reading them.
    i32 m_reservede0;

    MoveMode m_moveMode;
    GZ_ENUM_STORAGE(WwdObjectType, u32) m_objectType;

    WwdObjectType m_hitTypeFlags;
    WwdObjectType m_attackTypeMask;

    GZ_ENUM_STORAGE(WwdObjectType, u32) m_collMask;
    i32 m_strideX;
    i32 m_strideY;
    i32 m_reserved100;
    i32 m_spawnX;
    i32 m_spawnY;
    i32 m_spawnSortKey;
    i32 m_reserved110;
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

    RECT m_extent;

    RECT m_area;

    RECT m_switchRect;

    i32 m_speedX;
    i32 m_speedY;
    i32 m_reserved16c;
    i32 m_reserved170;
    i32 m_deltaX;
    i32 m_deltaY;
    i32 m_reserved17c;
    i32 m_reserved180;
    i32 m_carrierId;
    i32 m_objectId;
};

class CSprite : public CDynamic {
public:
    CSprite(CWap* owner, i32 id, i32 objectFlags);
    virtual ~CSprite() OVERRIDE;
    virtual void Unload() OVERRIDE;
    virtual unsigned long GetType() OVERRIDE;
    virtual b32 Setup(i32 x, i32 y, i32 sortKey, CLogic* logicTemplate) OVERRIDE;
    virtual void Render(CVirtPage* ctx) OVERRIDE;
    virtual void BltDirty(CVirtPage* dst, CVirtPage* src) OVERRIDE;
    virtual void BltDirtyEx(CRenderSurface* dst, CVirtPage* src, CVirtPage* restoreSrc) OVERRIDE;
    virtual void BltDirtyRegions(CVirtPage* dst, CVirtPage* src, CVirtPage* restoreSrc) OVERRIDE;
    virtual b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long object) OVERRIDE;

    CAniAdvanceCursor& GetAnimationCursor() {
        return m_animationCursor;
    }

    CImageSet* GetImageSet() const {
        return m_imageSet;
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
    void SetAni(CAni* animation, b32 advanceImmediately);
    b32 IntersectsViewport();

    void SetImageOffset(i32 x, i32 y) {
        m_imageOffsetX = x;
        m_imageOffsetY = y;
    }
    void MoveBy(i32 dx, i32 dy) {
        if (HAS(m_stateFlags, SPRITE_STATE_MIRROR)) {
            m_screenX -= dx;
        } else {
            m_screenX += dx;
        }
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

    i32 m_reserved18c; // reset to -1 with m_frameIndex; never read
    i32 m_frameIndex;
    CImageSet* m_imageSet;
    CImage* m_frameImage;
    CSound* m_soundCue;
    CAniAdvanceCursor m_animationCursor;
};

class CWwdGameObject : public CSprite {
public:
    CWwdGameObject(CWap* owner, i32 id, i32 objectFlags);
    virtual ~CWwdGameObject() OVERRIDE;
    virtual b32 IsValid() OVERRIDE;
    virtual void Unload() OVERRIDE;
    virtual unsigned long GetType() OVERRIDE;

    virtual b32 Setup(i32 x, i32 y, i32 sortKey, CLogic* logicTemplate) OVERRIDE;
    virtual void Render(CVirtPage* ctx) OVERRIDE;
    virtual void BltDirty(CVirtPage* dst, CVirtPage* src) OVERRIDE;
    virtual void BltDirtyEx(CRenderSurface* dst, CVirtPage* src, CVirtPage* restoreSrc) OVERRIDE;
    virtual void BltDirtyRegions(CVirtPage* dst, CVirtPage* src, CVirtPage* restoreSrc) OVERRIDE;

    void Clear();
    b32 AddChild(CDynamic* child);
    b32 RemoveChild(CDynamic* child);
    i32 DispatchChildLogic();

    CWwdGameObject*
    CreateObject(int id, int x, int y, int sortKey, CLogic* logicTemplate, int objectFlags);
    CWwdGameObject*
    CreateNamed(int id, int x, int y, int sortKey, const char* name, int objectFlags);

    CObList m_children;

    i32 m_reserved1f8; // zeroed in ctor/Unload only
};

class CWwdDeferredObject : public CDynamic {
public:
    CWwdDeferredObject(CWap* owner, i32 id, i32 objectFlags);
    virtual ~CWwdDeferredObject() OVERRIDE;
    virtual b32 IsValid() OVERRIDE;
    virtual void Unload() OVERRIDE;
    virtual unsigned long GetType() OVERRIDE;
    virtual void Render(CVirtPage* ctx) OVERRIDE;
    virtual void BltDirty(CVirtPage* dst, CVirtPage* src) OVERRIDE;
    virtual void BltDirtyEx(CRenderSurface* dst, CVirtPage* src, CVirtPage* restoreSrc) OVERRIDE;
    virtual void BltDirtyRegions(CVirtPage* dst, CVirtPage* src, CVirtPage* restoreSrc) OVERRIDE;

    virtual b32 SetupDeferred(i32 sortKey, CLogic* logicTemplate);
};

class CWwdDotObject : public CDynamic {
public:
    CWwdDotObject(CWap* owner, i32 id, i32 objectFlags);
    virtual ~CWwdDotObject() OVERRIDE;
    virtual b32 IsValid() OVERRIDE;
    virtual void Unload() OVERRIDE;
    virtual unsigned long GetType() OVERRIDE;
    virtual void Render(CVirtPage* ctx) OVERRIDE;
    virtual void BltDirty(CVirtPage* dst, CVirtPage* src) OVERRIDE;
    virtual void BltDirtyEx(CRenderSurface* dst, CVirtPage* src, CVirtPage* restoreSrc) OVERRIDE;
    virtual void BltDirtyRegions(CVirtPage* dst, CVirtPage* src, CVirtPage* restoreSrc) OVERRIDE;

    virtual b32 SetupDot(i32 x, i32 y, i32 sortKey, CLogic* logicTemplate, i32 dotColor);
    virtual u8 GetDotColor();
    virtual void SetDotColor(u8 dotColor);

    u8 m_dotColor;
};

inline CDynamic* CDynamicMgr::NextChild(POSITION& pos) {
    return static_cast<CDynamic*>(m_list.GetNext(pos));
}
inline CDynamic* CDynamicMgr::HeadChild() const {
    return static_cast<CDynamic*>(m_list.GetHead());
}

#define CLEAR_WWD_GAME_OBJECT_CHILDREN                                                             \
    POSITION pos = m_children.GetHeadPosition();                                                   \
    while (pos != NULL) {                                                                          \
        CObject* child = m_children.GetNext(pos);                                                  \
        if (child != NULL) {                                                                       \
            delete child;                                                                          \
        }                                                                                          \
    }                                                                                              \
    m_children.RemoveAll()

#endif // GRUNTZ_WWD_WWDGAMEOBJECTFAMILY_H
