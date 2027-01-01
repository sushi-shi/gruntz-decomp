#ifndef GRUNTZ_GRUNTZ_RESOLVENODE_H
#define GRUNTZ_GRUNTZ_RESOLVENODE_H

#include <rva.h>

#include <DDrawMgr/ShadeTableCache.h>
#include <Gruntz/SpriteStateFlags.h>
#include <Ints.h>
#include <Wap32/CoordUnset.h>
#include <Wap32/WapObj.h>

#include <stddef.h>

class CWap;

struct WwdDirtyRect {
    RVA(0x0015b270, 0x11)
    WwdDirtyRect() {
        m_rect.left = COORD_UNSET;
        m_armed = -1;
    }

    RVA(0x0015b290, 0x10)
    ~WwdDirtyRect() {}

    b32 IsValid() const {
        return m_armed != -1;
    }
    void Validate() {
        m_armed = 0;
    }
    void Invalidate() {
        m_armed = -1;
    }
    void Reset() {
        m_rect.left = COORD_UNSET;
        m_armed = -1;
    }
    void Set(const RECT& rect, i32 width, i32 height) {
        m_position.x = rect.left;
        m_position.y = rect.top;
        m_size.cx = width;
        m_size.cy = height;
        m_rect = rect;
        m_armed = 0;
    }
    CPoint m_position;
    RECT m_rect;
    CSize m_size;
    i32 m_armed;
};

// @identity-TODO: original class spelling is unavailable; runtime class is inherited.
class CRenderState : public CWapObj {
public:
    b32 IsHidden() const {
        return HAS(m_stateFlags, SPRITE_STATE_NO_DRAW);
    }
    void Hide() {
        m_stateFlags |= SPRITE_STATE_NO_DRAW;
    }
    void Show() {
        m_stateFlags &= ~SPRITE_STATE_NO_DRAW;
    }

    i32 GetScreenX() const {
        return m_screenX;
    }
    i32 GetScreenY() const {
        return m_screenY;
    }
    void SetScreenX(i32 x) {
        m_screenX = x;
    }
    void SetScreenY(i32 y) {
        m_screenY = y;
    }

    void StopFlashing() {
        m_stateFlags &= ~SPRITE_STATE_FLASH;
    }

    inline void SetDrawFillReversed(ShadeMode mode, CShadeTable* table);
    inline void SetDrawFill(ShadeMode mode, CShadeTable* table);
    ShadeMode GetShadeMode() const {
        return m_shadeMode;
    }
    inline void ResetDrawFill();
    virtual void Unload() OVERRIDE;

    virtual i32 SetPosition(i32 x, i32 y);

    RVA(0x001549d0, 0x29)
    CRenderState() {
        m_screenX = COORD_UNSET;
        m_clip.left = COORD_UNSET;
        m_level = NULL;
        m_stateFlags = SPRITE_STATE_NONE;
    }
    CRenderState(CWap* owner, i32 id, i32 flags);

    RVA(0x00154a10, 0x16)
    virtual b32 IsValid() OVERRIDE {
        if (m_world != NULL && m_id != WAPOBJ_ID_NONE) {
            return true;
        }
        return false;
    }

    i32 Init(
        CWap* owner,
        i32 id,
        i32 resolveX,
        i32 resolveY,
        GZ_ENUM_PARAM(SpriteStateFlags, i32) stateFlags,
        i32 flags
    );

    virtual ~CRenderState() OVERRIDE;

    i32 m_imageOffsetX;
    i32 m_imageOffsetY;

    WwdDirtyRect m_dirty;

    class CGameLevel* m_level;
    SpriteStateFlags m_stateFlags;
    i32 m_flashCountdown;
    i32 m_flashInterval;
    CShadeTable* m_shadeTable;
    ShadeMode m_shadeMode;
    i32 m_fillFraction;
    b32 m_hasShadeOverride;
    i32 m_screenX;

    i32 m_screenY;

    RECT m_clip;
};

#define SET_SCREEN_POS(node, x, y)                                                                 \
    (node)->SetScreenX(x);                                                                         \
    (node)->SetScreenY(y)

#define SET_DRAW_FILL_SPLIT(activeNode, node, mode, table)                                         \
    activeNode->m_hasShadeOverride = true;                                                         \
    node->m_shadeMode = mode;                                                                      \
    node->m_shadeTable = table

#define SET_DRAW_FILL_MODE(node, mode)                                                             \
    (node)->m_hasShadeOverride = true;                                                             \
    (node)->m_shadeMode = (mode)

#define SET_DRAW_FILL_FRACTION(node, mode, fraction)                                               \
    node->m_hasShadeOverride = true;                                                               \
    node->m_shadeMode = mode;                                                                      \
    node->m_fillFraction = fraction

RVA(0x00154a50, 0x23)
inline CRenderState::~CRenderState() {
    Unload();
}

RVA(0x00154a80, 0x13)
inline void CRenderState::Unload() {
    m_screenX = COORD_UNSET;
    m_dirty.Reset();
}

#endif // GRUNTZ_GRUNTZ_RESOLVENODE_H
