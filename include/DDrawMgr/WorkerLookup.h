#ifndef DDRAWMGR_WORKERLOOKUP_H
#define DDRAWMGR_WORKERLOOKUP_H

#include <DDrawMgr/DDrawWorker.h>
#include <Utils/MapTyped.h>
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

#endif // DDRAWMGR_WORKERLOOKUP_H
