#include <FaderMgr/StdAfx.h>

#include <rva.h>

#include <DDrawMgr/DDPalette.h>
#include <FaderMgr/Fader.h>
#include <FaderMgr/FaderBufferInline.h>
#include <FaderMgr/FaderSubtypes.h>
#include <Lith/BDefs.h>

#include <math.h>

RVA(0x00180410, 0x19)
CFaderLight::CFaderLight() {
    m_targetCopy = NULL;
}

RVA_COMPGEN(0x00180430, 0x1e, ??_GCFaderLight@@UAEPAXI@Z)
RVA(0x00180450, 0x4f)
CFaderLight::~CFaderLight() {
    Term();
}

RVA(0x001804a0, 0x182)
b32 CFaderLight::Init(CFaderInit* pInit) {
    CFaderLightInit* init = static_cast<CFaderLightInit*>(pInit);
    m_previousFrame = 0;
    SelectTarget(m_targetSurface, init->m_targetSurface);
    SelectSource(m_sourceSurface, init->m_sourceSurface);
    m_clearToBlack = init->m_clearToBlack;
    m_center = init->m_center;
    m_palette = init->m_palette;
    m_edgeWidth = init->m_edgeWidth;
    if (m_edgeWidth > 0 && init->m_shadeTable == NULL && m_palette == NULL) {
        return false;
    }
    if (m_targetSurface == NULL) {
        return false;
    }
    if (m_sourceSurface == NULL && !m_clearToBlack) {
        return false;
    }
    m_width = m_targetSurface->GetWidth();
    m_height = m_targetSurface->GetHeight();
    CRect rect(0, 0, m_width, m_height);
    if (!rect.PtInRect(m_center)) {
        return false;
    }
    if (m_clearToBlack) {
        for (i32 i = 0; i < m_height; i++) {
            m_spanStarts[i] = 0;
            m_spanEnds[i] = m_width;
        }
    } else {
        for (i32 i = 0; i < m_height; i++) {
            m_spanStarts[i] = m_center.x;
            m_spanEnds[i] = m_center.x;
        }
    }
    if (m_edgeWidth > 0) {
        if (init->m_shadeTable == NULL) {
            PALETTEENTRY* entries = m_palette->m_entries;
            m_shadeTable = m_cache.ColorRampTable(entries, m_edgeWidth, 0);
            m_ownsTable = true;
        } else {
            m_shadeTable = init->m_shadeTable;
        }
    }
    return true;
}

RVA(0x00180630, 0x1)
void CFaderLight::Term() {}

#define FADER_SHADE_PIXEL(dst, src, lut, count, column)                                            \
    do {                                                                                           \
        i32 pixel = *(src);                                                                        \
        *(dst) = (lut)[pixel * (count) + (column)];                                                \
    } while (0)

#define FADER_DISTANCE(x, center, dySquared)                                                       \
    static_cast<i32>(sqrt(static_cast<double>(SQR((x) - (center)) + (dySquared))))

inline void CFaderLight::RenderEdgeRow(
    i32 y,
    i32 radiusSq,
    i32 radius,
    u8* lut,
    u8* targetBits,
    u8* sourceBits
) {
    if (m_edgeWidth <= 0) {
        return;
    }
    i32 centerY = m_center.y;
    i32 dy = y - centerY;
    i32 dySquared = SQR(dy);
    i32 x = m_center.x - static_cast<i32>(sqrt(static_cast<double>((radiusSq - dySquared)))) + 1;
    i32 distance = FADER_DISTANCE(x, m_center.x, dySquared);

    u8* targetLeft = targetBits + m_targetSurface->PixelOffset(0, y) + x;
    u8* sourceLeft = sourceBits + m_sourceSurface->PixelOffset(0, y) + x;
    u8* targetRight = targetBits + m_targetSurface->PixelOffset(0, y) + 2 * m_center.x - x;
    u8* sourceRight = sourceBits + m_sourceSurface->PixelOffset(0, y) + 2 * m_center.x - x;

    i32 mid = m_height / 2;
    if (centerY >= mid && y <= centerY) {
        i32 mirrorRows = 2 * (centerY - y);
        if (mirrorRows + y < m_height) {

            i32 targetMirror = m_targetSurface->PixelOffset(0, mirrorRows);
            i32 sourceMirror = m_sourceSurface->PixelOffset(0, mirrorRows);
            while (distance >= radius - m_edgeWidth) {
                if (x > m_center.x) {
                    return;
                }
                i32 shade = distance - radius + m_edgeWidth;
                if (x >= 0) {
                    FADER_SHADE_PIXEL(targetLeft, sourceLeft, lut, m_edgeWidth, shade);
                    FADER_SHADE_PIXEL(
                        (targetLeft + targetMirror),
                        (sourceLeft + sourceMirror),
                        lut,
                        m_edgeWidth,
                        shade
                    );
                }
                targetLeft++;
                sourceLeft++;
                if (2 * m_center.x - x < m_width) {
                    FADER_SHADE_PIXEL(targetRight, sourceRight, lut, m_edgeWidth, shade);
                    FADER_SHADE_PIXEL(
                        (targetRight + targetMirror),
                        (sourceRight + sourceMirror),
                        lut,
                        m_edgeWidth,
                        shade
                    );
                }
                targetRight--;
                sourceRight--;
                x++;
                distance = FADER_DISTANCE(x, m_center.x, dySquared);
            }
            return;
        }

        while (distance >= radius - m_edgeWidth) {
            if (x > m_center.x) {
                return;
            }
            i32 shade = distance - radius + m_edgeWidth;
            if (x >= 0) {
                FADER_SHADE_PIXEL(targetLeft, sourceLeft, lut, m_edgeWidth, shade);
            }
            targetLeft++;
            sourceLeft++;
            if (2 * m_center.x - x < m_width) {
                FADER_SHADE_PIXEL(targetRight, sourceRight, lut, m_edgeWidth, shade);
            }
            targetRight--;
            sourceRight--;
            x++;
            distance = FADER_DISTANCE(x, m_center.x, dySquared);
        }
        return;
    }

    if (centerY >= mid || y < centerY) {
        return;
    }

    i32 mirrorRows = 2 * dy;
    if (y - mirrorRows >= 0) {
        i32 targetMirror = m_targetSurface->PixelOffset(0, mirrorRows);
        i32 sourceMirror = m_sourceSurface->PixelOffset(0, mirrorRows);
        while (distance >= radius - m_edgeWidth) {
            if (x > m_center.x) {
                return;
            }
            i32 shade = distance - radius + m_edgeWidth;
            if (x >= 0) {
                FADER_SHADE_PIXEL(targetLeft, sourceLeft, lut, m_edgeWidth, shade);
                FADER_SHADE_PIXEL(
                    (targetLeft - targetMirror),
                    (sourceLeft - sourceMirror),
                    lut,
                    m_edgeWidth,
                    shade
                );
            }
            targetLeft++;
            sourceLeft++;
            if (2 * m_center.x - x < m_width) {
                FADER_SHADE_PIXEL(targetRight, sourceRight, lut, m_edgeWidth, shade);
                FADER_SHADE_PIXEL(
                    (targetRight - targetMirror),
                    (sourceRight - sourceMirror),
                    lut,
                    m_edgeWidth,
                    shade
                );
            }
            targetRight--;
            sourceRight--;
            x++;
            distance = FADER_DISTANCE(x, m_center.x, dySquared);
        }
    } else {
        while (distance >= radius - m_edgeWidth) {
            if (x > m_center.x) {
                return;
            }
            i32 shade = distance - radius + m_edgeWidth;
            if (x >= 0) {
                FADER_SHADE_PIXEL(targetLeft, sourceLeft, lut, m_edgeWidth, shade);
            }
            targetLeft++;
            sourceLeft++;
            if (2 * m_center.x - x < m_width) {
                FADER_SHADE_PIXEL(targetRight, sourceRight, lut, m_edgeWidth, shade);
            }
            targetRight--;
            sourceRight--;
            x++;
            distance = FADER_DISTANCE(x, m_center.x, dySquared);
        }
    }
}

// @early-stop
RVA(0x00180640, 0x96c)
void CFaderLight::RenderFrame(u32 frame) {
    i32 radius = frame;
    i32 delta = frame - m_previousFrame;
    if (m_targetSurface != NULL) {
        m_targetBits = static_cast<u8*>(m_targetSurface->Lock(NULL));
    }
    if (m_sourceSurface != NULL) {
        m_sourceBits = static_cast<u8*>(m_sourceSurface->Lock(NULL));
    }
    i32 bytesPerPixel = m_targetSurface->m_bytesPerPixel;
    u8* lut = NULL;
    if (m_shadeTable != NULL) {
        lut = m_shadeTable->GetData();
    }
    i32 row = 0;
    if (m_clearToBlack) {
        u8* copyBits;
        if (m_targetCopy != NULL) {
            copyBits = static_cast<u8*>(m_targetCopy->Lock(NULL));
        }
        radius = m_frameCount - frame;
        i32 radiusSq = SQR(radius);
        for (row = max(0, m_center.y - radius - delta);
             row < min(delta + radius + m_center.y, m_height);
             row++) {
            if (row >= m_center.y - radius + 1 && row <= radius + m_center.y - 1) {
                i32 dx =
                    -static_cast<i32>(sqrt(static_cast<double>(radiusSq - SQR(row - m_center.y))));
                i32 right = min(max(0, m_center.x - dx), m_width);
                i32 x = dx + m_center.x + 1;
                i32 left = min(max(0, x), m_width);
                ClearBytes(
                    m_targetBits + m_targetSurface->PixelOffset(0, row)
                        + m_spanStarts[row] * bytesPerPixel,
                    (left - m_spanStarts[row]) * bytesPerPixel
                );
                ClearBytes(
                    m_targetBits + m_targetSurface->PixelOffset(0, row) + right * bytesPerPixel,
                    (m_spanEnds[row] - right) * bytesPerPixel
                );
                RenderEdgeRow(row, radiusSq, radius, lut, m_targetBits, copyBits);
                m_spanStarts[row] = left;
                m_spanEnds[row] = right;
            } else {
                // Retail bug: m_width counts pixels here and bytes are wanted, so on a 16-bit
                // screen only the left half of the row goes black. What was left of the picture
                // right of it stays until the fade is over.
                ClearBytes(m_targetBits + m_targetSurface->PixelOffset(0, row), m_width);
            }
        }
        if (m_targetCopy != NULL) {
            m_targetCopy->Unlock();
        }
    } else {
        i32 radiusSq = SQR(radius);
        for (row = max(0, m_center.y - radius - delta - m_edgeWidth);
             row < min(delta + radius + m_edgeWidth + m_center.y, m_height);
             row++) {
            if (row > m_center.y - radius && row < radius + m_center.y) {
                i32 dx =
                    -static_cast<i32>(sqrt(static_cast<double>(radiusSq - SQR(row - m_center.y))));
                i32 right = min(max(0, m_center.x - dx), m_width);
                i32 x = dx + m_center.x - 1;
                i32 left = min(max(0, x), m_width);
                CopyBytes(
                    m_targetBits + m_targetSurface->PixelOffset(0, row) + left * bytesPerPixel,
                    m_sourceBits + m_sourceSurface->PixelOffset(0, row) + left * bytesPerPixel,
                    (m_spanStarts[row] - left) * bytesPerPixel
                );
                CopyBytes(
                    m_targetBits + m_targetSurface->PixelOffset(0, row)
                        + m_spanEnds[row] * bytesPerPixel,
                    m_sourceBits + m_sourceSurface->PixelOffset(0, row)
                        + m_spanEnds[row] * bytesPerPixel,
                    (right - m_spanEnds[row]) * bytesPerPixel
                );
                m_spanStarts[row] = left;
                m_spanEnds[row] = right;
            }
            if (row > m_center.y - radius - m_edgeWidth
                && row < radius + m_edgeWidth + m_center.y) {
                i32 edgeRadius = radius + m_edgeWidth - 1;
                RenderEdgeRow(row, SQR(edgeRadius), edgeRadius, lut, m_targetBits, m_sourceBits);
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

RVA_COMPGEN(0x00180fb0, 0x534, ?RenderEdgeRow@CFaderLight@@QAEXHHHPAE00@Z)

RVA(0x001814f0, 0x16d)
u32 CFaderLight::GetFrameCount() {
    double leftSq = pow(static_cast<double>(m_center.x), 2.0);
    double topSq = pow(static_cast<double>(m_center.y), 2.0);
    double topLeft = sqrt(leftSq + topSq);
    double bottomSq = pow(static_cast<double>(m_targetSurface->GetHeight() - m_center.y), 2.0);
    double rightSq = pow(static_cast<double>(m_targetSurface->GetWidth() - m_center.x), 2.0);
    double bottomRight = sqrt(rightSq + bottomSq);
    double topRight = sqrt(rightSq + topSq);
    double bottomLeft = sqrt(leftSq + bottomSq);

    m_frameCount = static_cast<i32>(max(max(max(topLeft, bottomRight), topRight), bottomLeft));
    return m_frameCount;
}

RVA(0x00181660, 0x40)
void CFaderLight::BeginFade() {
    if (m_edgeWidth > 0 && m_clearToBlack) {
        m_targetCopy =
            m_deviceManager->CreateOffscreenSurface(m_width, m_height, BPP_UNSET, 0, COLORKEY_NONE);
        m_targetCopy->Blt(m_targetSurface);
    }
}

RVA(0x001816a0, 0x1c)
void CFaderLight::EndFade() {
    if (m_targetCopy) {
        m_deviceManager->RemoveSurface(m_targetCopy);
        m_targetCopy = NULL;
    }
}
