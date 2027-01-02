#include <ShadeTable/StdAfx.h>

#include <rva.h>

#include <SafeDelete.h>
#include <ShadeTable/ShadeTableCache.h>

RVA(0x00150180, 0xd)
CShadeTable::CShadeTable() {
    m_alloc = false;
    m_size = 0;
    m_data = NULL;
}

RVA(0x00150190, 0xb)
CShadeTable::~CShadeTable() {
    if (m_alloc) {
        Free();
    }
}

RVA(0x001501a0, 0x44)
b32 CShadeTable::Set(u32 size, i32 key) {
    if (m_data) {
        delete[] m_data;
    }
    m_size = size;
    m_data = new u8[size];
    if (!m_data) {
        return false;
    }
    m_alloc = true;
    m_key = key;
    return true;
}

RVA(0x001501f0, 0x54)
b32 CShadeTable::ReadFrom(CFile* file, i32 key) {
    file->Read(&m_size, sizeof(m_size));
    if (!Set(m_size, key)) {
        return false;
    }
    file->Read(m_data, m_size);
    m_alloc = true;
    m_key = key;
    return true;
}

RVA(0x00150250, 0xd1)
b32 CShadeTable::LoadFromFile(CString path, i32 key) {
    CFile file;
    if (!file.Open(path, CFile::modeRead, NULL)) {
        return false;
    }
    b32 ok = ReadFrom(&file, key);
    file.Close();
    m_alloc = ok;
    m_key = key;
    return ok;
}

RVA(0x00150330, 0x87)
b32 CShadeTable::LoadFromMem(u8* buf, u32 len, i32 key) {
    CMemFile file(1024);
    file.Attach(buf, len);
    b32 ok = ReadFrom(&file, key);
    m_alloc = ok;
    m_key = key;
    return ok;
}

RVA(0x001503c0, 0x2e)
void CShadeTable::Free() {
    if (m_alloc) {
        SAFE_DELETE_ARRAY(m_data);
        m_size = 0;
    }
    m_alloc = false;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x001503f0, 0xdc)
b32 CShadeTable::SaveToFile(CString path) {
    CFile file;
    if (!file.Open(path, CFile::modeCreate | CFile::modeWrite, NULL)) {
        return false;
    }
    file.Write(&m_size, sizeof(m_size));
    file.Write(m_data, m_size);
    file.Close();
    return true;
}
