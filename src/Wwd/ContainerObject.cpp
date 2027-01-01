#include <StdAfx.h>

#include <rva.h>

#include <DDrawMgr/DynamicMgr.h>
#include <DDrawMgr/Logic.h>
#include <DDrawMgr/LogicMgrFindInline.h>
#include <Ints.h>
#include <Wap/Dynamic.h>
#include <Wap/DynamicInline.h>
#include <Wap/Wap.h>
#include <Wwd/VirtPage.h>

#include <ddraw.h>
#include <new>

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
