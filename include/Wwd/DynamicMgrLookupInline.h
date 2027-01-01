#ifndef GRUNTZ_WWD_DYNAMICMGRLOOKUPINLINE_H
#define GRUNTZ_WWD_DYNAMICMGRLOOKUPINLINE_H

#include <Ints.h>
#include <Utils/MapTyped.h>
#include <Wap/Dynamic.h>
#include <Wwd/Plane.h>
#include <Wwd/VirtPage.h>

inline void* WwdKey(CDynamic* o) {
    // API-forced: CMapPtrToPtr keys an integer id through its void* key.
    return reinterpret_cast<void*>(o->GetObjectId());
}

static inline void PlaceObjectRect(RECT& rc, CDynamic* obj, const RECT& objectRect) {
    rc.left = objectRect.left + obj->m_screenX;
    rc.top = objectRect.top + obj->m_screenY;
    rc.right = objectRect.right + obj->m_screenX;
    rc.bottom = objectRect.bottom + obj->m_screenY;
}

static inline CDynamic* LookupObjectById(CMapPtrToPtr& byId, i32 id) {
    CDynamic* found = NULL;
    if (MapLookupById(byId, id, found) == false) {
        return NULL;
    }
    if (found == NULL) {
        return NULL;
    }
    return found;
}

inline CDynamic* LookupActiveObject(CMapPtrToPtr& map, void* key) {
    CDynamic* found = NULL;
    if (MapLookup(map, key, found) == false) {
        return NULL;
    }
    if (found == NULL) {
        return NULL;
    }
    return found;
}

#endif // GRUNTZ_WWD_DYNAMICMGRLOOKUPINLINE_H
