#include <StdAfx.h>

#include <rva.h>

#include <DDrawMgr/DirectDrawMgr.h>
#include <DDrawMgr/PixelShift.h>
#include <Gruntz/Fader.h>
#include <Gruntz/FaderBufferInline.h>
#include <Gruntz/FaderMode.h>
#include <Gruntz/FaderSubtypes.h>
#include <Gruntz/ShapeFaderConfig.h>

#include <io.h>
#include <math.h>

RVA(0x001816c0, 0x32)
CFaderShape::CFaderShape() {
    m_warpTable = NULL;
    m_targetRowOffsets = NULL;
    m_sourceRowOffsets = NULL;
    m_warpRowOffsets = NULL;
    m_lineBuf = NULL;
    m_shadeRamp = NULL;
    m_previousFrame = 0;
}

RVA_COMPGEN(0x00181700, 0x1e, ??_GCFaderShape@@UAEPAXI@Z)
RVA(0x00181720, 0xb3)
CFaderShape::~CFaderShape() {
    if (m_warpTable) {
        delete[] m_warpTable;
    }
    if (m_targetRowOffsets) {
        delete[] m_targetRowOffsets;
    }
    if (m_sourceRowOffsets) {
        delete[] m_sourceRowOffsets;
    }
    if (m_warpRowOffsets) {
        delete[] m_warpRowOffsets;
    }
    if (m_lineBuf) {
        delete[] m_lineBuf;
    }
    if (m_shadeRamp) {
        delete[] m_shadeRamp;
    }
}

RVA(0x001817e0, 0x315)
b32 CFaderShape::Init(CFaderConfig* pInit) {
    CShapeFaderConfig* init = static_cast<CShapeFaderConfig*>(pInit);
    i32 i;
    m_previousFrame = 0;
    if (init == NULL) {
        return false;
    }

    SelectTarget(m_targetSurface, init->m_targetSurface);
    SelectSource(m_sourceSurface, init->m_sourceSurface);
    if (m_targetSurface == NULL) {
        return false;
    }
    if (m_sourceSurface == NULL) {
        return false;
    }
    if (init->m_warpSurface == NULL) {
        m_warpSurface = m_sourceSurface;
    } else {
        m_warpSurface = init->m_warpSurface;
    }

    if (!m_cache.Init()) {
        return false;
    }

    m_targetSize = CSize(m_targetSurface->GetWidth(), m_targetSurface->GetHeight());
    m_sourceSize = CSize(m_sourceSurface->GetWidth(), m_sourceSurface->GetHeight());
    m_warpSize = CSize(m_warpSurface->GetWidth(), m_warpSurface->GetHeight());
    if (m_targetSize != m_sourceSize) {
        return false;
    }
    if (m_targetSize != m_warpSize) {
        return false;
    }
    if (m_warpSize != m_sourceSize) {
        return false;
    }

    if (init->m_mode <= FADER_INVALID || init->m_mode >= FADER_COUNT) {
        return false;
    }
    m_mode = init->m_mode;
    m_stripCopy = init->m_stripCopy;
    m_halfWidth = init->m_halfWidth;

    if (m_mode == FADER_SWEEP_FORWARD || m_mode == FADER_SWEEP_REVERSE) {
        if (m_targetSize.cx < static_cast<i32>(static_cast<double>(m_halfWidth) * 3.14159)) {
            return false;
        }
    }

    m_warpTable = new i32[m_halfWidth * 2];
    for (i = 0; i < 2 * m_halfWidth; i++) {
        m_warpTable[i] = static_cast<i32>(
            acos(
                (static_cast<float>(i) - static_cast<float>(m_halfWidth))
                / static_cast<float>(m_halfWidth)
            )
            * static_cast<float>(m_halfWidth)
        );
    }

    m_useShadeTable = init->m_useShadeTable;
    if (m_targetSurface->GetBitDepth() != BPP_PALETTED_8) {
        m_useShadeTable = false;
    }

    if (m_useShadeTable) {
        if (init->m_shadeTable) {
            m_ownsTable = false;
            m_shadeTable = init->m_shadeTable;
        } else if (access(init->m_shadeTablePath, 0) == 0) {
            m_shadeTable = m_cache.AddFromArray(init->m_shadeTablePath);
            if (m_shadeTable == NULL) {
                m_useShadeTable = false;
            }
        } else {
            m_shadeTable = m_cache.FlashTable(
                init->m_palette->m_entries,
                FLASH_SHADE_DARK_RAMP_STEPS,
                FLASH_SHADE_BRIGHT_RAMP_STEPS,
                FLASH_SHADE_START_PERCENT,
                FLASH_SHADE_END_PERCENT
            );
        }

        i32 rollWidth = m_halfWidth * 2;
        m_shadeRamp = new u8[rollWidth];
        for (i = 0; i < rollWidth; i++) {
            m_shadeRamp[i] =
                16
                - static_cast<i32>(
                    sin(static_cast<float>(i) / static_cast<float>(rollWidth) * 3.14f) * -32.0
                );
        }
    }

    m_targetRowOffsets = new i32[m_targetSize.cy];
    m_sourceRowOffsets = new i32[m_sourceSize.cy];
    m_warpRowOffsets = new i32[m_warpSize.cy];
    for (i = 0; i < m_targetSize.cy; i++) {
        m_targetRowOffsets[i] = m_targetSurface->PixelOffset(0, i);
        m_sourceRowOffsets[i] = m_sourceSurface->PixelOffset(0, i);
        m_warpRowOffsets[i] = m_warpSurface->PixelOffset(0, i);
    }

    i32 lineBytes = m_targetSurface->m_bytesPerPixel * max(m_targetSize.cy, m_targetSize.cx);
    m_lineBuf = new u8[lineBytes];
    return true;
}

RVA(0x00181b00, 0x34f)
void CFaderShape::RenderFrame(u32 frame) {
    m_targetBits = static_cast<u8*>(m_targetSurface->Lock(NULL));
    m_sourceBits = static_cast<u8*>(m_sourceSurface->Lock(NULL));
    if (m_sourceSurface != m_warpSurface) {
        m_warpBits = static_cast<u8*>(m_warpSurface->Lock(NULL));
    } else {
        m_warpBits = m_sourceBits;
    }

    i32 rollWidth = m_halfWidth * 2;
    i32 arc = static_cast<i32>(static_cast<double>(m_halfWidth) * 3.14159);
    i32 seam = 0;
    if (m_mode == FADER_SPLIT_FROM_CENTER && m_stripCopy) {
        seam = m_targetSize.cx / 2;
    }
    if (!m_stripCopy && frame == 0) {
        i32 targetPitch = m_targetSurface->m_apiDesc.lPitch;
        i32 sourcePitch = m_sourceSurface->m_apiDesc.lPitch;
        i32 rowBytes = min(targetPitch, sourcePitch);
        for (i32 row = 0; row < m_targetSize.cy; row++) {
            CopyBytes(
                m_targetBits + m_targetRowOffsets[row],
                m_sourceBits + m_sourceRowOffsets[row],
                rowBytes
            );
        }
    }
    if (m_stripCopy) {
        if (seam + frame <= m_targetSize.cx - arc - m_halfWidth) {
            switch (m_mode) {
                case FADER_SWEEP_FORWARD:
                    RenderRoll(frame, frame - m_previousFrame);
                    break;
                case FADER_SWEEP_REVERSE:
                    RenderRoll(m_targetSize.cx - frame - rollWidth, frame - m_previousFrame);
                    break;
                case FADER_SPLIT_FROM_CENTER:
                    m_mode = FADER_SWEEP_FORWARD;
                    RenderRoll(m_targetSize.cx / 2 + frame, frame - m_previousFrame);
                    m_mode = FADER_SWEEP_REVERSE;
                    RenderRoll(m_targetSize.cx / 2 - frame - rollWidth, frame - m_previousFrame);
                    m_mode = FADER_SPLIT_FROM_CENTER;
                    break;
            }
        } else {
            switch (m_mode) {
                case FADER_SWEEP_FORWARD:
                    RenderPartialRoll(frame, frame - m_previousFrame);
                    break;
                case FADER_SWEEP_REVERSE:
                    RenderPartialRoll(m_targetSize.cx - frame - rollWidth, frame - m_previousFrame);
                    break;
                case FADER_SPLIT_FROM_CENTER:
                    m_mode = FADER_SWEEP_FORWARD;
                    RenderPartialRoll(m_targetSize.cx / 2 + frame, frame - m_previousFrame);
                    m_mode = FADER_SWEEP_REVERSE;
                    RenderPartialRoll(
                        m_targetSize.cx - m_targetSize.cx / 2 - frame - rollWidth,
                        frame - m_previousFrame
                    );
                    m_mode = FADER_SPLIT_FROM_CENTER;
                    break;
            }
        }
    }
    if (!m_stripCopy) {
        if (seam + frame > arc - m_halfWidth) {
            switch (m_mode) {
                case FADER_SWEEP_FORWARD:
                    RenderRoll(frame, frame - m_previousFrame);
                    break;
                case FADER_SWEEP_REVERSE:
                    RenderRoll(m_targetSize.cx - frame - rollWidth, frame - m_previousFrame);
                    break;
                case FADER_SPLIT_FROM_CENTER:
                    m_mode = FADER_SWEEP_FORWARD;
                    RenderRoll(frame, frame - m_previousFrame);
                    m_mode = FADER_SWEEP_REVERSE;
                    RenderRoll(m_targetSize.cx - frame - rollWidth, frame - m_previousFrame);
                    m_mode = FADER_SPLIT_FROM_CENTER;
                    break;
            }
        } else {
            switch (m_mode) {
                case FADER_SWEEP_FORWARD:
                    RenderPartialRoll(frame, frame - m_previousFrame);
                    break;
                case FADER_SWEEP_REVERSE:
                    RenderPartialRoll(m_targetSize.cx - frame - rollWidth, frame - m_previousFrame);
                    break;
                case FADER_SPLIT_FROM_CENTER:
                    m_mode = FADER_SWEEP_FORWARD;
                    RenderPartialRoll(frame, frame - m_previousFrame);
                    m_mode = FADER_SWEEP_REVERSE;
                    RenderPartialRoll(m_targetSize.cx - frame - rollWidth, frame - m_previousFrame);
                    m_mode = FADER_SPLIT_FROM_CENTER;
                    break;
            }
        }
    }
    m_previousFrame = frame;
    m_targetSurface->Unlock();
    m_sourceSurface->Unlock();
    if (m_sourceSurface != m_warpSurface) {
        m_warpSurface->Unlock();
    }
}

// @early-stop
RVA(0x00181e50, 0x7b9)
void CFaderShape::RenderPartialRoll(i32 col, i32 stripWidth) {
    i32 rollWidth = m_halfWidth * 2;
    if (stripWidth <= 0) {
        return;
    }
    i32 arc = static_cast<i32>(static_cast<double>(m_halfWidth) * 3.14159);
    i32 bytesPerPixel = m_targetSurface->m_bytesPerPixel;

    i32 split;
    i32 row, i;
    u8 *targetRow, *warpRow, *sourceRow;
    if ((m_mode == FADER_SWEEP_FORWARD && m_stripCopy)
        || (m_mode == FADER_SWEEP_REVERSE && !m_stripCopy)) {
        u32 arcSpan = arc - m_halfWidth;
        i32 tail = m_targetSize.cx - col - rollWidth;
        split = rollWidth - static_cast<i32>(static_cast<float>(rollWidth) / arcSpan * tail);
    } else {
        split = col;
    }
    if ((m_mode == FADER_SWEEP_FORWARD && !m_stripCopy)
        || (m_mode == FADER_SWEEP_REVERSE && m_stripCopy)) {
        u32 arcSpan = arc - m_halfWidth;
        split = static_cast<i32>(static_cast<float>(rollWidth) / arcSpan * col);
    }

    if ((m_mode == FADER_SWEEP_FORWARD && m_stripCopy)
        || (m_mode == FADER_SWEEP_REVERSE && !m_stripCopy)) {
        for (row = 0; row < m_targetSize.cy; row++) {
            targetRow = m_targetBits + m_targetRowOffsets[row] + bytesPerPixel * col;
            warpRow = m_warpBits + m_warpRowOffsets[row] + bytesPerPixel * col;
            sourceRow = m_sourceBits + m_sourceRowOffsets[row] + bytesPerPixel * col;
            if (m_useShadeTable) {
                u8* lut = m_shadeTable->GetData();
                for (i = 0; i < split; i++) {
                    m_lineBuf[i] = sourceRow[i];
                }
                for (i = split; i < rollWidth; i++) {
                    m_lineBuf[i] = lut[(warpRow[m_warpTable[i]] << 6) + m_shadeRamp[i]];
                }
            } else if (bytesPerPixel == PIXEL8_BYTES_PER_PIXEL) {
                for (i = 0; i < split; i++) {
                    m_lineBuf[i] = sourceRow[i];
                }
                for (i = split; i < rollWidth; i++) {
                    m_lineBuf[i] = warpRow[m_warpTable[i]];
                }
            } else if (bytesPerPixel == PIXEL16_BYTES_PER_PIXEL) {
                for (i = 0; i < split; i++) {
                    m_lineBuf[i * 2] = sourceRow[i * 2];
                    m_lineBuf[i * 2 + 1] = sourceRow[i * 2 + 1];
                }
                for (i = split; i < rollWidth; i++) {
                    m_lineBuf[i * 2] = warpRow[m_warpTable[i] * 2];
                    m_lineBuf[i * 2 + 1] = warpRow[m_warpTable[i] * 2 + 1];
                }
            } else if (bytesPerPixel == PIXEL24_BYTES_PER_PIXEL) {
                for (i = 0; i < split; i++) {
                    m_lineBuf[i * 3] = sourceRow[i * 3];
                    m_lineBuf[i * 3 + 1] = sourceRow[i * 3 + 1];
                    m_lineBuf[i * 3 + 2] = sourceRow[i * 3 + 2];
                }
                for (i = split; i < rollWidth; i++) {
                    m_lineBuf[i * 3] = warpRow[m_warpTable[i] * 3];
                    m_lineBuf[i * 3 + 1] = warpRow[m_warpTable[i] * 3 + 1];
                    m_lineBuf[i * 3 + 2] = warpRow[m_warpTable[i] * 3 + 2];
                }
            }
            CopyBytes(targetRow, m_lineBuf, bytesPerPixel * rollWidth);
            if (m_stripCopy) {
                u8* stripRow =
                    m_sourceBits + m_sourceRowOffsets[row] + (col - stripWidth) * bytesPerPixel;
                CopyBytes(
                    targetRow - bytesPerPixel * stripWidth,
                    stripRow,
                    bytesPerPixel * stripWidth
                );
            } else {
                ClearBytes(targetRow + bytesPerPixel * rollWidth, bytesPerPixel * stripWidth);
            }
        }
    } else if ((m_mode == FADER_SWEEP_FORWARD && !m_stripCopy)
               || (m_mode == FADER_SWEEP_REVERSE && m_stripCopy)) {
        for (row = 0; row < m_targetSize.cy; row++) {
            targetRow = m_targetBits + m_targetRowOffsets[row] + bytesPerPixel * col;
            warpRow = m_warpBits + m_warpRowOffsets[row] + bytesPerPixel * col;
            sourceRow = m_sourceBits + m_sourceRowOffsets[row] + bytesPerPixel * col;
            if (m_useShadeTable) {
                u8* lut = m_shadeTable->GetData();
                for (i = 0; i < split; i++) {
                    m_lineBuf[i] = lut[(warpRow[m_warpTable[i]] << 6) + m_shadeRamp[i]];
                }
                for (i = split; i < rollWidth; i++) {
                    m_lineBuf[i] = sourceRow[i];
                }
            } else if (bytesPerPixel == PIXEL8_BYTES_PER_PIXEL) {
                for (i = 0; i < split; i++) {
                    m_lineBuf[i] = warpRow[m_warpTable[i]];
                }
                for (i = split; i < rollWidth; i++) {
                    m_lineBuf[i] = sourceRow[i];
                }
            } else if (bytesPerPixel == PIXEL16_BYTES_PER_PIXEL) {
                for (i = 0; i < split; i++) {
                    m_lineBuf[i * 2] = warpRow[m_warpTable[i] * 2];
                    m_lineBuf[i * 2 + 1] = warpRow[m_warpTable[i] * 2 + 1];
                }
                for (i = split; i < rollWidth; i++) {
                    m_lineBuf[i * 2] = sourceRow[i * 2];
                    m_lineBuf[i * 2 + 1] = sourceRow[i * 2 + 1];
                }
            } else if (bytesPerPixel == PIXEL24_BYTES_PER_PIXEL) {
                for (i = 0; i < split; i++) {
                    m_lineBuf[i * 3] = warpRow[m_warpTable[i] * 3];
                    m_lineBuf[i * 3 + 1] = warpRow[m_warpTable[i] * 3 + 1];
                    m_lineBuf[i * 3 + 2] = warpRow[m_warpTable[i] * 3 + 2];
                }
                for (i = split; i < rollWidth; i++) {
                    m_lineBuf[i * 3] = sourceRow[i * 3];
                    m_lineBuf[i * 3 + 1] = sourceRow[i * 3 + 1];
                    m_lineBuf[i * 3 + 2] = sourceRow[i * 3 + 2];
                }
            }
            CopyBytes(targetRow, m_lineBuf, bytesPerPixel * rollWidth);
            if (m_stripCopy) {
                u8* stripRow =
                    m_sourceBits + m_sourceRowOffsets[row] + (col + rollWidth) * bytesPerPixel;
                CopyBytes(
                    targetRow + bytesPerPixel * rollWidth,
                    stripRow,
                    bytesPerPixel * stripWidth
                );
            } else {
                ClearBytes(targetRow - bytesPerPixel * stripWidth, bytesPerPixel * stripWidth);
            }
        }
    }
}

RVA(0x00182610, 0x2eb)
void CFaderShape::RenderRoll(i32 col, i32 stripWidth) {
    if (stripWidth <= 0) {
        return;
    }
    i32 rollWidth = m_halfWidth * 2;
    i32 lineWidth = rollWidth + stripWidth;
    i32 bytesPerPixel = m_targetSurface->m_bytesPerPixel;

    i32 rollStart;
    u8* stripLine;
    u8* stripSource;
    if (m_mode == FADER_SWEEP_FORWARD) {
        stripLine = m_lineBuf;
        rollStart = stripWidth;
        stripSource = m_sourceBits + (col - stripWidth) * bytesPerPixel;
    } else {
        stripLine = m_lineBuf + bytesPerPixel * rollWidth;
        rollStart = 0;
        stripSource = m_sourceBits + (col + rollWidth) * bytesPerPixel;
    }
    if (m_mode != FADER_SWEEP_FORWARD && m_mode != FADER_SWEEP_REVERSE) {
        return;
    }

    u8* targetBase = m_targetBits + (col - rollStart) * bytesPerPixel;
    u8* warpBase = m_warpBits + (col - rollStart) * bytesPerPixel;

    for (i32 row = 0; row < m_targetSize.cy; row++) {
        u8* targetRow = targetBase + m_targetRowOffsets[row];
        u8* warpRow = warpBase + m_warpRowOffsets[row];
        i32 i;
        if (m_useShadeTable) {
            u8* lut = m_shadeTable->GetData();
            for (i = 0; i < rollWidth; i++) {
                m_lineBuf[rollStart + i] = lut[(warpRow[m_warpTable[i]] << 6) + m_shadeRamp[i]];
            }
        } else if (bytesPerPixel == PIXEL8_BYTES_PER_PIXEL) {
            for (i = 0; i < rollWidth; i++) {
                m_lineBuf[rollStart + i] = warpRow[m_warpTable[i]];
            }
        } else if (bytesPerPixel == PIXEL16_BYTES_PER_PIXEL) {
            for (i = 0; i < rollWidth; i++) {
                m_lineBuf[(rollStart + i) * 2] = warpRow[m_warpTable[i] * 2];
                m_lineBuf[(rollStart + i) * 2 + 1] = warpRow[m_warpTable[i] * 2 + 1];
            }
        } else if (bytesPerPixel == PIXEL24_BYTES_PER_PIXEL) {
            for (i = 0; i < rollWidth; i++) {
                m_lineBuf[(rollStart + i) * 3] = warpRow[m_warpTable[i] * 3];
                m_lineBuf[(rollStart + i) * 3 + 1] = warpRow[m_warpTable[i] * 3 + 1];
                m_lineBuf[(rollStart + i) * 3 + 2] = warpRow[m_warpTable[i] * 3 + 2];
            }
        }

        if (m_stripCopy) {
            CopyBytes(stripLine, stripSource + m_sourceRowOffsets[row], bytesPerPixel * stripWidth);
        } else {
            ClearBytes(stripLine, bytesPerPixel * stripWidth);
        }
        CopyBytes(targetRow, m_lineBuf, bytesPerPixel * lineWidth);
    }
}

RVA(0x00182900, 0x35)
u32 CFaderShape::GetFrameCount() {
    if (m_mode == FADER_SWEEP_FORWARD || m_mode == FADER_SWEEP_REVERSE) {
        return m_targetSize.cx - m_halfWidth * 2;
    }
    if (m_mode == FADER_SPLIT_FROM_CENTER) {
        return (m_targetSize.cx - m_halfWidth * 4) / 2;
    }
    return 0;
}
