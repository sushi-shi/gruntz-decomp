#ifndef SRC_FONT_FONT_H
#define SRC_FONT_FONT_H

#include <rva.h>

class Font {
public:
    Font();
    ~Font();
    b32 AllocateMemory(i32 glyphCount);
    void FreeMemory();
    b32 LoadFont(CString szFileName);
    b32 SaveFont(CString szFileName);

    u8*& GetGlyphBitmap(u8 character);
    CSize GetGlyphSize(u8 character);
    void SetGlyphSize(u8 character, CSize glyphSize);
    i32 GetMaxHeight();

    b32 m_storageAllocated;
    i32 m_glyphCount;
    u8** m_glyphBitmaps;
    CSize* m_glyphSizes;
    i32 m_maxHeight;
};

extern Font g_largeFont;
extern Font g_mediumFont;
extern Font g_smallFont;
extern Font g_tinyFont;

class CDirectDrawSurface;

class FontRenderer {
public:
    FontRenderer();
    ~FontRenderer();
    void SetFont(Font* font);
    void SetColor(COLORREF color);

    CSize MeasureText(CString text);

    void DrawGlyphRun(
        CString text,
        CDirectDrawSurface* surface,
        CRect clipRect,
        i32 x,
        i32 y,
        b32 blendGlyphs
    );

    void DrawLine(CString text, CDirectDrawSurface* surface, i32 x, i32 y, b32 blendGlyphs);
    void DrawLineClipped(
        CString text,
        CDirectDrawSurface* surface,
        CRect clipRect,
        i32 x,
        i32 y,
        b32 blendGlyphs
    );

    CSize MeasureWrapped(CString remainingText, CRect bounds);

    void DrawWrapped(
        CString remainingText,
        CDirectDrawSurface* surface,
        CRect bounds,
        b32 blendGlyphs,
        b32 centerText,
        i32 lineSpacing
    );

    CSize LayoutWrapped(CString remainingText, CRect bounds, i32* outCharacterCount);

    Font* m_font;
    COLORREF m_color;

    b32 m_shadowEnabled;
    b32 m_highlightEnabled;
};

#endif // SRC_FONT_FONT_H
