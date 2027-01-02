#ifndef GRUNTZ_IMAGE_CIMAGESHADE_H
#define GRUNTZ_IMAGE_CIMAGESHADE_H

#include <ShadeBlit/DDrawShadeBlit.h>
#include <Wap/CImage.h>

#include <stddef.h>

inline void CImage::SetShadeMode(ShadeMode mode) {
    if (m_shadeBlitter != NULL) {
        m_shadeBlitter->Select(mode, NULL);
    }
}

inline void CImage::SetShadeTable(CShadeTable* shadeTable) {
    if (shadeTable != NULL && m_shadeBlitter != NULL) {
        m_shadeBlitter->m_shadeTable = shadeTable;
    }
}

#endif // GRUNTZ_IMAGE_CIMAGESHADE_H
