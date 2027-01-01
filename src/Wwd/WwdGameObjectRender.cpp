#include <StdAfx.h>

#include <rva.h>

#include <DDrawMgr/DDrawSurfaceMgr.h>
#include <DDrawMgr/DDrawSurfacePair.h>
#include <DDrawMgr/DDSurface.h>
#include <DDrawMgr/DrawSubWorkerInline.h>
#include <DDrawMgr/DynamicMgr.h>
#include <DDrawMgr/Logic.h>
#include <DDrawMgr/LogicMgr.h>
#include <DDrawMgr/LogicMgrFindInline.h>
#include <Enums.h>
#include <Gruntz/WwdGameObject.h>
#include <Ints.h>
#include <Wap32/CoordUnset.h>
#include <Wwd/WwdGameObjectFamily.h>
#include <Wwd/WwdGameObjectFamilyInline.h>

#include <ddraw.h>
#include <new>
#include <stdlib.h>
#include <string.h>

RVA(0x001660f0, 0xd1)
void CDotObject::Render(CVirtPage* dst) {
    if (m_clip.left == COORD_UNSET) {
        if (m_screenX < 0 || m_screenY < 0 || m_screenX >= dst->GetWidth()
            || m_screenY >= dst->GetHeight()) {
            m_dirty.Invalidate();
            return;
        }
    } else {
        if (m_screenX < m_clip.left || m_screenY < m_clip.top || m_screenX > m_clip.right
            || m_screenY > m_clip.bottom) {
            m_dirty.Invalidate();
            return;
        }
    }

    dst->GetSurface()->PutPixel(m_screenX, m_screenY, m_dotColor);
    m_dirty.m_position.x = m_screenX;
    m_dirty.m_position.y = m_screenY;
    m_dirty.m_size.cx = 1;
    m_dirty.m_size.cy = 1;
    m_dirty.Validate();
}

RVA(0x001661d0, 0xc2)
void CDotObject::BltDirty(CVirtPage* dst, CVirtPage* src) {

    m_lastDirty = m_dirty;
    if (m_lastDirty.IsValid()) {
        u8 pixel = src->GetSurface()->GetPixel(m_lastDirty.m_position.x, m_lastDirty.m_position.y);
        dst->GetSurface()->PutPixel(m_lastDirty.m_position.x, m_lastDirty.m_position.y, pixel);
        m_dirty.Invalidate();
    }
}

RVA(0x001662a0, 0x1fa)
void CDotObject::BltDirtyEx(CRenderSurface* dst, CVirtPage* src, CVirtPage* restoreSrc) {
    if (m_dirty.IsValid() && m_lastDirty.IsValid()) {
        i32 dx = abs(m_dirty.m_position.x - m_lastDirty.m_position.x) + 1;
        i32 dy = abs(m_dirty.m_position.y - m_lastDirty.m_position.y) + 1;
        if (dx > 0x20 || dy > 0x20) {
            dst->BlitDirtyRect(src, m_dirty.m_position, m_dirty.m_size);
            dst->BlitDirtyRect(src, m_lastDirty.m_position, m_lastDirty.m_size);
        } else {
            i32 left = min(m_dirty.m_position.x, m_lastDirty.m_position.x);
            i32 top = min(m_dirty.m_position.y, m_lastDirty.m_position.y);
            CPoint pos(left, top);
            CSize size(dx, dy);
            dst->BlitDirtyRect(src, pos, size);
        }
    } else if (m_dirty.IsValid()) {
        dst->BlitDirtyRect(src, m_dirty.m_position, m_dirty.m_size);
    } else if (m_lastDirty.IsValid()) {
        dst->BlitDirtyRect(src, m_lastDirty.m_position, m_lastDirty.m_size);
    }
}

RVA(0x001664a0, 0x133)
void CDotObject::BltDirtyRegions(CVirtPage* dst, CVirtPage* src, CVirtPage* restoreSrc) {
    if (m_dirty.IsValid() && m_lastDirty.IsValid()) {
        const POINT& dirtyPos = m_dirty.m_position;
        const POINT& shadowPos = m_lastDirty.m_position;
        i32 dx = abs(m_dirty.m_position.x - m_lastDirty.m_position.x) + 1;
        i32 dy = abs(m_dirty.m_position.y - m_lastDirty.m_position.y) + 1;
        if (dx > 0x20 || dy > 0x20) {
            dst->BlitDirtyRect(src, dirtyPos, m_dirty.m_size);
            dst->BlitDirtyRect(src, shadowPos, m_lastDirty.m_size);
        } else {
            i32 left = min(m_dirty.m_position.x, m_lastDirty.m_position.x);
            i32 top = min(m_dirty.m_position.y, m_lastDirty.m_position.y);
            CPoint pos(left, top);
            CSize size(dx, dy);
            dst->BlitDirtyRect(src, pos, size);
        }
    } else if (m_dirty.IsValid()) {
        dst->BlitDirtyRect(src, m_dirty.m_position, m_dirty.m_size);
    } else if (m_lastDirty.IsValid()) {
        dst->BlitDirtyRect(src, m_lastDirty.m_position, m_lastDirty.m_size);
    }
}

RVA(0x001665e0, 0x55)
b32 CContainerObject::Setup(i32 x, i32 y, i32 sortKey, CLogic* logicTemplate) {
    Clear();
    return CDynamic::Setup(x, y, sortKey, logicTemplate) != false;
}

// @early-stop
RVA(0x00166640, 0x13b)
CSprite* CContainerObject::CreateObject(
    int id,
    int x,
    int y,
    int sortKey,
    CLogic* logicTemplate,
    int objectFlags
) {
    CSprite* result = new CSprite(GetWorld(), id, objectFlags);
    if (result == NULL) {
        return NULL;
    }
    if (!result->Setup(x, y, sortKey, logicTemplate)) {
        delete result;
        return NULL;
    }
    if (!AddChild(result)) {
        delete result;
        return NULL;
    }
    if (result->HasFlags(WWD_GAME_OBJECT_FLAG_DISPATCH_ON_CREATE)) {
        result->GetLogicRecord()->Dispatch(result);
    }
    return result;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00166780, 0x57)
CSprite* CContainerObject::CreateNamed(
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
    return CreateObject(id, x, y, sortKey, logicTemplate, objectFlags);
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x001667e0, 0x2f)
b32 CContainerObject::AddChild(CDynamic* child) {
    if (child == NULL) {
        return false;
    }
    POSITION pos = m_children.AddTail(child);
    if (pos == NULL) {
        return false;
    }
    child->m_listPos = pos;
    return true;
}

RVA(0x00166810, 0x32)
void CContainerObject::Clear() {
    POSITION pos = m_children.GetHeadPosition();
    while (pos != NULL) {
        CObject* child = m_children.GetNext(pos);
        if (child != NULL) {
            delete child;
        }
    }
    m_children.RemoveAll();
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00166850, 0x29)
b32 CContainerObject::RemoveChild(CDynamic* child) {
    if (child == NULL) {
        return false;
    }
    POSITION pos = child->m_listPos;
    if (pos == NULL) {
        return false;
    }
    m_children.RemoveAt(pos);
    return true;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00166880, 0x29)
i32 CContainerObject::DispatchChildLogic() {
    i32 count = 0;
    POSITION pos = m_children.GetHeadPosition();
    while (pos != NULL) {
        CDynamic* o = static_cast<CDynamic*>(m_children.GetNext(pos));
        o->GetLogicRecord()->Dispatch(o);
        count++;
    }
    return count;
}

RVA(0x001668b0, 0x26)
void CContainerObject::Render(CVirtPage* ctx) {
    POSITION pos = m_children.GetHeadPosition();
    while (pos != NULL) {
        static_cast<CDynamic*>(m_children.GetNext(pos))->Render(ctx);
    }
}

RVA(0x001668e0, 0x2d)
void CContainerObject::BltDirty(CVirtPage* dst, CVirtPage* src) {
    POSITION pos = m_children.GetHeadPosition();
    while (pos != NULL) {
        static_cast<CDynamic*>(m_children.GetNext(pos))->BltDirty(dst, src);
    }
}

RVA(0x00166910, 0x34)
void CContainerObject::BltDirtyEx(CRenderSurface* dst, CVirtPage* src, CVirtPage* restoreSrc) {
    POSITION pos = m_children.GetHeadPosition();
    while (pos != NULL) {
        static_cast<CDynamic*>(m_children.GetNext(pos))->BltDirtyEx(dst, src, restoreSrc);
    }
}

RVA(0x00166950, 0x34)
void CContainerObject::BltDirtyRegions(CVirtPage* dst, CVirtPage* src, CVirtPage* restoreSrc) {
    POSITION pos = m_children.GetHeadPosition();
    while (pos != NULL) {
        static_cast<CDynamic*>(m_children.GetNext(pos))->BltDirtyRegions(dst, src, restoreSrc);
    }
}
