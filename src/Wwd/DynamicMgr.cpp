#include <StdAfx.h>

#include <rva.h>

#include <DDrawMgr/DDrawSubMgrPages.h>
#include <DDrawMgr/DDrawSurfaceMgr.h>
#include <DDrawMgr/DDrawSurfacePair.h>
#include <DDrawMgr/DDrawWorkerHost.h>
#include <DDrawMgr/DDSurface.h>
#include <DDrawMgr/DDSurfaceCaps.h>
#include <DDrawMgr/DynamicMgr.h>
#include <DDrawMgr/Logic.h>
#include <DDrawMgr/LogicMgr.h>
#include <DDrawMgr/LogicMgrFindInline.h>
#include <Enums.h>
#include <Globals.h>
#include <Gruntz/AniAdvanceCursor.h>
#include <Gruntz/FrameClock.h>
#include <Gruntz/GameLevel.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/ObList.h>
#include <Gruntz/ResolveNode.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/SoundState.h>
#include <Gruntz/Sprite.h>
#include <Gruntz/UserLogic.h>
#include <Gruntz/WwdGameObject.h>
#include <Io/FileMem.h>
#include <Utils/MapTyped.h>
#include <Wap32/CoordUnset.h>
#include <Wap32/WapObj.h>
#include <Wwd/LogicRecordEvent.h>
#include <Wwd/WwdFile.h>
#include <Wwd/WwdGameObjectFamily.h>
#include <Wwd/WwdGameObjectFamilyInline.h>
#include <Wwd/WwdObjMgr.h>
#include <Wwd/WwdObjMgrInline.h>
#include <Wwd/WwdObjMgrMacros.h>

#include <new>

DATA(0x002bf3bc)
u32 g_engineFrameDelta = 0;
DATA(0x002bf3c0)
u32 g_engineTimeMs = 0;

RVA(0x001591e0, 0x5)
void CDynamicMgr::Unload() {
    DestroyChildren();
}

RVA(0x001591f0, 0x54)
void CDynamicMgr::DestroyChildren() {
    CGameLevel* level = GetWorld()->GetLevel();
    if (level != NULL) {
        CLevelPlane* plane = level->m_mainPlane;
        if (plane != NULL) {
            plane->Prune();
        }
    }
    POSITION pos = m_list.GetHeadPosition();
    while (pos != NULL) {
        CDynamic* obj = NextChild(pos);
        if (obj != NULL) {
            delete obj;
        }
    }
    m_list.RemoveAll();
    m_activeGameObjectsById.RemoveAll();
    m_registeredGameObjectsById.RemoveAll();
}

RVA(0x00159250, 0x185)
CDotObject* CDynamicMgr::CreateDotObject(
    int id,
    int x,
    int y,
    int sortKey,
    CLogic* logicTemplate,
    int dotColor,
    int objectFlags
) {
    CDotObject* result = new CDotObject(GetWorld(), id, objectFlags);
    if (!result->SetupDot(x, y, sortKey, logicTemplate, dotColor)) {
        delete result;
        return NULL;
    }
    InsertSorted(result, true);
    if (objectFlags & IDX(WWD_GAME_OBJECT_FLAG_DISPATCH_ON_CREATE)) {
        result->GetLogicRecord()->Dispatch(result);
    }
    return result;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x001593e0, 0x53)
CDotObject* CDynamicMgr::CreateNamedDotObject(
    int id,
    int x,
    int y,
    int sortKey,
    const char* name,
    int dotColor,
    int objectFlags
) {
    return CreateDotObject(
        id,
        x,
        y,
        sortKey,
        GetWorld()->GetLogicRegistry()->FindTemplate(name),
        dotColor,
        objectFlags
    );
}

RVA(0x00159440, 0x170)
CDeferredObject*
CDynamicMgr::CreateDeferredObject(int id, int sortKey, CLogic* logicTemplate, int objectFlags) {
    CDeferredObject* result = new CDeferredObject(GetWorld(), id, objectFlags);
    if (!result->SetupDeferred(sortKey, logicTemplate)) {
        delete result;
        return NULL;
    }
    InsertSorted(result, true);
    if (objectFlags & IDX(WWD_GAME_OBJECT_FLAG_DISPATCH_ON_CREATE)) {
        result->GetLogicRecord()->Dispatch(result);
    }
    return result;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x001595b0, 0x44)
CDeferredObject*
CDynamicMgr::CreateNamedDeferredObject(int id, int sortKey, const char* name, int objectFlags) {
    return CreateDeferredObject(
        id,
        sortKey,
        GetWorld()->GetLogicRegistry()->FindTemplate(name),
        objectFlags
    );
}

RVA(0x00159600, 0x1ab)
CSprite* CDynamicMgr::CreateSpriteObject(
    i32 id,
    i32 x,
    i32 y,
    i32 sortKey,
    CLogic* logicTemplate,
    i32 objectFlags
) {
    CSprite* result = new CSprite(GetWorld(), id, objectFlags);
    if (!result->Setup(x, y, sortKey, logicTemplate)) {
        delete result;
        return NULL;
    }
    InsertSorted(result, true);
    if (objectFlags & IDX(WWD_GAME_OBJECT_FLAG_DISPATCH_ON_CREATE)) {
        result->GetLogicRecord()->Dispatch(result);
    }
    return result;
}

RVA(0x001597b0, 0x57)
CSprite*
CDynamicMgr::CreateSprite(i32 id, i32 x, i32 y, i32 sortKey, const char* name, i32 objectFlags) {
    CLogic* logicTemplate = GetWorld()->GetLogicRegistry()->FindTemplate(name);
    if (!logicTemplate) {
        return NULL;
    }

    return CreateSpriteObject(id, x, y, sortKey, logicTemplate, objectFlags);
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00159810, 0x1b)
b32 CDynamicMgr::AddObject(CDynamic* obj) {
    if (obj == NULL) {
        return false;
    }
    InsertSorted(obj, true);
    return true;
}

RVA(0x00159830, 0x92)
b32 CDynamicMgr::AddNamedSprite(
    CSprite* obj,
    i32 x,
    i32 y,
    i32 sortKey,
    const char* name,
    i32 objectFlags
) {
    if (obj == NULL) {
        return false;
    }
    CLogic* logicTemplate = GetWorld()->GetLogicRegistry()->FindTemplate(name);
    if (logicTemplate == NULL) {
        return false;
    }
    obj->m_flags = objectFlags;
    if (obj->Setup(x, y, sortKey, logicTemplate) == false) {
        return false;
    }

    InsertSorted(obj, true);
    if (objectFlags & IDX(WWD_GAME_OBJECT_FLAG_DISPATCH_ON_CREATE)) {
        CLogic* record = obj->GetLogicRecord();
        record->Dispatch(obj);
    }
    return true;
}

RVA(0x001598d0, 0x13d)
CContainerObject* CDynamicMgr::CreateContainerObject(
    int id,
    int x,
    int y,
    int sortKey,
    CLogic* logicTemplate,
    int objectFlags
) {
    CContainerObject* result = new CContainerObject(GetWorld(), id, objectFlags);
    if (!result->Setup(x, y, sortKey, logicTemplate)) {
        delete result;
        return NULL;
    }
    InsertSorted(result, true);
    if (objectFlags & IDX(WWD_GAME_OBJECT_FLAG_DISPATCH_ON_CREATE)) {
        result->GetLogicRecord()->Dispatch(result);
    }
    return result;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00159a10, 0x57)
CContainerObject* CDynamicMgr::CreateNamedContainerObject(
    int id,
    int x,
    int y,
    int sortKey,
    const char* name,
    int objectFlags
) {
    CLogic* logicTemplate = GetWorld()->GetLogicRegistry()->FindTemplate(name);
    if (logicTemplate == NULL) {
        return NULL;
    }
    return CreateContainerObject(id, x, y, sortKey, logicTemplate, objectFlags);
}

RVA(0x00159a70, 0x200)
void CDynamicMgr::UpdateObjects(b32 advanceClock) {
    RVA_DYNINIT(0x00159c80, 0xa, s_killQueue)
    DATA(0x002bf3a8)
    static CObArray s_killQueue;
    RVA_DYNINIT(0x00159c70, 0xa, s_sortQueue)
    DATA(0x002bf390)
    static CObArray s_sortQueue;
    s_killQueue.RemoveAll();
    s_sortQueue.RemoveAll();

    if (advanceClock) {
        u32 now = timeGetTime();
        u32 delta = now - g_engineTimeMs;
        g_engineFrameDelta = delta;
        g_engineTimeMs = now;
    }

    POSITION pos = m_list.GetHeadPosition();
    while (pos != NULL) {
        CDynamic* obj = NextChild(pos);
        CLogic* record = obj->GetLogicRecord();
        record->Update(obj, g_engineFrameDelta);
        if (obj->HasFlags(WWD_GAME_OBJECT_FLAG_PENDING_DELETE)) {
            s_killQueue.Add(obj);
        } else if (obj->HasFlags(WWD_GAME_OBJECT_FLAG_SORT_PENDING)) {
            s_sortQueue.Add(obj);
        }
    }

    i32 i;
    for (i = 0; i < s_killQueue.GetSize(); i++) {
        CDynamic* obj = static_cast<CDynamic*>(s_killQueue.GetAt(i));
        if (obj->HasFlags(WWD_GAME_OBJECT_FLAG_DISPATCH_OBJECT_REMOVED)) {
            CLogic* record = obj->GetLogicRecord();
            record->SetLogicEvent(ACT_OBJECT_REMOVED);
            record->Dispatch(obj);
        }
        RemoveAndDelete(obj);
    }

    for (i = 0; i < s_sortQueue.GetSize(); i++) {
        CDynamic* obj = static_cast<CDynamic*>(s_sortQueue.GetAt(i));
        ReinsertSorted(obj);
    }
}

RVA(0x00159c90, 0x23)
void CDynamicMgr::RenderChildren(CVirtPage* target) {
    POSITION pos = m_list.GetHeadPosition();
    while (pos != NULL) {
        CDynamic* obj = NextChild(pos);
        obj->Render(target);
    }
}

RVA(0x00159cc0, 0x2a)
void CDynamicMgr::BltDirtyChildren(CVirtPage* dst, CVirtPage* src) {
    POSITION pos = m_list.GetHeadPosition();
    while (pos != NULL) {
        CDynamic* obj = NextChild(pos);
        obj->BltDirty(dst, src);
    }
}

RVA(0x00159cf0, 0x42)
void CDynamicMgr::BltDirtyChildrenEx(CRenderSurface* dst, CVirtPage* src, CVirtPage* restoreSrc) {
    POSITION pos = m_list.GetHeadPosition();
    while (pos != NULL) {
        CDynamic* obj = NextChild(pos);
        obj->BltDirtyEx(dst, src, restoreSrc);
    }
    BltDirtyChildren(src, restoreSrc);
}

RVA(0x00159d40, 0x42)
void CDynamicMgr::BltDirtyChildRegions(CVirtPage* dst, CVirtPage* src, CVirtPage* restoreSrc) {
    POSITION pos = m_list.GetHeadPosition();
    while (pos != NULL) {
        CDynamic* obj = NextChild(pos);
        obj->BltDirtyRegions(dst, src, restoreSrc);
    }
    BltDirtyChildren(src, restoreSrc);
}

RVA(0x00159d90, 0x1c)
void CDynamicMgr::InvalidateLastDirtyRects() {
    POSITION pos = m_list.GetHeadPosition();
    while (pos != NULL) {
        CDynamic* obj = NextChild(pos);
        obj->m_lastDirty.Invalidate();
    }
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00159db0, 0x5e)
void CDynamicMgr::RemoveAndDelete(CDynamic* obj) {
    if (obj->HasFlags(WWD_GAME_OBJECT_FLAG_UNREGISTERED)) {
        delete obj;
        return;
    }
    m_list.RemoveAt(obj->m_listPos);
    m_registeredGameObjectsById.RemoveKey(WwdKey(obj));
    m_activeGameObjectsById.RemoveKey(WwdKey(obj));
    delete obj;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00159e10, 0x2e)
void CDynamicMgr::ReinsertSorted(CDynamic* obj) {
    obj->ClearFlags(IDX(WWD_GAME_OBJECT_FLAG_SORT_PENDING));
    m_list.RemoveAt(obj->m_listPos);
    InsertSorted(obj, false);
}

RVA(0x00159e40, 0xaa)
void CDynamicMgr::InsertSorted(CDynamic* obj, b32 addToMaps) {
    if (obj->HasFlags(WWD_GAME_OBJECT_FLAG_UNREGISTERED)) {
        obj->m_listPos = NULL;
        return;
    }
    if (addToMaps) {
        m_activeGameObjectsById[WwdKey(obj)] = obj;
        REGISTER_CHILD_OBJECT_ID(obj);
    }
    POSITION pos = m_list.GetHeadPosition();
    i32 key = obj->GetSortKey();
    while (pos != NULL) {
        POSITION cur = pos;
        CDynamic* data = NextChild(pos);
        if (data->GetSortKey() > key && !data->HasFlags(WWD_GAME_OBJECT_FLAG_SORT_PENDING)) {
            obj->m_listPos = m_list.InsertBefore(cur, obj);
            return;
        }
    }
    obj->m_listPos = m_list.AddTail(obj);
}

RVA(0x00159ef0, 0x5)
void CDynamicMgr::ClearChildren() {
    DestroyChildren();
}

// @early-stop
inline void CDynamicMgr::CollideObjects(CDynamic* first, CDynamic* second) {
    if (second->HasFlags(WWD_GAME_OBJECT_FLAG_NO_HIT)) {
        return;
    }
    if (second->HasFlags(WWD_GAME_OBJECT_FLAG_WORLD_SPACE)
        != first->HasFlags(WWD_GAME_OBJECT_FLAG_WORLD_SPACE)) {
        return;
    }
    if (!first->HasFlags(WWD_GAME_OBJECT_FLAG_SAFE)
        && !second->HasFlags(WWD_GAME_OBJECT_FLAG_DISABLE_ATTACKS)) {
        i32 hit = first->HitBits(second);
        i32 attack = second->AttackBits(first);
        if ((hit || attack) && BoxesOverlap(first, second)) {
            if (attack) {
                second->NotifyAttack(first);
            }
            if (hit) {
                first->NotifyHit(second);
            }
        }
    }
    if (!second->HasFlags(WWD_GAME_OBJECT_FLAG_SAFE)
        && !first->HasFlags(WWD_GAME_OBJECT_FLAG_DISABLE_ATTACKS)) {
        i32 hit = second->HitBits(first);
        i32 attack = first->AttackBits(second);
        if ((hit || attack) && BoxesOverlap(second, first)) {
            if (attack) {
                first->NotifyAttack(second);
            }
            if (hit) {
                second->NotifyHit(first);
            }
        }
    }
}

RVA(0x00159f00, 0x22e)
void CDynamicMgr::CollideBroadcast() {
    POSITION pos = m_list.GetHeadPosition();
    while (pos != NULL) {
        CDynamic* first = NextChild(pos);
        if (first->HasFlags(WWD_GAME_OBJECT_FLAG_NO_HIT)) {
            continue;
        }
        POSITION next = pos;
        while (next != NULL) {
            CollideObjects(first, NextChild(next));
        }
    }
}

RVA(0x0015a130, 0xdc)
inline b32 CDynamicMgr::BoxesOverlap(CDynamic* areaObj, CDynamic* switchObj) {
    if (!switchObj->HasAttackBounds()) {
        return false;
    }
    if (!areaObj->HasHitBounds()) {
        return false;
    }

    RECT ra, rb;
    PLACE_OBJECT_RECT(ra, areaObj, m_area);
    PLACE_OBJECT_RECT(rb, switchObj, m_switchRect);
    return RectsOverlap(&ra, &rb);
}

// @early-stop
// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0015a210, 0x432)
void CDynamicMgr::DrawObjectDebugGeometry() {
    if (m_flags & IDX(DDRAW_CHILD_GROUP_FLAG_DEBUG_HIT_RECT)) {
        POSITION pos = m_list.GetHeadPosition();
        CLevelPlane* view = GetWorld()->GetLevel()->m_mainPlane;
        CVirtPage* drawHost = GetWorld()->GetDisplayBuffers()->GetBackBuffer();
        while (pos != NULL) {
            CDynamic* obj = NextChild(pos);
            if (obj->HasHitBounds()) {
                DrawObjectDebugRect(obj, obj->m_area, view, drawHost);
            }
        }
    }
    if (m_flags & IDX(DDRAW_CHILD_GROUP_FLAG_DEBUG_ATTACK_RECT)) {
        POSITION pos = m_list.GetHeadPosition();
        CLevelPlane* view = GetWorld()->GetLevel()->m_mainPlane;
        CVirtPage* drawHost = GetWorld()->GetDisplayBuffers()->GetBackBuffer();
        while (pos != NULL) {
            CDynamic* obj = NextChild(pos);
            if (obj->HasAttackBounds()) {
                DrawObjectDebugRect(obj, obj->m_switchRect, view, drawHost);
            }
        }
    }
    if (m_flags & IDX(DDRAW_CHILD_GROUP_FLAG_DEBUG_MOVE_RECT)) {
        POSITION pos = m_list.GetHeadPosition();
        CLevelPlane* view = GetWorld()->GetLevel()->m_mainPlane;
        CVirtPage* drawHost = GetWorld()->GetDisplayBuffers()->GetBackBuffer();
        while (pos != NULL) {
            CDynamic* obj = NextChild(pos);
            if (obj->HasMovementBounds()) {
                DrawObjectDebugRect(obj, obj->m_extent, view, drawHost);
            }
        }
    }
    if (m_flags & IDX(DDRAW_CHILD_GROUP_FLAG_DEBUG_ORIGIN)) {
        POSITION pos = m_list.GetHeadPosition();
        CLevelPlane* view = GetWorld()->GetLevel()->m_mainPlane;
        CVirtPage* drawHost = GetWorld()->GetDisplayBuffers()->GetBackBuffer();
        while (pos != NULL) {
            CDynamic* obj = NextChild(pos);
            i32 x = obj->m_screenX;
            if (x != COORD_UNSET) {

                WwdPlaneFlags fl = static_cast<WwdPlaneFlags>(view->m_flags);
                i32 y = obj->m_screenY;
                if (HAS(fl, WWD_PLANE_FLAG_X_WRAPPING)) {
                    i32 w = view->GetPlanePixelWidth();
                    if (x < 0) {
                        x = x + w;
                    } else if (x >= w) {
                        x = x - w;
                    }
                    i32 farEdge = view->GetPlaneViewRect()->right;
                    if (farEdge >= w && x < view->GetPlaneViewRect()->left && x <= farEdge - w) {
                        x = x + w;
                    }
                }
                if (HAS(fl, WWD_PLANE_FLAG_Y_WRAPPING)) {
                    i32 h = view->GetPlanePixelHeight();
                    if (y < 0) {
                        y = y + h;
                    } else if (y >= h) {
                        y = y - h;
                    }
                    i32 farEdge = view->GetPlaneViewRect()->bottom;
                    if (farEdge >= h && y < view->GetPlaneViewRect()->top && y <= farEdge - h) {
                        y = y + h;
                    }
                }
                drawHost->DrawCross(
                    view->m_viewportRect.left - view->GetPlaneViewRect()->left + x,
                    view->m_viewportRect.top - view->GetPlaneViewRect()->top + y
                );
            }
        }
    }
    if (m_flags & IDX(DDRAW_CHILD_GROUP_FLAG_DEBUG_SURFACE_MEMORY)) {
        POSITION pos = m_list.GetHeadPosition();
        CVirtPage* drawHost = GetWorld()->GetDisplayBuffers()->GetBackBuffer();
        CLevelPlane* view = GetWorld()->GetLevel()->m_mainPlane;
        while (pos != NULL) {
            CDynamic* obj = NextChild(pos);
            if (obj->m_screenX == COORD_UNSET) {
                continue;
            }
            if (obj->GetType() != CLASSID_WWD_SPRITE_OBJECT) {
                continue;
            }
            CImage* fr = static_cast<CSprite*>(obj)->GetFrameImage();
            if (fr == NULL) {
                continue;
            }
            i32 x = obj->m_screenX;
            i32 y = obj->m_screenY;
            RECT box;
            SetRect(&box, x - 0x20, y + 8, x + 0x20, y + 0x20);
            RECT rc = box;
            view->WorldToViewport(&rc.left, &rc.top);
            view->WorldToViewport(&rc.right, &rc.bottom);
            if (fr->GetShadeBlitter() != NULL) {
                drawHost->DrawLabel(&rc, "RLE");
            } else if (fr->m_surface != NULL
                       && SurfaceCaps(fr->m_surface, DDSCAPS_VIDEOMEMORY) != 0) {
                drawHost->DrawLabel(&rc, "VID");
            } else if (fr->m_surface != NULL
                       && SurfaceCaps(fr->m_surface, DDSCAPS_SYSTEMMEMORY) != 0) {
                drawHost->DrawLabel(&rc, "SYS");
            } else {
                drawHost->DrawLabel(&rc, "???");
            }
        }
    }
}

// @early-stop
// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0015a650, 0x12c)
void CDynamicMgr::DrawObjectSortKeys() {
    i32 w, h;
    if (!(m_flags & IDX(DDRAW_CHILD_GROUP_FLAG_DEBUG_SORT_KEY))) {
        return;
    }
    POSITION pos = m_list.GetHeadPosition();
    CLevelPlane* view = GetWorld()->GetLevel()->m_mainPlane;
    CVirtPage* drawHost = GetWorld()->GetDisplayBuffers()->GetBackBuffer();
    while (pos != NULL) {
        CDynamic* obj = NextChild(pos);
        i32 oy = obj->m_screenY;
        i32 ox = obj->m_screenX;
        RECT box;
        SetRect(&box, ox - 0x20, oy - 8, ox + 0x20, oy + 8);
        RECT rc;
        i32 wl = box.left;
        i32 wt = box.top;
        rc.right = box.right;
        rc.bottom = box.bottom;
        WwdPlaneFlags fl = static_cast<WwdPlaneFlags>(view->m_flags);
        if (HAS(fl, WWD_PLANE_FLAG_X_WRAPPING)) {
            w = view->GetPlanePixelWidth();
            if (box.left < 0) {
                wl = box.left + w;
            } else if (box.left >= w) {
                wl = box.left - w;
            }
            i32 farEdge = view->GetPlaneViewRect()->right;
            if (farEdge >= w && wl < view->GetPlaneViewRect()->left && wl <= farEdge - w) {
                wl += w;
            }
        }
        if (HAS(fl, WWD_PLANE_FLAG_Y_WRAPPING)) {
            h = view->GetPlanePixelHeight();
            if (box.top < 0) {
                wt = box.top + h;
            } else if (box.top >= h) {
                wt = box.top - h;
            }
            i32 farEdge = view->GetPlaneViewRect()->bottom;
            if (farEdge >= h && wt < view->GetPlaneViewRect()->top && wt <= farEdge - h) {
                wt += h;
            }
        }
        rc.left = wl - view->GetPlaneViewRect()->left + view->m_viewportRect.left;
        rc.top = wt - view->GetPlaneViewRect()->top + view->m_viewportRect.top;

        view->WorldToViewport(&rc.right, &rc.bottom);
        drawHost->DrawCount(&rc, obj->GetSortKey());
    }
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0015a780, 0x70)
b32 CDynamicMgr::CheckSortOrder() {
    POSITION pos = m_list.GetHeadPosition();
    CDynamic* anchor = NextChild(pos);
    if (anchor != NULL) {
        while (pos != NULL && anchor != NULL
               && anchor->HasFlags(WWD_GAME_OBJECT_FLAG_SORT_PENDING)) {
            anchor = NextChild(pos);
        }
        if (anchor != NULL) {
            i32 key = anchor->GetSortKey();
            while (pos != NULL) {
                CDynamic* obj = NextChild(pos);
                if (!obj->HasFlags(WWD_GAME_OBJECT_FLAG_SORT_PENDING)) {
                    i32 curKey = obj->GetSortKey();
                    if (key > curKey) {
                        anchor->GetType();
                        obj->GetType();
                    } else {
                        key = curKey;
                        anchor = obj;
                    }
                }
            }
        }
    }
    return true;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0015a7f0, 0x20)
CDynamic* CDynamicMgr::FindById(i32 id) {
    POSITION pos = m_list.GetHeadPosition();
    while (pos != NULL) {
        CDynamic* obj = NextChild(pos);
        if (obj->m_id == id) {
            return obj;
        }
    }
    return NULL;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0015a810, 0x42)
CDynamic* CDynamicMgr::FindSpriteById(i32 id) {
    POSITION pos = m_list.GetHeadPosition();
    while (pos != NULL) {
        CDynamic* obj = NextChild(pos);
        if (obj->GetType() == CLASSID_WWD_SPRITE_OBJECT && obj->m_id == id) {
            return obj;
        }
    }
    return NULL;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0015a860, 0x57)
CDynamic* CDynamicMgr::FindByLogicRecord(i32 id, CLogic* logicRecord) {
    POSITION pos = m_list.GetHeadPosition();
    while (pos != NULL) {
        CDynamic* obj = NextChild(pos);
        if (obj->GetType() == CLASSID_WWD_SPRITE_OBJECT && obj->m_id == id) {
            CLogic* record = obj->GetLogicRecord();
            if (record->GetDispatch() == logicRecord->GetDispatch()) {
                return obj;
            }
        }
    }
    return NULL;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0015a8c0, 0x7d)
CDynamic* CDynamicMgr::Find(i32 id, const char* key) {
    CLogic* logicTemplate = GetWorld()->GetLogicRegistry()->FindTemplate(key);
    POSITION pos = m_list.GetHeadPosition();
    while (pos != NULL) {
        CDynamic* obj = NextChild(pos);
        if (obj->GetType() == CLASSID_WWD_SPRITE_OBJECT && obj->m_id == id
            && obj->GetLogicRecord()->GetDispatch() == logicTemplate->GetDispatch()) {
            return obj;
        }
    }
    return NULL;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0015a940, 0x52)
CDynamic* CDynamicMgr::FindByIdAndObjectType(i32 id, GZ_ENUM_PARAM(WwdObjectType, u32) objectType) {
    POSITION pos = m_list.GetHeadPosition();
    while (pos != NULL) {
        CDynamic* obj = NextChild(pos);

        if (obj->GetType() == CLASSID_WWD_SPRITE_OBJECT && obj->m_id == id
            && obj->m_objectType == objectType) {
            return obj;
        }
    }
    return NULL;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0015a9a0, 0x23)
CDynamic* CDynamicMgr::FindByObjectId(i32 objectId) {
    POSITION pos = m_list.GetHeadPosition();
    while (pos != NULL) {
        CDynamic* obj = NextChild(pos);
        if (obj->GetObjectId() == objectId) {
            return obj;
        }
    }
    return NULL;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0015a9d0, 0x45)
CDynamic* CDynamicMgr::FindSpriteByObjectId(i32 objectId) {
    POSITION pos = m_list.GetHeadPosition();
    while (pos != NULL) {
        CDynamic* obj = NextChild(pos);
        if (obj->GetType() == CLASSID_WWD_SPRITE_OBJECT && obj->GetObjectId() == objectId) {
            return obj;
        }
    }
    return NULL;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0015aa20, 0x3c)
b32 CDynamicMgr::IsIdUnique(i32 id) {
    CDynamic* found = NULL;
    POSITION pos = m_list.GetHeadPosition();
    while (pos != NULL) {
        CDynamic* obj = NextChild(pos);
        if (obj->m_id == id) {
            if (found != NULL) {
                return false;
            }
            found = obj;
        }
    }
    return true;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0015aa60, 0x23)
i32 CDynamicMgr::CountById(i32 id) {
    i32 count = 0;
    POSITION pos = m_list.GetHeadPosition();
    while (pos != NULL) {
        CDynamic* obj = NextChild(pos);
        if (obj->m_id == id) {
            ++count;
        }
    }
    return count;
}

RVA(0x0015aa90, 0x5d)
void CDynamicMgr::PruneList() {
    POSITION pos = m_list.GetHeadPosition();
    while (pos != NULL) {
        POSITION cur = pos;
        CDynamic* obj = NextChild(pos);
        if (obj != NULL && !(obj->m_flags & IDX(WWD_GAME_OBJECT_FLAG_PRESERVE_ON_PRUNE))) {
            UnregisterObjectAt(cur, obj);
            delete obj;
        }
    }
}

// @early-stop
// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0015aaf0, 0x35)
i32 CDynamicMgr::ComputeChecksum() {
    i32 i = 0;
    i32 sum = 0;
    POSITION pos = m_list.GetHeadPosition();
    while (pos != NULL) {
        CDynamic* obj = NextChild(pos);
        sum += i * (obj->m_screenX + obj->GetSortKey() + obj->m_screenY + obj->m_id);
        ++i;
    }
    return sum;
}

RVA(0x0015ab30, 0x38)
void CDynamicMgr::UnregisterObjectAt(POSITION pos, CDynamic* obj) {
    REMOVE_ACTIVE_OBJECT_AT(pos, obj);
    m_registeredGameObjectsById.RemoveKey(WwdKey(obj));
}

RVA(0x0015ab70, 0x27)
void CDynamicMgr::DeactivateObjectAt(POSITION pos, CDynamic* obj) {
    REMOVE_ACTIVE_OBJECT_AT(pos, obj);
}

RVA(0x0015aba0, 0x1a)
void CDynamicMgr::RegisterObjectId(CDynamic* obj) {
    REGISTER_CHILD_OBJECT_ID(obj);
}

RVA(0x0015abc0, 0x5e)
i32 CDynamicMgr::CountSerializableObjects() {
    i32 objectCount = 0;
    POSITION pos = m_registeredGameObjectsById.GetStartPosition();
    while (pos != NULL) {
        void* key = NULL;
        CDynamic* object = NULL;
        MapGetNext(m_registeredGameObjectsById, pos, key, object);
        if (object != NULL && !object->HasFlags(WWD_GAME_OBJECT_FLAG_SKIP_SERIALIZATION)) {
            ++objectCount;
        }
    }
    return objectCount;
}

RVA(0x0015ac20, 0x81)
b32 CDynamicMgr::DispatchSerializationToObjects(CArchiver* ar, SerialMode mode, u32 flags) {
    if (ar == NULL) {
        return false;
    }
    POSITION pos = m_registeredGameObjectsById.GetStartPosition();
    while (pos != NULL) {
        void* key = NULL;
        CDynamic* object = NULL;
        MapGetNext(m_registeredGameObjectsById, pos, key, object);
        if (object != NULL && !object->HasFlags(WWD_GAME_OBJECT_FLAG_SKIP_SERIALIZATION)) {
            object->Archive(
                ar,
                mode,
                flags,
                reinterpret_cast<long>(object)
            ); // proven: the payload of Archive is a long
        }
    }
    return true;
}

RVA(0x0015acb0, 0x76)
b32 CDynamicMgr::WriteObjectSnapshots(CArchiver* ar, u32 flags) {
    if (ar == NULL) {
        return false;
    }
    POSITION pos = m_registeredGameObjectsById.GetStartPosition();
    while (pos != NULL) {
        void* key = NULL;
        CDynamic* object = NULL;
        MapGetNext(m_registeredGameObjectsById, pos, key, object);
        if (object != NULL && !object->HasFlags(WWD_GAME_OBJECT_FLAG_SKIP_SERIALIZATION)) {

            object->WriteSnapshot(ar, flags);
        }
    }
    return true;
}

RVA(0x0015ad30, 0x2ec)
b32 CDynamicMgr::LoadObjects(CArchiver* ar, u32 count, u32 flags) {
    i32 savedCounter = 0;
    CUserLogic* userLogic = NULL;
    if (ar == NULL) {
        return false;
    }
    for (u32 i = 0; i < count; i++) {
        WwdSnapshot desc;
        ar->Read(&desc, sizeof(desc));

        CDynamic* object = NULL;
        if (LookupObjectById(m_registeredGameObjectsById, desc.m_objectId) != NULL) {
            return false;
        }

        savedCounter = g_wwdObjIdCounter;
        g_wwdObjIdCounter = desc.m_objectId;

        switch (desc.m_classId) {
            case CLASSID_WWD_DEFERRED_OBJECT:
                object =
                    CreateNamedDeferredObject(desc.m_id, desc.m_sortKey, desc.m_logicTypeName, 0);
                break;
            case CLASSID_WWD_SPRITE_OBJECT:
                object = CreateSprite(
                    desc.m_id,
                    desc.m_screenX,
                    desc.m_screenY,
                    desc.m_sortKey,
                    desc.m_logicTypeName,
                    0
                );
                break;
            case CLASSID_WWD_CONTAINER_OBJECT:
                object = CreateNamedContainerObject(
                    desc.m_id,
                    desc.m_screenX,
                    desc.m_screenY,
                    desc.m_sortKey,
                    desc.m_logicTypeName,
                    0
                );
                break;
            case CLASSID_CALLBACKOBJ: {
                CSprite* sprite = NULL;
                if (!GetWorld()->DispatchSerializationCallback(
                        ar,
                        SERIAL_CREATE_BY_SERIAL_ID,
                        static_cast<LogicTypeId>(desc.m_serialTypeId),
                        static_cast<void*>(&sprite)
                    )) {
                    return false;
                }
                if (sprite == NULL) {
                    return false;
                }
                sprite->m_id = desc.m_id;

                if (!AddNamedSprite(
                        sprite,
                        desc.m_screenX,
                        desc.m_screenY,
                        desc.m_sortKey,
                        desc.m_logicTypeName,
                        0
                    )) {
                    return false;
                }
                object = sprite;
                break;
            }
            default:
                break;
        }

        g_wwdObjIdCounter = savedCounter;
        if (object == NULL) {
            return false;
        }
        if (object->GetLogicRecord() == NULL) {
            return false;
        }
        if (desc.m_logicTypeId != LOGIC_UNSET) {
            userLogic = NULL;
            if (!GetWorld()->DispatchSerializationCallback(
                    ar,
                    SERIAL_CREATE,
                    desc.m_logicTypeId,
                    static_cast<void*>(&userLogic)
                )) {
                return false;
            }
            if (userLogic == NULL) {
                return false;
            }

            object->GetLogicRecord()->m_userLogic = userLogic;
        }
    }
    return true;
}

RVA(0x0015b020, 0xc0)
b32 CDynamicMgr::SerializeObjects(CArchiver* ar, u32 flags) {
    if (ar == NULL) {
        return false;
    }
    POSITION pos = m_registeredGameObjectsById.GetStartPosition();
    while (pos != NULL) {
        void* key = NULL;
        CDynamic* object = NULL;
        MapGetNext(m_registeredGameObjectsById, pos, key, object);
        if (object != NULL && !object->HasFlags(WWD_GAME_OBJECT_FLAG_SKIP_SERIALIZATION)) {
            i32 objectId = object->GetObjectId();
            ar->Write(&objectId, sizeof(objectId));
            if (object->Archive(ar, SERIAL_SAVE, flags, reinterpret_cast<long>(object))
                == 0) { // proven: a long payload
                return false;
            }
        }
    }
    return true;
}

RVA(0x0015b0e0, 0xec)
b32 CDynamicMgr::DeserializeObjects(CArchiver* ar, u32 count, u32 flags) {
    if (ar == NULL) {
        return false;
    }
    for (u32 i = 0; i < count; i++) {
        i32 objectId = 0;
        ar->Read(&objectId, sizeof(objectId));
        if (objectId == 0) {
            return false;
        }
        CDynamic* obj = LookupObjectById(m_registeredGameObjectsById, objectId);
        if (obj == NULL) {
            return false;
        }
        if (obj->GetLogicRecord() == NULL) {
            return false;
        }
        if (flags & 1) {
            TRACE("%s\n", static_cast<LPCTSTR>(CString(obj->m_name)));
        }
        if (obj->Archive(ar, SERIAL_LOAD, flags, reinterpret_cast<long>(obj))
            == 0) { // proven: a long payload
            return false;
        }
    }
    return true;
}

RVA(0x0015b1d0, 0x9b)
i32 CDynamicMgr::PruneOrphans() {
    i32 n = 0;
    POSITION pos = m_registeredGameObjectsById.GetStartPosition();
    while (pos != NULL) {
        void* key = NULL;
        CDynamic* object = NULL;
        MapGetNext(m_registeredGameObjectsById, pos, key, object);
        if (object != NULL) {
            if (LookupActiveObject(m_activeGameObjectsById, WwdKey(object)) == NULL) {
                m_registeredGameObjectsById.RemoveKey(WwdKey(object));
                delete object;
                ++n;
            }
        }
    }
    return n;
}

RVA_COMPGEN(0x0015b4c0, 0x1e, ??_GCDynamic@@UAEPAXI@Z)
RVA_COMPGEN(0x0015b4e0, 0x10, ??1WwdRegion@@QAE@XZ)
RVA_COMPGEN(0x0015b6b0, 0x1e, ??_GCAniAdvanceCursor@@UAEPAXI@Z)
RVA_COMPGEN(0x0015b770, 0x1e, ??_GCSprite@@UAEPAXI@Z)
RVA_COMPGEN(0x0015bab0, 0x1e, ??_GCDeferredObject@@UAEPAXI@Z)
RVA_COMPGEN(0x0015bcf0, 0x1e, ??_GCContainerObject@@UAEPAXI@Z)
RVA_COMPGEN(0x0015c050, 0x1e, ??_GCDotObject@@UAEPAXI@Z)
