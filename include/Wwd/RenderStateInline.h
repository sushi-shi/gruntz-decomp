#ifndef GRUNTZ_WWD_RENDERSTATEINLINE_H
#define GRUNTZ_WWD_RENDERSTATEINLINE_H

#include <DDrawMgr/PixelFormatMacros.h>
#include <Wwd/RenderState.h>

inline void CRenderState::ClearShadeOverride() {
    m_shadeTable = NULL;
    m_shadeMode = SHADE_COPY;
    m_hasShadeOverride = false;
}

inline void CRenderState::SetShadeOverride(ShadeMode mode, CShadeTable* table) {
    m_hasShadeOverride = true;
    m_shadeMode = mode;
    m_shadeTable = table;
}

inline void CRenderState::SetShadeTableAndMode(ShadeMode mode, CShadeTable* table) {
    m_hasShadeOverride = true;
    m_shadeTable = table;
    m_shadeMode = mode;
}

#endif // GRUNTZ_WWD_RENDERSTATEINLINE_H
