#include <StdAfx.h>

#include <rva.h>

#include <DDrawMgr/DirPal.h>
#include <Gruntz/FileStream.h>
#include <Image/ImagePaletteNode.h>
#include <Image/ImagePool.h>
#include <Ints.h>

RVA(0x00177480, 0x169)
i32 CDibPal::InitBmp(const char* path, u32 flags) {
    CFile f;
    if (f.Open(path, CFile::modeRead, NULL) == false) {
        return 0;
    }

    char fileHdr[14];
    if (f.Read(fileHdr, sizeof(fileHdr)) == 0) {
        return 0;
    }
    char infoHdr[40];
    if (f.Read(infoHdr, sizeof(infoHdr)) == 0) {
        return 0;
    }
    u8 raw[0x400];
    if (f.Read(raw, sizeof(raw)) == 0) {
        return 0;
    }

    Palette256 out;
    for (i32 i = 0; i < static_cast<i32>(sizeof(raw)); i += 4) {
        out.m_bytes[i + 0] = raw[i + 2];
        out.m_bytes[i + 1] = raw[i + 1];
        out.m_bytes[i + 2] = raw[i + 0];
        out.m_bytes[i + 3] = 0;
    }
    return Init(out.m_entries, flags);
}

RVA(0x001775f0, 0x62)
i32 CDibPal::InitRes(const char* resourceName, u32 flags) {
    HINSTANCE mod = CDibMgr::GetGlobalInstanceHandle();
    if (!mod) {
        return 0;
    }
    HRSRC hRsrc = FindResourceA(mod, resourceName, "PALETTE");
    if (!hRsrc) {
        return 0;
    }
    HGLOBAL hRes = LoadResource(mod, hRsrc);
    if (!hRes) {
        return 0;
    }
    u8* data = static_cast<u8*>(LockResource(hRes));
    if (!data) {
        return 0;
    }
    return Init(data, flags);
}
