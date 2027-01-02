#include <FaderMgr/StdAfx.h>

#include <rva.h>

#include <FaderMgr/FaderSubtypes.h>

#include <math.h>

RVA(0x0017f530, 0x19)
CFaderFlat::CFaderFlat() {
    m_rowStates = NULL;
}

RVA_COMPGEN(0x0017f550, 0x1e, ??_GCFaderFlat@@UAEPAXI@Z)

RVA(0x0017f570, 0x61)
CFaderFlat::~CFaderFlat() {
    if (m_rowStates) {
        delete[] m_rowStates;
        m_rowStates = NULL;
    }
}

RVA(0x0017f5e0, 0x7d)
b32 CFaderFlat::Init(CFaderInit* pInit) {
    CFaderFlatInit* init = static_cast<CFaderFlatInit*>(pInit);
    SelectTarget(m_targetSurface, init->m_targetSurface);
    SelectSource(m_sourceSurface, init->m_sourceSurface);
    m_unusedOption = init->m_unusedOption;
    m_bandPercent = init->m_bandPercent;
    m_splitPercent = init->m_splitPercent;
    m_previousFrame = 0;
    m_rowStates = new i32[m_sourceSurface->GetHeight()];
    for (i32 i = 0; i < m_sourceSurface->GetHeight(); i++) {
        m_rowStates[i] = 0;
    }
    return true;
}

RVA(0x0017f660, 0x2e6)
void CFaderFlat::RenderFrame(u32 frame) {
    u16* sourceBits = static_cast<u16*>(m_sourceSurface->Lock(NULL));
    u16* targetBits = static_cast<u16*>(m_targetSurface->Lock(NULL));
    i32 width = m_sourceSurface->GetWidth();
    i32 height = m_sourceSurface->GetHeight();
    i32 bandTop = height - frame - 1;
    i32 bandRows = m_bandPercent * height / 100;
    if (bandRows + bandTop > height) {
        bandRows = height - bandTop;
    }
    i32 leftWidth = (m_splitPercent * width / 100) / 2 + width / 2;
    i32 rightWidth = width - leftWidth;
    i32 y = max(0, bandTop);
    while (y < bandRows + bandTop) {
        double shown = sin((static_cast<float>(y - bandTop) / bandRows) * 1.570795f);
        i32 leftShown = static_cast<i32>(shown * leftWidth);
        i32 rightShown = static_cast<i32>(shown * rightWidth);
        memcpy(
            &targetBits[m_targetSurface->PixelOffset(0, y) / 2],
            &sourceBits[m_sourceSurface->PixelOffset(0, y) / 2 + leftWidth - leftShown],
            leftShown * 2
        );
        memcpy(
            &targetBits[m_targetSurface->PixelOffset(0, y) / 2 + width - rightShown],
            &sourceBits[m_sourceSurface->PixelOffset(0, y) / 2 + leftWidth],
            rightShown * 2
        );
        // Retail bug: the second row of a pair is not held against the end of the band, so a band of
        // an odd number of rows at the bottom writes a row behind the end of the surface. It should
        // stop when y reaches the end.
        y++;
        memcpy(
            &targetBits[m_targetSurface->PixelOffset(0, y) / 2],
            &sourceBits[m_sourceSurface->PixelOffset(0, y) / 2 + rightWidth - rightShown],
            rightShown * 2
        );
        memcpy(
            &targetBits[m_targetSurface->PixelOffset(0, y) / 2 + width - leftShown],
            &sourceBits[m_sourceSurface->PixelOffset(0, y) / 2 + rightWidth],
            leftShown * 2
        );
        y++;
    }
    i32 bandEnd = min(height - 1, bandRows + bandTop);
    // Retail bug: the copy stops in front of the last row, which keeps what the band drew last. The
    // limit should be height.
    for (i32 row = bandEnd;
         row < min(height - 1, static_cast<i32>(bandEnd + frame - m_previousFrame));
         row++) {
        memcpy(
            &targetBits[m_targetSurface->PixelOffset(0, row) / 2],
            &sourceBits[m_sourceSurface->PixelOffset(0, row) / 2],
            width * 2
        );
    }
    m_previousFrame = frame;

    m_sourceSurface->Unlock();
    m_targetSurface->Unlock();
}

RVA(0x0017f950, 0x24)
u32 CFaderFlat::GetFrameCount() {
    i32 height = m_sourceSurface->GetHeight();
    return height + m_bandPercent * height / 100;
}

// @identity-TODO: our names, here and below. Both are empty and nothing calls them; a library
// object has no jump that could test a name.
// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0017f980, 0x1)
void CFaderFlat::PrepareFrame() {}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0017f990, 0x1)
void CFaderFlat::FinishFrame() {}
