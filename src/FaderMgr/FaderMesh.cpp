#include <FaderMgr/StdAfx.h>

#include <rva.h>

#include <FaderMgr/FaderSubtypes.h>
#include <Lith/BDefs.h>

#include <math.h>

RVA(0x0017e940, 0x27)
CFaderMesh::CFaderMesh() {}

RVA_COMPGEN(0x0017e970, 0x1e, ??_GCFaderMesh@@UAEPAXI@Z)
RVA(0x0017e990, 0x6b)
CFaderMesh::~CFaderMesh() {}

RVA(0x0017ea00, 0x4fc)
b32 CFaderMesh::Init(CFaderInit* pInit) {
    CFaderMeshInit* init = static_cast<CFaderMeshInit*>(pInit);

    SelectTarget(m_targetSurface, init->m_targetSurface);
    SelectSource(m_sourceSurface, init->m_sourceSurface);
    if (init->m_flipTarget == NULL) {
        return false;
    }
    m_backgroundSurface = init->m_backgroundSurface;
    m_flipTarget = init->m_flipTarget;
    m_unusedOption = init->m_unusedOption;
    m_disperse = init->m_disperse;
    m_cols = init->m_cols;
    m_rows = init->m_rows;

    m_tiles.RemoveAll();

    CPoint center(m_targetSurface->GetWidth() / 2, m_targetSurface->GetHeight() / 2);
    i32 cellW = m_sourceSurface->GetWidth() / m_cols;
    i32 cellH = m_sourceSurface->GetHeight() / m_rows;
    float cellDiagonal = static_cast<float>(sqrt(static_cast<double>(SQR(cellW) + SQR(cellH))));
    CRect cellRect(0, 0, cellW, cellH);
    FaderMeshTile tile;
    for (i32 row = 0; row < m_rows; row++) {
        for (i32 col = 0; col < m_cols; col++) {
            i32 x = col * cellW;
            i32 y = row * cellH;
            CRect dispersedRect = cellRect;
            float distance = static_cast<float>(
                sqrt(static_cast<double>(SQR(center.x - x) + SQR(center.y - y)))
            );
            float dirX, dirY;
            if (distance > 1.0f) {
                dirX = (x - center.x) / distance;
                dirY = (y - center.y) / distance;
            } else {
                dirX = 0.0f;
                dirY = 1.0f;
            }
            float spread =
                static_cast<float>(sqrt(static_cast<double>(SQR(center.x) + SQR(center.y))))
                + cellDiagonal + 50.0f;
            dispersedRect.OffsetRect(x, y);
            dispersedRect.OffsetRect(
                static_cast<i32>(dirX * spread),
                static_cast<i32>(dirY * spread)
            );

            CRect assembledRect = cellRect;
            assembledRect.OffsetRect(x, y);

            if (m_disperse) {
                tile.m_startRect = assembledRect;
                tile.m_endRect = dispersedRect;
            } else {
                tile.m_startRect = dispersedRect;
                tile.m_endRect = assembledRect;
            }
            tile.m_startTime = 0.0f;
            tile.m_endTime = 1.0f;

            m_tiles.Add(tile);
        }
    }
    return true;
}

RVA(0x0017ef00, 0x21c)
void CFaderMesh::RenderFrame(u32 frame) {
    if (m_backgroundSurface != NULL) {
        m_targetSurface->Blt(m_backgroundSurface);
    } else {
        m_targetSurface->Clear(false);
    }
    for (i32 i = 0; i < m_tiles.GetSize(); i++) {
        FaderMeshTile tile = m_tiles[i];
        float progress = static_cast<float>(frame) / static_cast<float>(GetFrameCount());
        CRect startRect = tile.m_startRect;
        CRect dstRect;
        CRect endRect = tile.m_endRect;

        dstRect.left =
            startRect.left + static_cast<i32>((endRect.left - startRect.left) * progress);
        dstRect.top = startRect.top + static_cast<i32>((endRect.top - startRect.top) * progress);
        dstRect.right =
            startRect.right + static_cast<i32>((endRect.right - startRect.right) * progress);
        dstRect.bottom =
            startRect.bottom + static_cast<i32>((endRect.bottom - startRect.bottom) * progress);

        if (dstRect.left < 0 && dstRect.right > 0) {
            endRect.left -= dstRect.left;
            dstRect.left = 0;
        } else if (dstRect.right >= m_targetSurface->GetWidth()
                   && dstRect.left < m_targetSurface->GetWidth()) {
            endRect.right += m_targetSurface->GetWidth() - dstRect.right;
            // Retail bug: right is the first column outside, so the width itself is the limit. The
            // last column of the picture is never drawn, not even when it is complete.
            dstRect.right = m_targetSurface->GetWidth() - 1;
        }
        if (dstRect.top < 0 && dstRect.bottom > 0) {
            endRect.top -= dstRect.top;
            dstRect.top = 0;
        } else if (dstRect.bottom >= m_targetSurface->GetHeight()
                   && dstRect.top < m_targetSurface->GetHeight()) {
            endRect.bottom += m_targetSurface->GetHeight() - dstRect.bottom;
            // Retail bug: as for the right side, the last row of the picture is never drawn.
            dstRect.bottom = m_targetSurface->GetHeight() - 1;
        }

        if (m_disperse) {
            // Retail bug: only endRect was clipped along with dstRect, so a tile that leaves the
            // screen is squeezed at its edge and not cut off.
            m_targetSurface->BltEx(dstRect, m_sourceSurface, startRect, DDBLT_WAIT, NULL);
        } else {
            m_targetSurface->BltEx(dstRect, m_sourceSurface, endRect, DDBLT_WAIT, NULL);
        }
    }
    m_flipTarget->Flip(NULL);
}

RVA(0x0017f120, 0x6)
u32 CFaderMesh::GetFrameCount() {
    return 500;
}

RVA_COMPGEN(0x0017f130, 0x1ce, ?Serialize@?$CArray@UFaderMeshTile@@ABU1@@@UAEXAAVCArchive@@@Z)
RVA_COMPGEN(0x0017f300, 0x3, ??0FaderMeshTile@@QAE@XZ)
RVA_COMPGEN(0x0017f310, 0x1e, ??_G?$CArray@UFaderMeshTile@@ABU1@@@UAEPAXI@Z)
RVA_COMPGEN(0x0017f330, 0x51, ??1?$CArray@UFaderMeshTile@@ABU1@@@UAE@XZ)
RVA_COMPGEN(0x0017f390, 0x164, ?SetSize@?$CArray@UFaderMeshTile@@ABU1@@@QAEXHH@Z)
RVA_COMPGEN(0x0017f500, 0x23, ?ConstructElements@@YGXPAUFaderMeshTile@@H@Z)
