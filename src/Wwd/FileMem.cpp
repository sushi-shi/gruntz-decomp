#include <Wwd/StdAfx.h>

#include <rva.h>

#include <Wwd/Archiver.h>

RVA(0x00165e30, 0x27)
b32 CArchiver::SetName(const char* name, i32 mode, i32 option) {
    m_name = name;
    m_mode = mode;
    m_option = option;
    return true;
}

RVA(0x00165e60, 0x82)
b32 CFileArchiver::Open() {
    if (m_name.IsEmpty()) {
        return false;
    }

    if (IsReading()) {
        CFile* file = &m_file;
        if (!file->Open(m_name, CFile::modeRead, NULL)) {
            return false;
        }
        m_length = file->GetLength();
        m_offset = 0;
        return true;
    }

    CFile* file = &m_file;
    if (!file->Open(m_name, CFile::modeCreate | CFile::modeWrite, NULL)) {
        return false;
    }
    m_length = 0;
    m_offset = 0;
    return true;
}

RVA(0x00165ef0, 0xf)
b32 CFileArchiver::Close() {
    CFile* file = &m_file;
    file->Close();
    return true;
}

RVA(0x00165f00, 0x48)
b32 CFileArchiver::Read(void* buf, i32 n) {
    if (buf == NULL) {
        return false;
    }
    if (n == 0) {
        return false;
    }
    CFile* file = &m_file;
    if (file->Read(buf, n) != static_cast<u32>(n)) {
        return false;
    }
    m_offset += n;
    return true;
}

RVA(0x00165f50, 0x45)
b32 CFileArchiver::Write(const void* buf, i32 n) {
    if (buf == NULL) {
        return false;
    }
    if (n == 0) {
        return false;
    }
    CFile* file = &m_file;
    file->Write(buf, n);
    m_length += n;
    m_offset += n;
    return true;
}
