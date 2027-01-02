#include <FaderMgr/StdAfx.h>

#include <rva.h>

#include <DDrawMgr/DDPalette.h>
#include <FaderMgr/Fader.h>
#include <FaderMgr/FaderSubtypes.h>
#include <Lith/BDefs.h>

#include <math.h>

RVA(0x0017f9a0, 0x24)
CFaderRadial::CFaderRadial() {
    m_maxRadius = 0;
    m_unusedZero = 0;
    m_cells = NULL;
    m_unusedOne = 1;
}

RVA_COMPGEN(0x0017f9d0, 0x1e, ??_GCFaderRadial@@UAEPAXI@Z)

RVA(0x0017f9f0, 0x4f)
CFaderRadial::~CFaderRadial() {
    Term();
}

RVA(0x0017fa40, 0x1f3)
b32 CFaderRadial::Init(CFaderInit* pInit) {
    CFaderRadialInit* init = static_cast<CFaderRadialInit*>(pInit);
    SelectTarget(m_targetSurface, init->m_targetSurface);
    SelectSource(m_sourceSurface, init->m_sourceSurface);

    if (init->m_shadeTable == NULL) {
        // Retail bug: the parameters that CFaderMgr::Add fills in for itself have neither a table
        // nor a palette, and this goes through the NULL palette.
        m_shadeTable = m_cache.ColorRampTable(init->m_palette->m_entries, 16, 0);
        m_ownsTable = true;
    } else {
        m_shadeTable = init->m_shadeTable;
        m_ownsTable = false;
    }
    if (m_shadeTable == NULL) {
        return false;
    }

    m_fadeDivisor = static_cast<float>(m_sourceSurface->GetWidth()) * 0.5f;
    m_centerX = m_sourceSurface->GetWidth() / 2;
    m_centerY = m_sourceSurface->GetHeight() / 2;
    m_cells = new CFaderRadialCell[m_sourceSurface->GetHeight() * m_sourceSurface->GetWidth()];

    m_maxRadius =
        static_cast<i32>(sqrt(static_cast<double>(SQR(m_centerX) + SQR(m_centerY))) * 10000.0);

    for (i32 y = 0; y < m_sourceSurface->GetHeight(); y++) {
        for (i32 x = 0; x < m_sourceSurface->GetWidth(); x++) {
            i32 dx = x - m_centerX;
            i32 dy = y - m_centerY;
            CFaderRadialCell cell;
            cell.m_radius = static_cast<float>(
                static_cast<double>(m_maxRadius)
                - sqrt(static_cast<double>(SQR(dx) + SQR(dy))) * 10000.0 + 1.0
            );
            float fade = cell.m_radius / m_fadeDivisor + 1.0f;
            cell.m_vx = static_cast<float>(dx) * fade;
            cell.m_vy = static_cast<float>(m_centerY - y) * fade;
            cell.m_pixel = m_sourceSurface->GetPixel(x, y);
            m_cells[y * m_sourceSurface->GetWidth() + x] = cell;
        }
    }
    return true;
}

RVA(0x0017fc40, 0x11)
void CFaderRadial::Term() {
    if (m_cells) {
        delete[] m_cells;
    }
}

RVA(0x0017fc60, 0x136)
void CFaderRadial::RenderFrame(u32 frame) {
    u8* scratch = new u8[m_targetSurface->GetWidth()];
    m_targetSurface->Clear(false);
    m_sourceSurface->Lock(NULL);
    u8* targetBits = static_cast<u8*>(m_targetSurface->Lock(NULL));
    if (m_shadeTable->GetData() == NULL) {
        // Retail bug: both surfaces stay locked, and scratch is not deleted.
        return;
    }

    for (i32 i = 0; i < m_sourceSurface->GetWidth() * m_sourceSurface->GetHeight(); i++) {
        float radius = m_cells[i].m_radius - static_cast<float>(frame);
        if (radius > 1.0f) {
            double fade = radius / m_fadeDivisor + 1.0f;
            i32 x = m_centerX + static_cast<i32>(m_cells[i].m_vx / fade);
            i32 y = m_centerY - static_cast<i32>(m_cells[i].m_vy / fade);
            // Retail bug: column 0 and row 0 belong to the picture too, but they are left out and
            // stay black.
            if (x > 0 && x < m_targetSurface->GetWidth() && y > 0
                && y < m_targetSurface->GetHeight()) {
                targetBits[m_targetSurface->PixelOffset(0, y) + x] = m_cells[i].m_pixel;
            }
        }
    }

    m_sourceSurface->Unlock();
    m_targetSurface->Unlock();
    delete[] scratch;
}

RVA(0x0017fda0, 0x8)
u32 CFaderRadial::GetFrameCount() {
    return m_maxRadius;
}
