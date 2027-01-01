#ifndef GRUNTZ_WAP_WAPFINDINLINE_H
#define GRUNTZ_WAP_WAPFINDINLINE_H

#include <Utils/MapTyped.h>
#include <Wap/ImageSet.h>
#include <Wap/ImageSetMgr.h>
#include <Wap/Wap.h>

inline CImageSet* CWap::FindImageSet(LPCTSTR name) {
    return MapFind<CImageSet>(m_imageRegistry->m_imageSetsByName, name);
}

inline CImage* CWap::FindFrame(LPCTSTR name, i32 index) {
    CImageSet* imageSet = FindImageSet(name);
    if (imageSet == NULL) {
        return NULL;
    }
    return imageSet->GetAt(index);
}

#endif // GRUNTZ_WAP_WAPFINDINLINE_H
