#include <StdAfx.h>

#include <rva.h>

#include <DDrawMgr/DDSurface.h>
#include <DDrawMgr/PixelShift.h>
#include <Font/Font.h>
#include <Font/FontBlendInline.h>
#include <Wap32/TileGeometry.h>

#include <ddraw.h>
#include <limits.h>

RVA(0x00179be0, 0x14)
FontRenderer::FontRenderer() {
    m_font = NULL;
    m_color = RGB(255, 255, 255);
    m_highlightEnabled = false;
    m_shadowEnabled = false;
}

RVA(0x00179c00, 0x1)
FontRenderer::~FontRenderer() {}

RVA(0x00179c10, 0x9)
void FontRenderer::SetFont(Font* font) {
    m_font = font;
}

RVA(0x00179c20, 0xa)
void FontRenderer::SetColor(COLORREF color) {
    m_color = color;
}

RVA(0x00179c30, 0xdb)
void FontRenderer::DrawLine(
    CString text,
    CDirectDrawSurface* surface,
    i32 x,
    i32 y,
    b32 blendGlyphs
) {
    CSize textExtent = MeasureText(text);
    if (m_font == NULL) {
        return;
    }
    i32 surfaceHeight = surface->GetHeight();
    if (m_font->GetMaxHeight() + y > surfaceHeight) {
        return;
    }
    DrawLineClipped(text, surface, CRect(0, 0, textExtent.cx, textExtent.cy), x, y, blendGlyphs);
}

RVA(0x00179d10, 0x15c)
void FontRenderer::DrawLineClipped(
    CString text,
    CDirectDrawSurface* surface,
    CRect clipRect,
    i32 x,
    i32 y,
    b32 blendGlyphs
) {
    COLORREF savedColor = m_color;
    if (m_highlightEnabled) {
        SetColor(RGB(255, 255, 255));
        DrawGlyphRun(text, surface, clipRect, x, y, blendGlyphs);
        x++;
        y++;
    }
    if (m_shadowEnabled) {
        SetColor(RGB(0, 0, 0));
        x += 2;
        DrawGlyphRun(text, surface, clipRect, x, y, blendGlyphs);
        x -= 2;
    }
    SetColor(savedColor);
    DrawGlyphRun(text, surface, clipRect, x, y, blendGlyphs);
}

// @early-stop
RVA(0x00179e70, 0x5ec)
void FontRenderer::DrawGlyphRun(
    CString text,
    CDirectDrawSurface* surface,
    CRect clipRect,
    i32 x,
    i32 y,
    b32 blendGlyphs
) {
    if (m_font == NULL) {
        return;
    }
    if (clipRect.left < 0) {
        return;
    }
    if (clipRect.top < 0) {
        return;
    }
    if (x < 0) {
        return;
    }
    if (y < 0) {
        return;
    }

    if (x - clipRect.left + clipRect.right > surface->GetWidth()) {
        // Retail bug: what stands out over the edge is added here where it has to be taken away.
        // Nothing is cut off, and a line that is too long for the screen goes on at the left edge
        // one pixel lower.
        clipRect.right += x + clipRect.Width() - surface->GetWidth();
    }
    if (y - clipRect.top + clipRect.bottom > surface->GetHeight()) {
        // Retail bug: as for the right side, the rows that stand out are added and not taken away,
        // and they are written behind the surface.
        clipRect.bottom += y + clipRect.Height() - surface->GetHeight();
    }

    CSize measuredExtent = MeasureText(text);
    if (!clipRect.IntersectRect(&clipRect, &CRect(CPoint(0, 0), measuredExtent))) {
        return;
    }
    CLAMP_UPPER_INPLACE(clipRect.right, measuredExtent.cx);
    CLAMP_UPPER_INPLACE(clipRect.bottom, measuredExtent.cy);

    u16* pixels = static_cast<u16*>(surface->Lock(NULL));
    i32 pitchBytes = surface->m_ddsd.lPitch;
    if (pixels == NULL) {
        return;
    }

    CPoint drawPosition(x, y);
    i32 cumulativeWidth = 0;
    i32 red = GetRValue(m_color);
    i32 green = GetGValue(m_color);
    i32 blue = GetBValue(m_color);
    u16 packedColor = PackPalEntry16(red, green, blue);

    i32 rightClipPixels = 0;
    i32 firstGlyphColumn = 0;
    i32 firstCharacterIndex;
    if (clipRect.left != 0) {
        i32 previousWidth = 0;
        firstCharacterIndex = 0;
        while (cumulativeWidth < clipRect.left) {
            previousWidth = cumulativeWidth;
            cumulativeWidth += m_font->GetGlyphSize(text[firstCharacterIndex]).cx;
            firstCharacterIndex++;
        }
        --firstCharacterIndex;
        firstGlyphColumn = clipRect.left - previousWidth;
    } else {
        firstCharacterIndex = 0;
    }

    i32 endCharacterIndex;
    cumulativeWidth = 0;

    if (clipRect.right != measuredExtent.cx) {
        endCharacterIndex = 0;
        while (cumulativeWidth <= clipRect.right) {
            cumulativeWidth += m_font->GetGlyphSize(text[endCharacterIndex]).cx;
            endCharacterIndex++;
        }
        rightClipPixels = cumulativeWidth - clipRect.right;
    } else {
        endCharacterIndex = text.GetLength();
    }

    for (i32 characterIndex = firstCharacterIndex; characterIndex < endCharacterIndex;
         characterIndex++) {
        measuredExtent = m_font->GetGlyphSize(text[characterIndex]);
        i32 row = 0;
        i32 col = 0;
        i32 clippedGlyphWidth;
        if (characterIndex == endCharacterIndex - 1) {
            clippedGlyphWidth = measuredExtent.cx - rightClipPixels;
        } else {
            clippedGlyphWidth = measuredExtent.cx;
        }
        u8* glyphBitmap = m_font->GetGlyphBitmap(text[characterIndex]);
        if (blendGlyphs) {
            for (row = clipRect.top; row < clipRect.bottom; row++) {
                u16* destination = pixels + ((row - clipRect.top + drawPosition.y) * pitchBytes) / 2
                                   + drawPosition.x;
                for (col = firstGlyphColumn; col < clippedGlyphWidth; col++) {
                    // Retail bug: row runs to the height of the highest glyph, but each bitmap has
                    // only its own rows, so for a lower glyph this reads on behind it.
                    u8 coverage = glyphBitmap[row * measuredExtent.cx + col];

                    if (coverage != 0) {
                        if (coverage != UCHAR_MAX) {
                            *destination = BlendPixel16(*destination, coverage, red, green, blue);
                        } else {
                            *destination = packedColor;
                        }
                    }
                    destination++;
                }
            }
        } else {
            for (row = clipRect.top; row < clipRect.bottom; row++) {
                u16* destination = pixels + ((row - clipRect.top + drawPosition.y) * pitchBytes) / 2
                                   + drawPosition.x;
                for (col = firstGlyphColumn; col < clippedGlyphWidth; col++) {
                    // Retail bug: as above, for a glyph that is not the highest this reads behind
                    // its bitmap.
                    if (glyphBitmap[row * measuredExtent.cx + col] != 0) {
                        *destination = packedColor;
                    }
                    destination++;
                }
            }
        }
        drawPosition.x += clippedGlyphWidth - firstGlyphColumn;
        firstGlyphColumn = 0;
    }

    surface->Unlock();
}

RVA(0x0017a460, 0x7ec)
void FontRenderer::DrawWrapped(
    CString remainingText,
    CDirectDrawSurface* surface,
    CRect bounds,
    b32 blendGlyphs,
    b32 centerText,
    i32 lineSpacing
) {
    i32 lineAdvance = m_font->GetMaxHeight() + lineSpacing;
    if (centerText) {
        CSize textExtent = MeasureWrapped(remainingText, bounds);
        // Retail bug: MeasureWrapped knows nothing of lineSpacing, so text of several lines with a
        // spacing stands too low.
        bounds.top = bounds.top + bounds.Height() / 2 - textExtent.cy / 2;
    }

    i32 y = bounds.top;
    i32 x = bounds.left;

    CString line;
    while (y < bounds.bottom) {
        i32 textLength = remainingText.GetLength();
        if (textLength <= 0) {
            break;
        }

        b32 hasNewline = false;
        for (i32 characterIndex = 0; characterIndex < textLength; characterIndex++) {
            if (remainingText[characterIndex] == '\n') {
                hasNewline = true;
                break;
            }
        }

        CSize measuredExtent;
        measuredExtent = MeasureText(remainingText);
        if (measuredExtent.cx + x <= bounds.right && !hasNewline) {
            line += remainingText;
            remainingText = "";
            if (y + lineAdvance <= bounds.bottom) {
                if (centerText) {
                    CSize lineExtent = MeasureText(line);
                    DrawLine(
                        line,
                        surface,
                        bounds.left + bounds.Width() / 2 - lineExtent.cx / 2,
                        y,
                        blendGlyphs
                    );
                    x = bounds.left + bounds.Width() / 2 - lineExtent.cx;
                } else {
                    DrawLine(line, surface, bounds.left, y, blendGlyphs);
                }
            }
            line = "";
        } else {
            i32 wordLength = 0;
            b32 newlineAfterWord = false;

            while (wordLength < remainingText.GetLength()) {
                u8 character = remainingText[wordLength];
                if (character == ' ' || character == '\n') {
                    break;
                }
                wordLength++;
            }
            if (wordLength < remainingText.GetLength() && remainingText[wordLength] == '\n') {
                newlineAfterWord = true;
            }
            CString word;
            if (newlineAfterWord) {
                word = remainingText.Left(wordLength);
            } else {
                word = remainingText.Left(wordLength + 1);
            }
            measuredExtent = MeasureText(word);
            i32 wordWidth = measuredExtent.cx;
            remainingText = remainingText.Right(remainingText.GetLength() - wordLength - 1);
            if (wordWidth + x < bounds.right) {
                line += word;
                x = wordWidth + x;
            } else if (wordWidth < bounds.Width()) {
                if (centerText) {
                    CSize lineExtent = MeasureText(line);
                    DrawLine(
                        line,
                        surface,
                        bounds.left + bounds.Width() / 2 - lineExtent.cx / 2,
                        y,
                        blendGlyphs
                    );
                } else {
                    DrawLine(line, surface, bounds.left, y, blendGlyphs);
                }
                y = y + lineAdvance;
                x = bounds.left;
                line = "";
                if (lineAdvance + y < bounds.bottom) {
                    line += word;
                    x += wordWidth;
                }
            } else {

                // The signed length guard is required; IsEmpty emits a zero-only test.
                while (word.GetLength() > 0) {
                    if (y >= bounds.bottom) {
                        break;
                    }
                    measuredExtent = MeasureText(CString(word.GetAt(0), 1));
                    i32 glyphWidth = measuredExtent.cx;
                    if (glyphWidth + x > bounds.right) {
                        // Retail bug: the next line is begun before the full one is drawn, so each
                        // part of a long word stands one line too low. The branch above draws
                        // first.
                        y = y + lineAdvance;
                        x = bounds.left;
                        if (centerText) {
                            CSize lineExtent = MeasureText(line);
                            DrawLine(
                                line,
                                surface,
                                bounds.left + bounds.Width() / 2 - lineExtent.cx / 2,
                                y,
                                blendGlyphs
                            );
                        } else {
                            DrawLine(line, surface, x, y, blendGlyphs);
                        }
                        line = "";
                    }
                    if (lineAdvance + y >= bounds.bottom) {
                        break;
                    }
                    // Retail bug: the letter is never taken off the word, so a word that is wider
                    // than the box is drawn as its first letter again and again until the box is
                    // full. MeasureWrapped steps through the letters.
                    line += word[0];
                    x += glyphWidth;
                }
            }
            if (newlineAfterWord) {
                if (centerText) {
                    CSize lineExtent = MeasureText(line);
                    DrawLine(
                        line,
                        surface,
                        bounds.left + bounds.Width() / 2 - lineExtent.cx / 2,
                        y,
                        blendGlyphs
                    );
                } else {
                    DrawLine(line, surface, bounds.left, y, blendGlyphs);
                }
                y = y + lineAdvance;
                x = bounds.left;
                line = "";
            }
        }
    }
    if (y + lineAdvance <= bounds.bottom && line.GetLength() > 0) {
        if (centerText) {
            CSize lineExtent = MeasureText(line);
            DrawLine(
                line,
                surface,
                bounds.left + bounds.Width() / 2 - lineExtent.cx / 2,
                y,
                blendGlyphs
            );
        } else {
            DrawLine(line, surface, bounds.left, y, blendGlyphs);
        }
    }
}

RVA(0x0017ac50, 0xbd)
CSize FontRenderer::MeasureText(CString text) {
    CSize extent(0, 0);
    if (m_font == NULL) {
        return CSize(0, 0);
    }
    for (i32 i = 0; i < text.GetLength(); i++) {
        extent.cx += m_font->GetGlyphSize(text[i]).cx;
    }
    extent.cy = m_font->GetMaxHeight();
    return extent;
}

RVA(0x0017ad10, 0x402)
CSize FontRenderer::MeasureWrapped(CString remainingText, CRect bounds) {
    i32 y = bounds.top;
    CSize maxExtent;
    maxExtent.cx = 0;
    i32 x = bounds.left;

    CString line;
    while (y < bounds.bottom) {
        i32 textLength = remainingText.GetLength();
        if (textLength <= 0) {
            break;
        }

        b32 hasNewline = false;
        for (i32 characterIndex = 0; characterIndex < textLength; characterIndex++) {
            if (remainingText[characterIndex] == '\n') {
                hasNewline = true;
                break;
            }
        }

        CSize remainingExtent;
        remainingExtent = MeasureText(remainingText);
        if (remainingExtent.cx + x <= bounds.right && !hasNewline) {
            line += remainingText;
            remainingText = "";
            if (m_font->GetMaxHeight() + y <= bounds.bottom) {
                CSize lineExtent = MeasureText(line);
                i32 lineWidth = lineExtent.cx;
                maxExtent.cx = max(maxExtent.cx, lineWidth);
            }
        } else {
            i32 wordLength = 0;
            b32 newlineAfterWord = false;

            while (wordLength < remainingText.GetLength()) {
                u8 character = remainingText[wordLength];
                if (character == ' ' || character == '\n') {
                    break;
                }
                wordLength++;
            }
            if (wordLength < remainingText.GetLength() && remainingText[wordLength] == '\n') {
                newlineAfterWord = true;
            }
            CString word = remainingText.Left(wordLength + 1);

            CSize wordExtent;
            wordExtent = MeasureText(word);
            i32 wordWidth = wordExtent.cx;
            remainingText = remainingText.Right(remainingText.GetLength() - wordLength - 1);
            if (wordWidth + x < bounds.right) {
                line += word;
                x = wordWidth + x;
            } else if (wordWidth < bounds.Width()) {
                CSize lineExtent = MeasureText(line);
                i32 lineWidth = lineExtent.cx;
                maxExtent.cx = max(maxExtent.cx, lineWidth);
                y = y + m_font->GetMaxHeight();
                x = bounds.left;
                line = "";
                if (m_font->GetMaxHeight() + y < bounds.bottom) {
                    line += word;
                    x = wordWidth + bounds.left;
                }
            } else {

                for (i32 glyphIndex = 0; glyphIndex < word.GetLength(); glyphIndex++) {
                    if (y >= bounds.bottom) {
                        break;
                    }
                    CSize glyphExtent;
                    glyphExtent = MeasureText(CString(word.GetAt(glyphIndex), 1));
                    i32 glyphWidth = glyphExtent.cx;
                    if (glyphWidth + x > bounds.right) {
                        y = y + m_font->GetMaxHeight();
                        x = bounds.left;
                        // Retail bug: line is not emptied after this as in DrawWrapped, so the
                        // width of a long word grows with every line it is broken into.
                        CSize lineExtent = MeasureText(line);
                        i32 lineWidth = lineExtent.cx;
                        maxExtent.cx = max(maxExtent.cx, lineWidth);
                    }
                    if (m_font->GetMaxHeight() + y >= bounds.bottom) {
                        break;
                    }
                    line += word[glyphIndex];
                    x += glyphWidth;
                }
            }
            // Retail bug: the width of the line that ends here is not looked at, so text whose
            // widest line ends with a newline is measured too narrow.
            if (newlineAfterWord) {
                y = y + m_font->GetMaxHeight();
                x = bounds.left;
                line = "";
            }
        }
    }
    // Retail bug: maxExtent.cx is a width already and no position, so bounds.left must not be taken
    // off.
    return CSize(maxExtent.cx - bounds.left + 1, m_font->GetMaxHeight() + (y - bounds.top) + 1);
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0017b120, 0x3c6)
CSize FontRenderer::LayoutWrapped(CString remainingText, CRect bounds, i32* outCharacterCount) {
    i32 y = bounds.top;
    i32 characterCount = 0;
    i32 x = bounds.left;

    CString line;
    while (y < bounds.bottom) {
        i32 textLength = remainingText.GetLength();
        if (textLength <= 0) {
            break;
        }

        b32 hasNewline = false;
        for (i32 characterIndex = 0; characterIndex < textLength; characterIndex++) {
            if (remainingText[characterIndex] == '\n') {
                hasNewline = true;
                break;
            }
        }

        CSize remainingExtent;
        remainingExtent = MeasureText(remainingText);
        if (remainingExtent.cx + x <= bounds.right && !hasNewline) {
            line += remainingText;
            remainingText = "";
            if (m_font->GetMaxHeight() + y <= bounds.bottom) {
                characterCount += line.GetLength();
            }
            line = "";
        } else {
            i32 wordLength = 0;
            b32 newlineAfterWord = false;

            while (wordLength < remainingText.GetLength()) {
                u8 character = remainingText[wordLength];
                if (character == ' ' || character == '\n') {
                    break;
                }
                wordLength++;
            }
            if (wordLength < remainingText.GetLength() && remainingText[wordLength] == '\n') {
                newlineAfterWord = true;
            }
            CString word = remainingText.Left(wordLength + 1);

            CSize wordExtent;
            wordExtent = MeasureText(word);
            i32 wordWidth = wordExtent.cx;
            remainingText = remainingText.Right(remainingText.GetLength() - wordLength - 1);
            if (wordWidth + x < bounds.right) {
                line += word;
                x = wordWidth + x;
            } else if (wordWidth < bounds.Width()) {
                characterCount += line.GetLength();
                y = y + m_font->GetMaxHeight();
                x = bounds.left;
                line = "";
                if (m_font->GetMaxHeight() + y < bounds.bottom) {
                    line += word;
                    x = wordWidth + bounds.left;
                }
            } else {

                // The signed length guard is required; IsEmpty emits a zero-only test.
                while (word.GetLength() > 0) {
                    if (y >= bounds.bottom) {
                        break;
                    }
                    CSize glyphExtent;
                    glyphExtent = MeasureText(CString(word.GetAt(0), 1));
                    i32 glyphWidth = glyphExtent.cx;
                    if (glyphWidth + x > bounds.right) {
                        y = y + m_font->GetMaxHeight();
                        x = bounds.left;
                        characterCount += line.GetLength();
                        line = "";
                    }
                    if (m_font->GetMaxHeight() + y >= bounds.bottom) {
                        break;
                    }
                    // Retail bug: as in DrawWrapped, the letter is never taken off the word, so the
                    // first one is counted until the box is full.
                    line += word[0];
                    x += glyphWidth;
                }
            }
            if (newlineAfterWord) {
                characterCount += line.GetLength();
                y = y + m_font->GetMaxHeight();
                x = bounds.left;
                line = "";
            }
        }
    }
    if (m_font->GetMaxHeight() + y <= bounds.bottom && line.GetLength() > 0) {
        characterCount += line.GetLength();
    }
    if (outCharacterCount) {
        *outCharacterCount = characterCount;
    }
    return CSize(x, m_font->GetMaxHeight() + y + 1);
}

RVA_COMPGEN(0x0017b4f0, 0xc, ?GetAt@CString@@QBEDH@Z)
