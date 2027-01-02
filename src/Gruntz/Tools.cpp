#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/Tools.h>

#include <DDrawMgr/ddrawmgr.h>
#include <DDrawMgr/DDSurface.h>
#include <Enums.h>
#include <Font/Font.h>
#include <Font/FontSel.h>
#include <Gruntz/ChatMgr.h>
#include <Gruntz/DrawText.h>
#include <Gruntz/Fonts.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntzMgr.h>
#include <Ints.h>
#include <RectMacros.h>
#include <RegMgr/RegMgr.h>
#include <Wap/CImage.h>
#include <Wap/ImageSet.h>
#include <Wap/ImageSetMgr.h>
#include <Wap/Wap.h>
#include <Wap32/EngStr.h>
#include <Wwd/PageMgr.h>
#include <Wwd/TransientDrawList.h>
#include <Wwd/VirtPage.h>

#include <stddef.h>
#include <string.h>

RVA(0x00114ec0, 0x27)
void SaveFrontBufferShot(
    CRegMgr* settings,
    CGruntzMgr* mgr,
    i32 width,
    i32 height,
    char* name,
    b32 append
) {
    SaveFrontBufferShotImpl(settings, mgr, width, height, name, append);
}

RVA(0x00114f00, 0x3e)
b32 SaveFrontBufferShotImpl(
    CRegMgr* settings,
    CGruntzMgr* mgr,
    i32 width,
    i32 height,
    char* name,
    b32 append
) {
    CFrontPage* front = mgr->World()->GetPageMgr()->GetFrontPage();
    if (front == NULL) {
        return false;
    }
    if (front->GetSurface() == NULL) {
        return false;
    }

    return SaveScreenshot(front->GetSurface(), settings, mgr, width, height, name, append);
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00114f50, 0x3e)
b32 SaveBackBufferShot(
    CRegMgr* reg,
    CGruntzMgr* owner,
    i32 width,
    i32 height,
    char* name,
    b32 append
) {
    CVirtPage* buffer = owner->World()->GetPageMgr()->GetBackPage();
    if (buffer == NULL) {
        return false;
    }
    CDirectDrawSurface* surface = buffer->GetSurface();
    if (surface == NULL) {
        return false;
    }
    return SaveScreenshot(surface, reg, owner, width, height, name, append);
}

RVA(0x00114fa0, 0x3e)
b32 SaveOverlayBufferShot(
    CRegMgr* reg,
    CGruntzMgr* owner,
    i32 width,
    i32 height,
    char* name,
    b32 append
) {
    CVirtPage* buffer = owner->World()->GetPageMgr()->GetOverlayPage();
    if (buffer == NULL) {
        return false;
    }
    CDirectDrawSurface* surface = buffer->GetSurface();
    if (surface == NULL) {
        return false;
    }
    return SaveScreenshot(surface, reg, owner, width, height, name, append);
}

RVA(0x00114ff0, 0x1b3)
b32 SaveScreenshot(
    CDirectDrawSurface* src,
    CRegMgr* settings,
    CGruntzMgr* mgr,
    i32 width,
    i32 height,
    char* name,
    b32 append
) {
    char nameBuf[0x80];
    RECT dstRect;
    RECT srcRect;

    if (src == NULL) {
        return false;
    }
    if (settings == NULL) {
        return false;
    }
    if (mgr == NULL) {
        return false;
    }
    if (mgr->World() == NULL) {
        return false;
    }
    if (name == NULL) {
        i32 screenshotCount = settings->Get("Screen Dump Count", 0) + 1;
        settings->Set("Screen Dump Count", screenshotCount);
        wsprintfA(nameBuf, "Gruntz%04i.BMP", screenshotCount);
        name = nameBuf;
    }

    CDirectDrawMgr* deviceManager = mgr->World()->GetDirectDrawMgr();
    if (deviceManager == NULL) {
        return false;
    }
    CDirectDrawSurface* image =
        deviceManager->CreateOffscreenSurface(width, height, BPP_RGB_16, 0, COLORKEY_NONE);
    if (image == NULL) {
        return false;
    }

    SET_RECT_COMPONENTS(srcRect, 0, 0, 0, 0);
    SET_RECT_COMPONENTS(dstRect, 0, 0, 0, 0);
    srcRect.right = g_pGruntzMgr->GetModeSize().cx;
    srcRect.bottom = g_pGruntzMgr->GetModeSize().cy;
    dstRect.right = width;
    dstRect.bottom = height;
    if (image->BltEx(&dstRect, src, &srcRect, DDBLT_WAIT, NULL)) {
        deviceManager->RemoveSurface(image);
        return false;
    }
    b32 saved = image->SaveFile(name, FMT_BMP, NULL, append);
    deviceManager->RemoveSurface(image);
    return saved;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00115220, 0xa4)
b32 DrawGlyphString(CWap* ctx, i32 x, i32 y, const char* str, CImageSet* font, i32 advance) {
    if (!ctx) {
        return false;
    }
    if (!str) {
        return false;
    }
    if (!font) {
        return false;
    }
    i32 len = static_cast<i32>(strlen(str));
    if (len <= 0) {
        return false;
    }
    for (i32 i = 0; i < len; i++) {
        i32 c = static_cast<signed char>(str[i]);
        CImage* glyph = font->GetAt(c);
        if (glyph) {
            ctx->GetTransientDrawList()->AddImage(x, y, glyph, 0);
        }
        x += advance;
    }
    return true;
}

RVA(0x00115300, 0xf5)
b32 LayerBlitFrame(CWap* surfaceMgr, CImage* src, i32 x, i32 y, b32 useFront, b32 useColorKey) {
    if (!surfaceMgr) {
        return false;
    }
    if (!src) {
        return false;
    }

    CPage* node;
    if (useFront) {
        node = surfaceMgr->GetPageMgr()->GetFrontPage();
        if (!node) {
            return false;
        }
    } else {
        node = surfaceMgr->GetPageMgr()->GetBackPage();
        if (!node) {
            return false;
        }
    }
    CDirectDrawSurface* dst = node->GetSurface();
    if (!dst) {
        return false;
    }
    CDirectDrawSurface* srcHandle = src->m_surface;
    if (!srcHandle) {
        return false;
    }
    i32 dx = x - src->GetAnchorX();
    i32 dy = y - src->GetAnchorY();
    RECT rc;
    // Retail bug: a rectangle does not hold its right and its lower edge, so the last column and
    // the last row of the picture are never drawn.
    SetRect(&rc, 0, 0, src->GetWidth() - 1, src->GetHeight() - 1);
    RECT rc2 = rc;
    u32 flags = DDBLTFAST_WAIT;
    if (useColorKey) {
        flags |= DDBLTFAST_SRCCOLORKEY;
    }
    dst->BltFast(dx, dy, srcHandle, &rc2, flags);
    return true;
}

RVA(0x00115440, 0x45)
b32 DrawTextToFrontSurface(
    CWap* surfaceMgr,
    CString* text,
    RECT* bounds,
    i32 fontSelection,
    i32 drawShadow,
    i32 red,
    i32 green,
    i32 blue,
    i32 centerText
) {
    CFrontPage* frontSurface = surfaceMgr->GetPageMgr()->GetFrontPage();

    if (frontSurface == NULL) {
        return false;
    }
    return EngStr_RenderText(
        surfaceMgr,
        text,
        bounds,
        frontSurface->GetSurface(),
        fontSelection,
        drawShadow,
        red,
        green,
        blue,
        centerText
    );
}

RVA(0x001154b0, 0x45)
b32 DrawTextToOverlaySurface(
    CWap* surfaceMgr,
    CString* text,
    RECT* bounds,
    i32 fontSelection,
    i32 drawShadow,
    i32 red,
    i32 green,
    i32 blue,
    i32 centerText
) {
    CVirtPage* overlaySurface = surfaceMgr->GetPageMgr()->GetOverlayPage();

    if (overlaySurface == NULL) {
        return false;
    }
    return EngStr_RenderText(
        surfaceMgr,
        text,
        bounds,
        overlaySurface->GetSurface(),
        fontSelection,
        drawShadow,
        red,
        green,
        blue,
        centerText
    );
}
RVA(0x00115520, 0x45)
b32 DrawTextToBackSurface(
    CWap* surfaceMgr,
    CString* text,
    RECT* bounds,
    i32 fontSelection,
    i32 drawShadow,
    i32 red,
    i32 green,
    i32 blue,
    i32 centerText
) {
    CVirtPage* backSurface = surfaceMgr->GetPageMgr()->GetBackPage();
    if (backSurface == NULL) {
        return false;
    }
    return EngStr_RenderText(
        surfaceMgr,
        text,
        bounds,
        backSurface->GetSurface(),
        fontSelection,
        drawShadow,
        red,
        green,
        blue,
        centerText
    );
}

RVA_DYNINIT(0x00115590, 0xa, g_largeFont)
RVA_DYNINIT(0x001155b0, 0xa, g_largeFont)
RVA_DYNINIT(0x001155d0, 0xe, g_largeFont)
RVA_DYNINIT(0x001155f0, 0xa, g_largeFont)
DATA(0x0024eac0)
Font g_largeFont;
RVA_DYNINIT(0x00115610, 0xa, g_mediumFont)
RVA_DYNINIT(0x00115630, 0xa, g_mediumFont)
RVA_DYNINIT(0x00115650, 0xe, g_mediumFont)
RVA_DYNINIT(0x00115670, 0xa, g_mediumFont)
DATA(0x0024eae8)
Font g_mediumFont;
RVA_DYNINIT(0x00115690, 0xa, g_smallFont)
RVA_DYNINIT(0x001156b0, 0xa, g_smallFont)
RVA_DYNINIT(0x001156d0, 0xe, g_smallFont)
RVA_DYNINIT(0x001156f0, 0xa, g_smallFont)
DATA(0x0024eb00)
Font g_smallFont;
RVA_DYNINIT(0x00115710, 0xa, g_tinyFont)
RVA_DYNINIT(0x00115730, 0xa, g_tinyFont)
RVA_DYNINIT(0x00115750, 0xe, g_tinyFont)
RVA_DYNINIT(0x00115770, 0xa, g_tinyFont)
DATA(0x0024ea58)
Font g_tinyFont;
RVA_DYNINIT(0x00115790, 0xa, g_textRenderer)
RVA_DYNINIT(0x001157b0, 0xa, g_textRenderer)
RVA_DYNINIT(0x001157d0, 0xe, g_textRenderer)
RVA_DYNINIT(0x001157f0, 0xa, g_textRenderer)
DATA(0x0024ead8)
FontRenderer g_textRenderer;
DATA(0x0024eb14)
b32 g_fontsInitialized = false;

RVA(0x00115810, 0xa3)
b32 Tools_Init() {

    if (!g_fontsInitialized) {
        if (!g_largeFont.LoadFont("large.fnt")) {
            return false;
        }
        if (!g_mediumFont.LoadFont("medium.fnt")) {
            return false;
        }
        if (!g_smallFont.LoadFont("small.fnt")) {
            return false;
        }
        if (!g_tinyFont.LoadFont("tiny.fnt")) {
            return false;
        }

        g_fontsInitialized = true;
    }
    return true;
}

RVA(0x001158f0, 0x2e)
b32 Tools_Term() {
    g_largeFont.FreeMemory();
    g_mediumFont.FreeMemory();
    g_smallFont.FreeMemory();
    g_tinyFont.FreeMemory();
    return true;
}

RVA(0x00115930, 0x18f)
b32 EngStr_RenderText(
    void* worldContext,
    CString* text,
    RECT* bounds,
    CDirectDrawSurface* drawSurface,
    i32 fontSelection,
    i32 drawShadow,
    i32 red,
    i32 green,
    i32 blue,
    i32 centerText
) {
    if (worldContext == NULL) {
        return false;
    }
    if (text == NULL) {
        return false;
    }
    if (bounds == NULL) {
        return false;
    }
    if (drawSurface == NULL) {
        return false;
    }
    FontSel selectedFont = static_cast<FontSel>(fontSelection);
    switch (selectedFont) {
        case FONTSEL_LARGE:
            g_textRenderer.SetFont(&g_largeFont);
            break;
        case FONTSEL_MEDIUM:
            g_textRenderer.SetFont(&g_mediumFont);
            break;
        case FONTSEL_SMALL:
            g_textRenderer.SetFont(&g_smallFont);
            break;
        case FONTSEL_TINY:
            g_textRenderer.SetFont(&g_tinyFont);
            break;
    }
    CString* textToDraw = text;
    RECT* textBounds = bounds;
    CRect shadowBounds;
    if (drawShadow) {
        shadowBounds.CopyRect(textBounds);
        shadowBounds.OffsetRect(ENGSTR_SHADOW_OFFSET_X_PX, ENGSTR_SHADOW_OFFSET_Y_PX);
        g_textRenderer.SetColor(ENGSTR_SHADOW_COLOR);

        g_textRenderer.DrawWrapped(*textToDraw, drawSurface, shadowBounds, true, centerText, 0);
    }
    g_textRenderer.SetColor(RGB(red, green, blue));
    g_textRenderer.DrawWrapped(*textToDraw, drawSurface, *textBounds, true, centerText, 0);
    return true;
}

RVA_COMPGEN(0x00115b30, 0x15, ??0CRect@@QAE@ABUtagRECT@@@Z)

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00115b60, 0x97)
b32 DrawCenteredPageText(
    CWap* world,
    CString* text,
    RECT* bounds,
    i32 useMessageFont,
    b32 useFrontPage,
    i32 red,
    i32 green,
    i32 blue
) {
    if (world == NULL) {
        return false;
    }
    CPage* renderSurface;
    if (useFrontPage != false) {
        renderSurface = world->GetPageMgr()->GetFrontPage();
        if (renderSurface == NULL) {
            return false;
        }
    } else {
        renderSurface = world->GetPageMgr()->GetBackPage();
        if (renderSurface == NULL) {
            return false;
        }
    }
    CDirectDrawSurface* surface = renderSurface->GetSurface();
    if (surface == NULL) {
        return false;
    }

    HDC hdc = NULL;
    surface->GetDirectDrawSurface()->GetDC(&hdc);
    g_pGruntzMgr->GetChatMgr()->DrawCenteredString(
        text,
        hdc,
        bounds,
        useMessageFont,
        red,
        green,
        blue,
        true,
        ENGSTR_SHADOW_OFFSET_X_PX,
        ENGSTR_SHADOW_OFFSET_Y_PX
    );
    surface->GetDirectDrawSurface()->ReleaseDC(hdc);
    return true;
}
