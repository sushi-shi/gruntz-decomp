#include <Wwd/StdAfx.h>

#include <rva.h>

#include <Wwd/RenderState.h>

#include <Enums.h>
#include <Wap/Wap.h>
#include <Wwd/RenderStateInline.h>

const i32 DEFAULT_FLASH_INTERVAL_MS = 50;

RVA(0x00164790, 0x41)
b32 CRenderState::SetPosition(i32 x, i32 y) {
    m_screenX = x;
    m_imageOffsetX = 0;
    m_imageOffsetY = 0;
    m_stateFlags = SPRITE_STATE_NONE;
    m_flashCountdown = 0;
    m_screenY = y;
    m_flashInterval = DEFAULT_FLASH_INTERVAL_MS;
    ClearShadeOverride();
    m_level = GetWorld()->GetLevel();
    return true;
}

RVA(0x001647e0, 0x48)
b32 CRenderState::Init(
    CWap* owner,
    i32 id,
    i32 resolveX,
    i32 resolveY,
    GZ_ENUM_PARAM(SpriteStateFlags, i32) stateFlags,
    i32 flags
) {
    m_world = owner;
    m_id = id;
    m_flags = flags;
    ClearShadeOverride();
    SetPosition(resolveX, resolveY);
    m_stateFlags = stateFlags;
    return true;
}
