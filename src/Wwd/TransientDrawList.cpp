#include <StdAfx.h>

#include <rva.h>

#include <DDrawMgr/DDrawPlacedWorker.h>
#include <DDrawMgr/DDrawSurfacePair.h>
#include <DDrawMgr/DDrawWorkerList.h>
#include <Enums.h>

RVA(0x00163bc0, 0x2c)
void CTransientDrawList::Unload() {
    Clear();
}

RVA(0x00163bf0, 0x6d)
void CTransientDrawList::RenderAndPrune(CVirtPage* backBuffer, CVirtPage* overlay) {
    POSITION pos = m_items.GetHeadPosition();
    while (pos != NULL) {
        POSITION current = pos;
        CTransientDrawItem* child = static_cast<CTransientDrawItem*>(m_items.GetNext(pos));
        child->Render(backBuffer, overlay);
        child->m_renderPassesRemaining--;
        if ((overlay->GetSurface() != NULL
             && !HAS(overlay->m_flags, RENDER_BUFFER_SKIP_TRANSIENT_OVERLAY_DRAW))
            || child->m_renderPassesRemaining <= 0) {
            m_items.RemoveAt(current);
            if (child != NULL) {
                delete child;
            }
        }
    }
}

RVA(0x00163c60, 0x2c)
void CTransientDrawList::Clear() {
    POSITION pos = m_items.GetHeadPosition();
    while (pos != NULL) {
        CTransientDrawItem* child = static_cast<CTransientDrawItem*>(m_items.GetNext(pos));
        if (child != NULL) {
            delete child;
        }
    }
    m_items.RemoveAll();
}
