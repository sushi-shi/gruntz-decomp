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

static inline void
DrawObjectDebugRect(CDynamic* obj, const RECT& objectRect, CPlane* view, CVirtPage* drawHost) {
    i32 ox = obj->m_screenX;
    RECT rc;
    rc.left = objectRect.left + ox;
    i32 oy = obj->m_screenY;
    rc.top = objectRect.top + oy;
    rc.right = objectRect.right + ox;
    rc.bottom = objectRect.bottom + oy;
    view->WorldToViewport(&rc.left, &rc.top);
    view->WorldToViewport(&rc.right, &rc.bottom);
    drawHost->DrawBox(&rc, 0xff);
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
