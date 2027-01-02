#include <ShadeTable/StdAfx.h>

#include <rva.h>

#include <ShadeTable/ShadeTableCache.h>

#include <DDrawMgr/ColorHsv.h>
#include <DDrawMgr/ColorHsvMacros.h>
#include <DDrawMgr/PaletteColorInline.h>
#include <DDrawMgr/PaletteSize.h>
#include <DDrawMgr/PixelFormatMacros.h>
#include <DDrawMgr/PixelShift.h>
#include <Enums.h>
#include <Ints.h>
#include <Lith/BDefs.h>
#include <Pix16.h>

#include <math.h>
#include <stdlib.h>
#include <string.h>

DATA(0x002bf224)
static PALETTEENTRY* s_pal = NULL;

RVA(0x0014de30, 0x1a)
CShadeTableCache::CShadeTableCache() {
    m_initialized = false;
}

RVA(0x0014de50, 0x6b)
CShadeTableCache::~CShadeTableCache() {
    if (m_initialized) {
        FreeTables();
    }
}

RVA(0x0014dec0, 0xc)
b32 CShadeTableCache::Init() {
    m_initialized = true;
    return true;
}

RVA(0x0014ded0, 0x64)
void CShadeTableCache::FreeTables() {
    for (i32 i = 0; i < m_arr.GetSize(); i++) {
        m_arr[i]->Free();
        delete m_arr[i];
    }
    m_arr.RemoveAll();
}

RVA(0x0014df40, 0x5f4)
CShadeTable* CShadeTableCache::FlashTable(
    PALETTEENTRY* pal,
    i32 darkRampSteps,
    i32 brightRampSteps,
    i32 startPct,
    i32 endPct
) {
    CShadeTable* t = new CShadeTable;
    if (!t) {
        return NULL;
    }
    i32 total = darkRampSteps + brightRampSteps;
    if (!t->Set(total * PALETTE_ENTRY_COUNT)) {
        return NULL;
    }

    m_arr.Add(t);

    u8* data = t->GetData();
    for (i32 i = 0; i < PALETTE_ENTRY_COUNT; i++) {
        u8* ramp = &data[i * total];

        for (i32 j = 0; j < darkRampSteps; j++) {
            float tt = static_cast<float>(j) / static_cast<float>(darkRampSteps);
            u8 rn = static_cast<u8>(
                min(INTERPOLATE(
                        static_cast<float>((startPct * static_cast<i32>(pal[i].peRed) / 100)),
                        static_cast<float>(pal[i].peRed),
                        tt
                    ),
                    255.0f)
            );
            u8 gn = static_cast<u8>(
                min(INTERPOLATE(
                        static_cast<float>((startPct * static_cast<i32>(pal[i].peGreen) / 100)),
                        static_cast<float>(pal[i].peGreen),
                        tt
                    ),
                    255.0f)
            );
            u8 bn = static_cast<u8>(
                min(INTERPOLATE(
                        static_cast<float>((startPct * static_cast<i32>(pal[i].peBlue) / 100)),
                        static_cast<float>(pal[i].peBlue),
                        tt
                    ),
                    255.0f)
            );
            ramp[j] = static_cast<u8>(FindNearestColor(pal, rn, gn, bn));
        }

        // Retail bug: this brightens the caller's own palette, which stays so, and the nearest
        // colors of all later entries are looked up in a palette that is half changed.
        i32 br = static_cast<i32>(pal[i].peRed) + FLASH_SHADE_CHANNEL_BOOST;
        pal[i].peRed = static_cast<u8>(min(br, FLASH_SHADE_CHANNEL_MAX));
        i32 bg = static_cast<i32>(pal[i].peGreen) + FLASH_SHADE_CHANNEL_BOOST;
        pal[i].peGreen = static_cast<u8>(min(bg, FLASH_SHADE_CHANNEL_MAX));
        i32 bb = static_cast<i32>(pal[i].peBlue) + FLASH_SHADE_CHANNEL_BOOST;
        pal[i].peBlue = static_cast<u8>(min(bb, FLASH_SHADE_CHANNEL_MAX));

        for (i32 k = darkRampSteps; k < total; k++) {
            float uu =
                static_cast<float>((k - darkRampSteps)) / static_cast<float>(brightRampSteps);
            u8 rn = static_cast<u8>(
                min(INTERPOLATE(
                        static_cast<float>(pal[i].peRed),
                        (static_cast<float>(endPct) * static_cast<float>(pal[i].peRed) / 100.0f),
                        uu
                    ),
                    255.0f)
            );
            u8 gn = static_cast<u8>(
                min(INTERPOLATE(
                        static_cast<float>(pal[i].peGreen),
                        (static_cast<float>(endPct) * static_cast<float>(pal[i].peGreen) / 100.0f),
                        uu
                    ),
                    255.0f)
            );
            u8 bn = static_cast<u8>(
                min(INTERPOLATE(
                        static_cast<float>(pal[i].peBlue),
                        (static_cast<float>(endPct) * static_cast<float>(pal[i].peBlue) / 100.0f),
                        uu
                    ),
                    255.0f)
            );
            ramp[k] = static_cast<u8>(FindNearestColor(pal, rn, gn, bn));
        }
    }
    return t;
}

// @early-stop
// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0014e540, 0x2ea)
CShadeTable*
CShadeTableCache::BrightRampTable(PALETTEENTRY* pal, i32 steps, i32 pct, i32 gamma, i32 baseArg) {
    CShadeTable* t = new CShadeTable;
    if (!t) {
        return NULL;
    }
    if (!t->Set(steps * PALETTE_ENTRY_COUNT)) {
        return NULL;
    }

    m_arr.Add(t);
    u8* data = t->GetData();
    for (i32 i = 0; i < PALETTE_ENTRY_COUNT; i++) {
        for (i32 j = 0; j < steps; j++) {
            i32 green = pal[i].peGreen;
            i32 blue = pal[i].peBlue;
            i32 red = pal[i].peRed;
            float luma =
                static_cast<u8>((red * 0.5859375f) + (green * 0.296875f) + (blue * 0.109375f))
                / 255.0f;
            float factor = static_cast<float>(pow(1.0f / (luma + 1.0f), gamma));
            float scale = static_cast<float>(j) / steps * ((pct - 100) * factor / 100.0f) + 1.0f;
            u8 rn = static_cast<u8>(
                min(static_cast<float>(((baseArg & PIXEL_BYTE_MASK) + pal[i].peRed)) * scale,
                    255.0f)
            );
            u8 gn = static_cast<u8>(
                min(static_cast<float>(((baseArg & PIXEL_BYTE_MASK) + pal[i].peGreen)) * scale,
                    255.0f)
            );
            u8 bn = static_cast<u8>(
                min(static_cast<float>(((baseArg & PIXEL_BYTE_MASK) + pal[i].peBlue)) * scale,
                    255.0f)
            );
            data[i * steps + j] = FindNearestColor(pal, rn, gn, bn);
        }
    }
    return t;
}

RVA(0x0014e830, 0x1b9)
CShadeTable* CShadeTableCache::ColorRampTable(PALETTEENTRY* pal, i32 steps, COLORREF color) {
    CShadeTable* t = new CShadeTable;
    if (!t) {
        return NULL;
    }
    if (!t->Set(steps * PALETTE_ENTRY_COUNT)) {
        return NULL;
    }

    m_arr.Add(t);
    u8* data = t->GetData();
    for (i32 i = 0; i < PALETTE_ENTRY_COUNT; i++) {
        for (i32 j = 0; j < steps; j++) {
            float t1 = static_cast<float>(j) / static_cast<float>(steps);
            u8 rn = static_cast<u8>(INTERPOLATE(
                static_cast<float>(pal[i].peRed),
                static_cast<float>(GetRValue(color)),
                t1
            ));
            u8 gn = static_cast<u8>(INTERPOLATE(
                static_cast<float>(pal[i].peGreen),
                static_cast<float>(GetGValue(color)),
                t1
            ));
            u8 bn = static_cast<u8>(INTERPOLATE(
                static_cast<float>(pal[i].peBlue),
                static_cast<float>(GetBValue(color)),
                t1
            ));
            data[i * steps + j] = static_cast<u8>(FindNearestColor(pal, rn, gn, bn));
        }
    }
    return t;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0014e9f0, 0x208)
CShadeTable* CShadeTableCache::BlendTable(PALETTEENTRY* pal, i32 wRow, i32 wCol) {
    CShadeTable* t = new CShadeTable;
    if (!t) {
        return NULL;
    }
    if (!t->Set(PALETTE_ENTRY_COUNT * PALETTE_ENTRY_COUNT)) {
        return NULL;
    }

    m_arr.Add(t);
    u8* data = t->GetData();
    i32 div = (wRow + wCol) / 100;
    for (i32 i = 0; i < PALETTE_ENTRY_COUNT; i++) {
        for (i32 j = 0; j < PALETTE_ENTRY_COUNT; j++) {
            u8 r = WeightedPaletteChannel(pal[i].peRed, pal[j].peRed, wRow, wCol, div);
            u8 g = WeightedPaletteChannel(pal[i].peGreen, pal[j].peGreen, wRow, wCol, div);
            u8 b = WeightedPaletteChannel(pal[i].peBlue, pal[j].peBlue, wRow, wCol, div);
            data[i * PALETTE_ENTRY_COUNT + j] = static_cast<u8>(FindNearestColor(pal, r, g, b));
        }
    }
    return t;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0014ec00, 0x10f)
CShadeTable* CShadeTableCache::LumaSortTable(PALETTEENTRY* pal) {
    CShadeTable* t = new CShadeTable;
    if (!t) {
        return NULL;
    }
    if (!t->Set(PALETTE_ENTRY_COUNT * 2)) {
        return NULL;
    }

    m_arr.Add(t);
    u8* data = t->GetData();
    s_pal = pal;
    for (i32 i = 0; i < PALETTE_ENTRY_COUNT; i++) {
        data[i] = static_cast<u8>(i);
    }
    qsort(data, PALETTE_ENTRY_COUNT, sizeof(u8), CompareLuma);
    for (i32 c = 0; c < PALETTE_ENTRY_COUNT; c++) {
        for (i32 j = 0; j < PALETTE_ENTRY_COUNT; j++) {
            if (data[j] == c) {
                data[PALETTE_ENTRY_COUNT + c] = static_cast<u8>(j);
                break;
            }
        }
    }
    return t;
}

RVA(0x0014ed10, 0xcc)
i32 __cdecl CShadeTableCache::CompareLuma(const void* a, const void* b) {
    u8 ia = *static_cast<const u8*>(a);
    u8 ib = *static_cast<const u8*>(b);
    float redA = s_pal[ia].peRed * 0.5859375f;
    float greenA = s_pal[ia].peGreen * 0.296875f;
    float blueA = s_pal[ia].peBlue * 0.109375f;
    u8 lumaA = static_cast<u8>(redA + greenA + blueA);
    float redB = s_pal[ib].peRed * 0.5859375f;
    float greenB = s_pal[ib].peGreen * 0.296875f;
    float blueB = s_pal[ib].peBlue * 0.109375f;
    u8 lumaB = static_cast<u8>(redB + greenB + blueB);
    if (lumaA < lumaB) {
        return -1;
    }
    if (lumaA > lumaB) {
        return 1;
    }
    return 0;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0014ede0, 0x10f)
CShadeTable* CShadeTableCache::HueSortTable(PALETTEENTRY* pal) {
    CShadeTable* t = new CShadeTable;
    if (!t) {
        return NULL;
    }
    if (!t->Set(PALETTE_ENTRY_COUNT * 2)) {
        return NULL;
    }

    m_arr.Add(t);
    u8* data = t->GetData();
    s_pal = pal;
    for (i32 i = 0; i < PALETTE_ENTRY_COUNT; i++) {
        data[i] = static_cast<u8>(i);
    }
    qsort(data, PALETTE_ENTRY_COUNT, sizeof(u8), CompareHue);
    for (i32 c = 0; c < PALETTE_ENTRY_COUNT; c++) {
        for (i32 j = 0; j < PALETTE_ENTRY_COUNT; j++) {
            if (data[j] == c) {
                data[PALETTE_ENTRY_COUNT + c] = static_cast<u8>(j);
                break;
            }
        }
    }
    return t;
}

// @early-stop
RVA(0x0014eef0, 0x183)
CShadeTable* CShadeTableCache::Rgb444Table() {
    CShadeTable* t = new CShadeTable;
    if (!t) {
        return NULL;
    }
    if (!t->Set(PIXEL16_VALUE_COUNT * sizeof(u16))) {
        delete t;
        return NULL;
    }

    m_arr.Add(t);
    u16* out = t->Lut16();
    if (PIXEL_FORMAT_IS_RGB555) {
        for (i32 v = 0; v < PIXEL16_VALUE_COUNT; v++) {
            u8 r = static_cast<u8>(v >> RGB555_RED_TO_4_SHIFT);
            u8 g = static_cast<u8>((v >> RGB555_GREEN_TO_4_SHIFT) & PIXEL_NIBBLE_MASK);
            u8 b = static_cast<u8>((v >> RGB16_BLUE_TO_4_SHIFT) & PIXEL_NIBBLE_MASK);
            out[v] = static_cast<u16>((((r << 4) + g) << 4) + b);
        }
    } else {
        for (i32 v = 0; v < PIXEL16_VALUE_COUNT; v++) {
            u8 r = static_cast<u8>(v >> RGB565_RED_TO_4_SHIFT);
            u8 g = static_cast<u8>((v >> RGB565_GREEN_TO_4_SHIFT) & PIXEL_NIBBLE_MASK);
            u8 b = static_cast<u8>((v >> RGB16_BLUE_TO_4_SHIFT) & PIXEL_NIBBLE_MASK);
            out[v] = static_cast<u16>((((r << 4) + g) << 4) + b);
        }
    }
    return t;
}

RVA(0x0014f080, 0x283)
CShadeTable* CShadeTableCache::BrightenTable(float scale) {
    CShadeTable* t = new CShadeTable;
    if (!t) {
        return NULL;
    }
    if (!t->Set(PIXEL16_VALUE_COUNT * sizeof(u16))) {
        delete t;
        return NULL;
    }

    m_arr.Add(t);
    u16* out = t->Lut16();
    i32 b = 0;
    i32 g = 0;
    i32 r = 0;

    for (i32 v = 0; v < PIXEL_NIBBLE_VALUE_COUNT; v++) {
        r = PIXEL_NIBBLE_MIDPOINT;
        for (i32 nr = 0; nr < PIXEL_NIBBLE_VALUE_COUNT; nr++) {
            g = PIXEL_NIBBLE_MIDPOINT;
            for (i32 ng = 0; ng < PIXEL_NIBBLE_VALUE_COUNT; ng++) {
                b = PIXEL_NIBBLE_MIDPOINT;
                for (i32 nb = 0; nb < PIXEL_NIBBLE_VALUE_COUNT; nb++) {
                    i32 level = v * PIXEL_NIBBLE_VALUE_COUNT;
                    u8 rc = static_cast<u8>(r);
                    if (r >= PIXEL_BYTE_MASK) {
                        rc = PIXEL_BYTE_MASK;
                    }
                    u8 gc = static_cast<u8>(g);
                    if (g >= PIXEL_BYTE_MASK) {
                        gc = PIXEL_BYTE_MASK;
                    }
                    u8 bc = static_cast<u8>(b);
                    if (b >= PIXEL_BYTE_MASK) {
                        bc = PIXEL_BYTE_MASK;
                    }
                    float f = ((level * scale) / 255.0f) + 1.0f;
                    u8 rn = static_cast<u8>(min(static_cast<float>(rc) * f, 255.0f));
                    u8 gn = static_cast<u8>(min(static_cast<float>(gc) * f, 255.0f));
                    u8 bn = static_cast<u8>(min(static_cast<float>(bc) * f, 255.0f));
                    *out++ = PackPalEntry16(rn, gn, bn);
                    b += PIXEL_NIBBLE_VALUE_COUNT;
                }
                g += PIXEL_NIBBLE_VALUE_COUNT;
            }
            r += PIXEL_NIBBLE_VALUE_COUNT;
        }
    }
    return t;
}

RVA(0x0014f310, 0x297)
CShadeTable* CShadeTableCache::TintTable(COLORREF color) {
    CShadeTable* t = new CShadeTable;
    if (!t) {
        return NULL;
    }
    if (!t->Set(PIXEL16_VALUE_COUNT * sizeof(u16))) {
        delete t;
        return NULL;
    }

    m_arr.Add(t);
    u16* out = t->Lut16();
    i32 subb = 0;
    i32 subg = 0;
    i32 subr = 0;
    i32 cb = GetBValue(color);
    i32 cg = GetGValue(color);
    i32 cr = GetRValue(color);

    for (i32 level = PIXEL_NIBBLE_MASK; level > -1; level--) {
        for (i32 r = 0; r < PIXEL_NIBBLE_VALUE_COUNT; r++) {
            for (i32 g = 0; g < PIXEL_NIBBLE_VALUE_COUNT; g++) {
                for (i32 b = 0; b < PIXEL_NIBBLE_VALUE_COUNT; b++) {
                    u8 rn = static_cast<u8>(
                        ((r * level / PIXEL_NIBBLE_MASK) << PIXEL_NIBBLE_BITS)
                        + subr / PIXEL_NIBBLE_MASK
                    );
                    u8 gn = static_cast<u8>(
                        ((g * level / PIXEL_NIBBLE_MASK) << PIXEL_NIBBLE_BITS)
                        + subg / PIXEL_NIBBLE_MASK
                    );
                    u8 bn = static_cast<u8>(
                        ((b * level / PIXEL_NIBBLE_MASK) << PIXEL_NIBBLE_BITS)
                        + subb / PIXEL_NIBBLE_MASK
                    );
                    *out++ = PackPalEntry16(rn, gn, bn);
                }
            }
        }
        subr += cr;
        subg += cg;
        subb += cb;
    }
    return t;
}

RVA(0x0014f5b0, 0x10a)
CShadeTable* CShadeTableCache::Palette16Table(PALETTEENTRY* pal) {
    CShadeTable* t = new CShadeTable;
    if (!t) {
        return NULL;
    }
    if (!t->Set(PALETTE_ENTRY_COUNT * sizeof(u16))) {
        delete t;
        return NULL;
    }

    m_arr.Add(t);
    u16* out = t->Lut16();
    for (i32 i = 0; i < PALETTE_ENTRY_COUNT; i++) {
        *out++ = PackPalEntry16(pal[i].peRed, pal[i].peGreen, pal[i].peBlue);
    }
    return t;
}

RVA(0x0014f6c0, 0x1e1)
CShadeTable* CShadeTableCache::AddFromFile(CString name) {
    CShadeTable* t = new CShadeTable;
    m_arr.Add(t);
    if (!t->LoadFromFile(name)) {
        Remove(t);
        return NULL;
    }
    return t;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0014f8b0, 0x1b0)
CShadeTable* CShadeTableCache::AddFromBuffer(u8* data, i32 size) {
    CShadeTable* t = new CShadeTable;
    m_arr.Add(t);
    if (!t->LoadFromMem(data, size)) {
        Remove(t);
        return NULL;
    }
    return t;
}

RVA(0x0014fa60, 0xd7)
i32 __cdecl CShadeTableCache::CompareHue(const void* a, const void* b) {
    u8 ia = *static_cast<const u8*>(a);
    u8 ib = *static_cast<const u8*>(b);
    ColorHSV ha, hb;
    ha = RgbToHsv(RGB(s_pal[ia].peRed, s_pal[ia].peGreen, s_pal[ia].peBlue));
    hb = RgbToHsv(RGB(s_pal[ib].peRed, s_pal[ib].peGreen, s_pal[ib].peBlue));
    if (ha.m_h < hb.m_h) {
        return -1;
    }
    if (ha.m_h > hb.m_h) {
        return 1;
    }
    return 0;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0014fb40, 0x3e)
CShadeTable* CShadeTableCache::FindByKey(i32 key) {
    for (i32 i = 0; i < m_arr.GetSize(); i++) {
        if (m_arr[i]->m_key == key) {
            return m_arr[i];
        }
    }
    return NULL;
}

RVA(0x0014fb80, 0x68)
void CShadeTableCache::Remove(CShadeTable* t) {
    i32 n = m_arr.GetSize();
    for (i32 i = 0; i < n; i++) {
        if (m_arr[i] == t) {
            m_arr[i]->Free();
            delete m_arr[i];
            m_arr.RemoveAt(i);
            return;
        }
    }
}

RVA(0x0014fbf0, 0xcb)
i32 __cdecl CShadeTableCache::FindNearestColor(PALETTEENTRY* pal, u8 r, u8 g, u8 b) {
    i32 best = 0;
    i32 bestDist = SQR(r - pal->peRed) + SQR(g - pal->peGreen) + SQR(b - pal->peBlue);
    for (i32 i = 1; i < PALETTE_ENTRY_COUNT; i++) {
        i32 d = SQR(r - pal[i].peRed) + SQR(g - pal[i].peGreen) + SQR(b - pal[i].peBlue);
        if (d < bestDist) {
            bestDist = d;
            best = i;
        }
    }
    return best;
}

RVA(0x0014fcc0, 0x16d)
ColorHSV RgbToHsv(COLORREF color) {
    ColorHSV hsv;
    float v = static_cast<float>(max(max(GetRValue(color), GetGValue(color)), GetBValue(color)));
    float mn = static_cast<float>(min(min(GetRValue(color), GetGValue(color)), GetBValue(color)));
    float h;

    hsv.m_v = v;
    if (v == 0.0) {
        hsv.m_s = 0.0;
        hsv.m_h = 0.0;
    } else {
        float delta = v - mn;
        hsv.m_s = delta / v;
        if (delta == 0.0) {
            h = 0.0f;
        } else if (GetRValue(color) == v) {
            h = (GetGValue(color) - GetBValue(color)) / delta;
        } else if (GetGValue(color) == v) {
            h = (GetBValue(color) - GetRValue(color)) / delta + 2.0f;
        } else {
            h = (GetRValue(color) - GetGValue(color)) / delta + 4.0f;
        }
        h *= 60.0f;
        if (h < 0.0) {
            h += 360.0f;
        }
        hsv.m_h = h;
    }
    return hsv;
}

RVA_COMPGEN(0x0014fe30, 0x51, ??1?$CArray@PAUCShadeTable@@PAU1@@@UAE@XZ)
RVA_COMPGEN(0x0014fe90, 0x188, ?Serialize@?$CArray@PAUCShadeTable@@PAU1@@@UAEXAAVCArchive@@@Z)
RVA_COMPGEN(0x00150020, 0x1e, ??_G?$CArray@PAUCShadeTable@@PAU1@@@UAEPAXI@Z)
RVA_COMPGEN(0x00150040, 0x136, ?SetSize@?$CArray@PAUCShadeTable@@PAU1@@@QAEXHH@Z)
