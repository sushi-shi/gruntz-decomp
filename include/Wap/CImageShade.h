#ifndef GRUNTZ_IMAGE_CIMAGESHADE_H
#define GRUNTZ_IMAGE_CIMAGESHADE_H

#include <ShadeBlit/DDrawShadeBlit.h>
#include <Wap/CImage.h>

#include <stddef.h>

inline void SetImageShadeMode(CImage* image, ShadeMode mode) {
    if (image->GetShadeBlitter() != NULL) {
        image->GetShadeBlitter()->Select(mode, NULL);
    }
}

inline void SetImageShadeTable(CImage* image, CShadeTable* shadeTable) {
    if (shadeTable != NULL && image->GetShadeBlitter() != NULL) {
        image->GetShadeBlitter()->m_shadeTable = shadeTable;
    }
}

#endif // GRUNTZ_IMAGE_CIMAGESHADE_H
