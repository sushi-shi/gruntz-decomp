#include <FaderMgr/StdAfx.h>

#include <rva.h>

#include <FaderMgr/FaderBufferInline.h>
#include <FaderMgr/FaderSubtypes.h>

#include <math.h>

RVA(0x0017fdb0, 0x1a)
CFaderSine::CFaderSine() {
    m_width = 0;
    m_height = 0;
}

RVA_COMPGEN(0x0017fdd0, 0x1e, ??_GCFaderSine@@UAEPAXI@Z)
RVA(0x0017fdf0, 0xb)
CFaderSine::~CFaderSine() {}

RVA(0x0017fe00, 0x12d)
b32 CFaderSine::Init(CFaderInit* pInit) {
    CFaderSineInit* init = static_cast<CFaderSineInit*>(pInit);
    m_previousFrame = 0;
    m_clearToBlack = init->m_clearToBlack;
    SelectTarget(m_targetSurface, init->m_targetSurface);
    SelectSource(m_sourceSurface, init->m_sourceSurface);
    if (m_targetSurface == NULL) {
        return false;
    }
    if (m_sourceSurface == NULL) {
        m_clearToBlack = true;
    }
    m_width = m_targetSurface->GetWidth();
    m_height = m_targetSurface->GetHeight();
    if (init->m_bandPercent < 0 || init->m_bandPercent > 100) {
        return false;
    }
    m_bandPercent = init->m_bandPercent;
    m_bandRows = static_cast<i32>(m_height * (static_cast<float>(m_bandPercent) * 0.01f));
    for (i32 i = 0; i < FADER_SINE_CAPACITY; i++) {
        m_appliedCounts[i] = 0;
        m_fractionalCounts[i] = 0.0f;
        m_sampleOrder[i] = 0;
        m_sampleCursors[i] = GetRandomNumber(0, m_width - 1);
    }
    // Retail bug: the last column is m_width - 1. With m_width among the samples RenderFrame writes
    // one pixel behind the row, and behind the picture for the last one.
    ScatterSamples(m_sampleOrder, 0, m_width, 1);
    return true;
}

RVA(0x0017ff30, 0x4c2)
void CFaderSine::RenderFrame(u32 frame) {
    if (frame == 0) {
        return;
    }
    if (m_targetSurface != NULL) {
        m_targetBits = static_cast<u8*>(m_targetSurface->Lock(NULL));
    }
    if (m_sourceSurface != NULL) {
        m_sourceBits = static_cast<u8*>(m_sourceSurface->Lock(NULL));
    }
    i32 bytesPerPixel = m_targetSurface->m_bytesPerPixel;
    i32 row, i;
    i32 whole;
    float step = static_cast<float>(m_width) / m_bandRows;
    for (row = m_height - frame; row < static_cast<i32>(m_height - frame + m_bandRows); row++) {
        if (row >= 0 && row < m_height) {
            u8* targetRow = m_targetBits + m_targetSurface->PixelOffset(0, row);
            i32 delta = static_cast<i32>(
                            sin(static_cast<float>(row + frame - m_height) / m_bandRows * 1.570795f)
                            * m_width / step
                        )
                        - m_appliedCounts[row];
            if (m_clearToBlack) {
                i32 extra = 0;
                double wanted = delta * step;
                whole = static_cast<i32>(wanted);
                if (whole < wanted) {
                    m_fractionalCounts[row] += wanted - whole;
                }
                if (m_fractionalCounts[row] >= 1.0f) {
                    extra = static_cast<i32>(m_fractionalCounts[row]);
                    m_fractionalCounts[row] -= extra;
                }
                for (i = 0; i < extra + whole; i++) {
                    m_sampleCursors[row]++;
                    if (m_sampleCursors[row] > m_width) {
                        m_sampleCursors[row] = 0;
                    }
                    i32 pick = m_sampleOrder[m_sampleCursors[row]];
                    for (i32 j = 0; j < bytesPerPixel; j++) {
                        targetRow[pick * bytesPerPixel + j] = 0;
                    }
                }
                m_appliedCounts[row] += delta;
                for (i = 0; i < static_cast<i32>(step * 2.0f); i++) {
                    i32 pick = GetRandomNumber(0, m_width - 1);
                    for (i32 j = 0; j < bytesPerPixel; j++) {
                        targetRow[pick * bytesPerPixel + j] = 0;
                    }
                }
            } else {
                u8* sourceRow = m_sourceBits + m_sourceSurface->PixelOffset(0, row);
                i32 extra = 0;
                double wanted = delta * step;
                whole = static_cast<i32>(wanted);
                if (whole < wanted) {
                    m_fractionalCounts[row] += wanted - whole;
                }
                if (m_fractionalCounts[row] >= 1.0f) {
                    extra = static_cast<i32>(m_fractionalCounts[row]);
                    m_fractionalCounts[row] -= extra;
                }
                for (i = 0; i < extra + whole; i++) {
                    m_sampleCursors[row]++;
                    if (m_sampleCursors[row] > m_width) {
                        m_sampleCursors[row] = 0;
                    }
                    i32 pick = m_sampleOrder[m_sampleCursors[row]];
                    for (i32 j = 0; j < bytesPerPixel; j++) {
                        targetRow[pick * bytesPerPixel + j] = sourceRow[pick * bytesPerPixel + j];
                    }
                }
                m_appliedCounts[row] += delta;
                for (i = 0; i < static_cast<i32>(step * 2.0f); i++) {
                    i32 pick = GetRandomNumber(0, m_width - 1);
                    for (i32 j = 0; j < bytesPerPixel; j++) {
                        targetRow[pick * bytesPerPixel + j] = sourceRow[pick * bytesPerPixel + j];
                    }
                }
            }
        }
    }

    for (row = m_previousFrame; row < static_cast<i32>(frame); row++) {
        i32 finishedRow = m_bandRows - row + m_height - 1;
        if (finishedRow >= 0 && finishedRow < m_height) {
            if (m_clearToBlack) {
                ClearBytes(
                    m_targetBits + m_targetSurface->PixelOffset(0, finishedRow),
                    bytesPerPixel * m_width
                );
            } else {
                CopyBytes(
                    m_targetBits + m_targetSurface->PixelOffset(0, finishedRow),
                    m_sourceBits + m_sourceSurface->PixelOffset(0, finishedRow),
                    bytesPerPixel * m_width
                );
            }
        }
    }
    m_previousFrame = frame;
    if (m_targetSurface != NULL) {
        m_targetSurface->Unlock();
    }
    if (m_sourceSurface != NULL) {
        m_sourceSurface->Unlock();
    }
}

RVA(0x00180400, 0xa)
u32 CFaderSine::GetFrameCount() {
    return m_bandRows + m_height;
}
