#include <Wwd/StdAfx.h>

#include <rva.h>

#include <Wwd/DDrawPaletteResource.h>

#include <DDrawMgr/ColorDepth.h>
#include <DDrawMgr/DDPalette.h>
#include <DDrawMgr/ddrawmgr.h>
#include <DDrawMgr/DDSurface.h>
#include <Ints.h>
#include <Wap/Wap.h>
#include <Wap32/WapObj.h>
#include <Wwd/PageMgr.h>
#include <Wwd/VirtPage.h>

RVA(0x00168ea0, 0x40)
b32 CDDrawPaletteResource::LoadPaletteFromFile(char* path, i32 flag) {
    m_palette =
        GetWorld()->GetDirectDrawMgr()->LoadPaletteFromFile(path, DDPCAPS_8BIT | DDPCAPS_ALLOW256);
    if (m_palette == NULL) {
        return false;
    }
    if (flag & PALETTE_RESOURCE_IDENTITY) {
        m_flags |= PALETTE_RESOURCE_IDENTITY;
        m_palette->MakeIdentity();
    }
    return true;
}

RVA(0x00168ee0, 0x40)
b32 CDDrawPaletteResource::CreatePaletteFromRgb(u8* data, i32 flag) {
    m_palette =
        GetWorld()->GetDirectDrawMgr()->CreateRgbPalette(data, DDPCAPS_8BIT | DDPCAPS_ALLOW256);
    if (m_palette == NULL) {
        return false;
    }
    if (flag & PALETTE_RESOURCE_IDENTITY) {
        m_flags |= PALETTE_RESOURCE_IDENTITY;
        m_palette->MakeIdentity();
    }
    return true;
}

RVA(0x00168f20, 0x40)
b32 CDDrawPaletteResource::CreatePaletteFromEntries(PALETTEENTRY* entries, i32 flag) {
    m_palette = GetWorld()->GetDirectDrawMgr()->CreatePaletteFromEntries(
        entries,
        DDPCAPS_8BIT | DDPCAPS_ALLOW256
    );
    if (m_palette == NULL) {
        return false;
    }
    if (flag & PALETTE_RESOURCE_IDENTITY) {
        m_flags |= PALETTE_RESOURCE_IDENTITY;
        m_palette->MakeIdentity();
    }
    return true;
}

RVA(0x00168f60, 0x45)
b32 CDDrawPaletteResource::CreatePaletteFromTrailingData(void* data, i32 size, i32 flag) {
    m_palette = GetWorld()->GetDirectDrawMgr()->CreatePaletteFromTrailingData(
        data,
        size,
        DDPCAPS_8BIT | DDPCAPS_ALLOW256
    );
    if (m_palette == NULL) {
        return false;
    }
    if (flag & PALETTE_RESOURCE_IDENTITY) {
        m_flags |= PALETTE_RESOURCE_IDENTITY;
        m_palette->MakeIdentity();
    }
    return true;
}

RVA(0x00168fb0, 0x1f)
void CDDrawPaletteResource::Term() {
    if (m_palette != NULL) {
        GetWorld()->GetDirectDrawMgr()->RemovePalette(m_palette);
        m_palette = NULL;
    }
}

RVA(0x00168fd0, 0x24)
b32 CDDrawPaletteResource::ApplyToFrontSurface() {
    CFrontPage* front = GetWorld()->GetPageMgr()->GetFrontPage();
    if (front->m_bpp != BPP_PALETTED_8) {
        return true;
    }
    return front->GetSurface()->SetPalette(m_palette, 0);
}
