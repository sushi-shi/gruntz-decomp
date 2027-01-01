#include <StdAfx.h>

#include <rva.h>

#include <Font/Font.h>

#include <SafeDelete.h>

RVA(0x00179700, 0x10)
Font::Font() {
    m_glyphBitmaps = NULL;
    m_glyphSizes = NULL;
    m_storageAllocated = false;
    m_glyphCount = 0;
}

RVA(0x00179710, 0x5)
Font::~Font() {
    FreeMemory();
}

RVA(0x00179720, 0x87)
b32 Font::AllocateMemory(i32 glyphCount) {
    FreeMemory();

    m_glyphCount = glyphCount;
    if (glyphCount < 1) {
        return false;
    }

    m_glyphBitmaps = new u8*[m_glyphCount];
    m_glyphSizes = new CSize[m_glyphCount];

    for (i32 i = 0; i < m_glyphCount; i++) {
        m_glyphBitmaps[i] = NULL;
        m_glyphSizes[i] = CSize(0, 0);
    }

    m_maxHeight = 0;
    m_storageAllocated = true;
    return true;
}

RVA(0x001797b0, 0x71)
void Font::FreeMemory() {
    if (m_storageAllocated) {
        for (i32 i = 0; i < m_glyphCount; i++) {
            if (m_glyphBitmaps[i]) {
                delete[] m_glyphBitmaps[i];
                m_glyphBitmaps[i] = NULL;
            }
        }
        delete[] m_glyphBitmaps;
        m_glyphBitmaps = NULL;
        SAFE_DELETE_ARRAY(m_glyphSizes);
        m_glyphCount = 0;
        m_storageAllocated = false;
    }
}

RVA(0x00179830, 0x1b1)
b32 Font::LoadFont(CString szFileName) {
    FreeMemory();

    CFile file;
    if (!file.Open(szFileName, CFile::modeRead)) {
        return false;
    }

    CArchive ar(&file, CArchive::load);

    ar >> m_glyphCount;
    AllocateMemory(m_glyphCount);

    for (i32 i = 0; i < m_glyphCount; i++) {
        ar.Read(&m_glyphSizes[i], sizeof(CSize));
        m_glyphBitmaps[i] = new u8[m_glyphSizes[i].cx * m_glyphSizes[i].cy];
        ar.Read(m_glyphBitmaps[i], m_glyphSizes[i].cx * m_glyphSizes[i].cy);
    }

    ar.Close();
    file.Close();

    i32 maxHeight = 0;
    for (i32 j = 0; j < m_glyphCount; j++) {
        maxHeight = max(maxHeight, m_glyphSizes[j].cy);
    }
    m_maxHeight = maxHeight;

    return true;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x001799f0, 0x16d)
b32 Font::SaveFont(CString szFileName) {
    CFile file;
    if (!file.Open(szFileName, CFile::modeCreate | CFile::modeWrite)) {
        return false;
    }

    CArchive ar(&file, CArchive::store);

    ar << m_glyphCount;

    for (i32 i = 0; i < m_glyphCount; i++) {
        CSize glyphSize = m_glyphSizes[i];
        ar.Write(&glyphSize, sizeof(CSize));
        ar.Write(m_glyphBitmaps[i], m_glyphSizes[i].cx * m_glyphSizes[i].cy);
    }

    ar.Close();
    file.Close();

    return true;
}

RVA(0x00179b60, 0x12)
u8*& Font::GetGlyphBitmap(u8 character) {
    return m_glyphBitmaps[character];
}

RVA(0x00179b80, 0x22)
CSize Font::GetGlyphSize(u8 character) {
    return m_glyphSizes[character];
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00179bb0, 0x1e)
void Font::SetGlyphSize(u8 character, CSize glyphSize) {
    m_glyphSizes[character] = glyphSize;
}

RVA(0x00179bd0, 0x4)
i32 Font::GetMaxHeight() {
    return m_maxHeight;
}
