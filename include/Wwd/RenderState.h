#ifndef GRUNTZ_WWD_RENDERSTATE_H
#define GRUNTZ_WWD_RENDERSTATE_H

#include <rva.h>

#include <Enums.h>
#include <Gruntz/SpriteStateFlags.h>
#include <Ints.h>
#include <ShadeTable/ShadeTableCache.h>
#include <Wap32/CoordUnset.h>
#include <Wap32/WapObj.h>

#include <stddef.h>

class CWap;

GZ_ENUM_CONST_BEGIN(DirtyRectState)
    DIRTY_RECT_INVALID = -1,
    DIRTY_RECT_VALID = 0
GZ_ENUM_CONST_END(DirtyRectState)

struct WwdDirtyRect {
    RVA(0x0015b270, 0x11)
    WwdDirtyRect() {
        m_rect.left = COORD_UNSET;
        m_armed = DIRTY_RECT_INVALID;
    }

    RVA(0x0015b290, 0x10)
    ~WwdDirtyRect() {}

    b32 IsValid() const {
        return m_armed != DIRTY_RECT_INVALID;
    }
    void Validate() {
        m_armed = DIRTY_RECT_VALID;
    }
    void Invalidate() {
        m_armed = DIRTY_RECT_INVALID;
    }
    void Reset() {
        m_rect.left = COORD_UNSET;
        m_armed = DIRTY_RECT_INVALID;
    }
    void Set(const RECT& rect, i32 width, i32 height) {
        m_position.x = rect.left;
        m_position.y = rect.top;
        m_size.cx = width;
        m_size.cy = height;
        m_rect = rect;
        m_armed = DIRTY_RECT_VALID;
    }
    CPoint m_position;
    RECT m_rect;
    CSize m_size;
    i32 m_armed;
};

class CRenderState : public CWapObj {
public:
    void SetStateFlags(SpriteStateFlags flags) {
        m_stateFlags = flags;
    }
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

    inline void SetShadeTableAndMode(ShadeMode mode, CShadeTable* table);
    inline void SetShadeOverride(ShadeMode mode, CShadeTable* table);
    ShadeMode GetShadeMode() const {
        return m_shadeMode;
    }
    inline void ClearShadeOverride();
    virtual void Term() OVERRIDE;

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

    class CWorldMgr* m_level;
    SpriteStateFlags m_stateFlags;
    i32 m_flashCountdown;
    i32 m_flashInterval;
    CShadeTable* m_shadeTable;
    ShadeMode m_shadeMode;
    i32 m_shadeAlpha;
    b32 m_hasShadeOverride;
    i32 m_screenX;

    i32 m_screenY;

    RECT m_clip;
};

#define SET_SHADE_OVERRIDE_SPLIT(activeNode, node, mode, table)                                    \
    activeNode->m_hasShadeOverride = true;                                                         \
    node->m_shadeMode = mode;                                                                      \
    node->m_shadeTable = table

#define SET_SHADE_OVERRIDE_MODE(node, mode)                                                        \
    (node)->m_hasShadeOverride = true;                                                             \
    (node)->m_shadeMode = (mode)

#define SET_SHADE_OVERRIDE_ALPHA(node, mode, alpha)                                                \
    node->m_hasShadeOverride = true;                                                               \
    node->m_shadeMode = mode;                                                                      \
    node->m_shadeAlpha = alpha

RVA(0x00154a50, 0x23)
inline CRenderState::~CRenderState() {
    Term();
}

RVA(0x00154a80, 0x13)
inline void CRenderState::Term() {
    m_screenX = COORD_UNSET;
    m_dirty.Reset();
}

#endif // GRUNTZ_WWD_RENDERSTATE_H
