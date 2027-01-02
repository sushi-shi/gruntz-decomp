#include <SmackMgr/StdAfx.h>

#include <rva.h>

#include <SmackMgr/FecMgr.h>

#include <Ints.h>

#include <direct.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

RVA(0x0017b510, 0x55)
b32 CFecMgr::Init() {
    if (m_initialized) {
        return false;
    }
    m_readOpen = false;
    m_writeOpen = false;
    m_offsets.RemoveAll();
    memset(&m_header, 0, sizeof(m_header));
    memset(&m_entry, 0, sizeof(m_entry));
    m_nextIndex = 0;
    m_initialized = true;
    return true;
}

RVA(0x0017b570, 0x24)
void CFecMgr::Close() {
    if (!m_initialized) {
        return;
    }
    CloseArchive();
    m_offsets.RemoveAll();
    m_initialized = false;
}

RVA(0x0017b5a0, 0x48)
b32 CFecMgr::CloseArchive() {
    if (m_initialized && (m_readOpen || m_writeOpen)) {
        m_file.Close();
        m_readOpen = false;
        m_writeOpen = false;
        m_nextIndex = 0;
        return true;
    }
    return false;
}

RVA(0x0017b5f0, 0x249)
b32 CFecMgr::OpenArchive(const char* name) {
    if (name == NULL) {
        return false;
    }
    if (m_readOpen) {
        return false;
    }
    if (!m_initialized) {
        return false;
    }
    if (!m_file.Open(name, CFile::modeRead)) {
        return false;
    }
    m_readOpen = true;

    char magic[FEC_MAGIC_SIZE];
    if (m_file.Read(magic, sizeof(magic)) != sizeof(magic)) {
        CloseArchive();
        return false;
    }
    if (magic[0] != 'F' || magic[1] != 'E' || magic[2] != 'C') {
        CloseArchive();
        return false;
    }
    if (m_file.Read(&m_header, sizeof(m_header)) != sizeof(m_header)) {
        CloseArchive();
        return false;
    }

    char buf[256];
    // Retail bug: a path of more than 238 characters runs over buf, which nobody reads.
    sprintf(buf, "Opened FEC File %s\n", name);
    sprintf(
        buf,
        "FEC File Version: %d.%d\nNumber of Files: %d\n",
        m_header.m_versionMajor,
        m_header.m_versionMinor,
        m_header.m_fileCount
    );

    if (m_file.Read(&m_entry, sizeof(m_entry)) != sizeof(m_entry)) {
        CloseArchive();
        return false;
    }
    if (m_file.Seek(m_entry.m_padding - FEC_PADDING_BIAS, CFile::current)
        != FEC_ENTRY_TABLE_OFFSET + sizeof(m_entry) + m_entry.m_padding - FEC_PADDING_BIAS) {
        CloseArchive();
        return false;
    }
    m_offsets.Add(FEC_ENTRY_TABLE_OFFSET + sizeof(m_entry) + m_entry.m_padding - FEC_PADDING_BIAS);

    for (u16 i = 1; i < m_header.m_fileCount; i++) {
        if (m_file.Seek(m_entry.m_fileSize, CFile::current)
            != m_offsets[i - 1] + m_entry.m_fileSize) {
            CloseArchive();
            return false;
        }
        u32 fileSize = m_entry.m_fileSize;
        memset(&m_entry, 0, sizeof(m_entry));
        if (m_file.Read(&m_entry, sizeof(m_entry)) != sizeof(m_entry)) {
            CloseArchive();
            return false;
        }
        if (m_file.Seek(m_entry.m_padding - FEC_PADDING_BIAS, CFile::current)
            != m_offsets[i - 1] + fileSize + sizeof(m_entry) + m_entry.m_padding
                   - FEC_PADDING_BIAS) {
            CloseArchive();
            return false;
        }
        m_offsets.Add(
            m_offsets[i - 1] + fileSize + sizeof(m_entry) + m_entry.m_padding - FEC_PADDING_BIAS
        );
    }
    return true;
}

RVA(0x0017b840, 0x53)
HFILE CFecMgr::SeekFile(u32 idx) {
    if (m_readOpen && m_initialized && idx <= m_header.m_fileCount && idx != 0) {
        if (m_file.Seek(m_offsets[idx - 1], CFile::begin) == m_offsets[idx - 1]) {
            return m_file;
        }
    }
    return 0;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0017b8a0, 0xa2)
b32 CFecMgr::CreateArchive(const char* name) {
    if (name != NULL && !m_writeOpen && m_initialized
        && m_file.Open(name, CFile::modeCreate | CFile::modeReadWrite)) {
        m_writeOpen = true;

        char magic[FEC_MAGIC_SIZE];
        magic[0] = 'F';
        magic[1] = 'E';
        magic[2] = 'C';
        m_file.Write(magic, sizeof(magic));

        memset(&m_header, 0, sizeof(m_header));
        m_header.m_fileCount = 0;
        m_header.m_versionMajor = 1;
        m_header.m_versionMinor = 1;
        m_file.Write(&m_header, sizeof(m_header));
        m_file.Flush();
        return true;
    }
    return false;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0017b950, 0x380)
b32 CFecMgr::AddFile(const char* name, b32* pCancel, void* pProgress) {
    i32 i;
    MSG msg;
    if (!m_writeOpen || !m_initialized) {
        return false;
    }

    CFile file;
    if (!file.Open(name, CFile::modeRead)) {
        return false;
    }

    m_nextIndex++;

    CString base = name;
    i32 slash = base.ReverseFind('\\');
    if (slash != -1) {
        base = base.Right(base.GetLength() - slash - 1);
    }

    memset(&m_entry, 0, sizeof(m_entry));
    m_entry.m_index = m_nextIndex;
    m_entry.m_nameLen = base.GetLength();

    char* enc = new char[base.GetLength() + 1];
    EncodeName(base, enc);
    memcpy(m_entry.m_name, enc, base.GetLength());
    delete[] enc;

    for (i = base.GetLength(); i < FEC_ENTRY_NAME_CAPACITY; i++) {
        memset(&m_entry.m_name[i], static_cast<u8>(Random() % FEC_RANDOM_BYTE_MODULUS), 1);
    }

    m_entry.m_padding = Random() % FEC_PADDING_RANGE + FEC_PADDING_BIAS;
    // SeekToEnd introduces virtual dispatch instead of the direct CFile call.
    m_entry.m_fileSize = file.Seek(0, CFile::end);
    if (file.Seek(0, CFile::begin) != 0) {
        m_nextIndex--;
        return false;
    }

    m_file.Seek(0, CFile::end);
    m_file.Write(&m_entry, sizeof(m_entry));

    char* pad = new char[m_entry.m_padding - FEC_PADDING_BIAS];
    for (i = 0; i < m_entry.m_padding - FEC_PADDING_BIAS; i++) {
        pad[i] = Random() % FEC_RANDOM_BYTE_MODULUS;
    }
    m_file.Write(pad, m_entry.m_padding - FEC_PADDING_BIAS);
    delete[] pad;

    memset(m_copyBuf, 0, sizeof(m_copyBuf));
    b32 done = false;
    u32 copied = 0;
    while (!done) {
        if (pProgress != NULL) {
            if (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {
                TranslateMessage(&msg);
                DispatchMessage(&msg);
            }
        }

        if (*pCancel) {
            // Retail bug: the entry stays half written in the archive, and m_nextIndex is not taken
            // back as above.
            return false;
        }
        u32 chunk;
        if (copied + sizeof(m_copyBuf) > m_entry.m_fileSize) {
            chunk = m_entry.m_fileSize - copied;
        } else {
            chunk = sizeof(m_copyBuf);
        }
        file.Read(m_copyBuf, chunk);
        m_file.Write(m_copyBuf, chunk);
        copied += chunk;
        if (copied == m_entry.m_fileSize) {
            done = true;
        }
    }

    m_file.Seek(FEC_FILE_COUNT_OFFSET, CFile::begin);
    m_file.Write(&m_nextIndex, sizeof(m_nextIndex));
    m_file.Flush();
    return true;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0017bcd0, 0x28b)
b32 CFecMgr::ExtractArchive(const char* dir, b32* pCancel, void* pProgress) {
    if (!m_readOpen || !m_initialized) {
        return false;
    }
    if (m_header.m_versionMajor == 1 && m_header.m_versionMinor == 0) {
        return false;
    }

    char cwd[_MAX_PATH];
    if (_getcwd(cwd, sizeof(cwd)) == NULL) {
        return false;
    }
    if (_chdir(dir) != 0) {
        return false;
    }

    CFile file;
    m_file.Seek(FEC_ENTRY_TABLE_OFFSET, CFile::begin);

    for (u16 i = 0; i < m_header.m_fileCount; i++) {
        if (m_file.Read(&m_entry, sizeof(m_entry)) != sizeof(m_entry)) {
            _chdir(cwd);
            return false;
        }
        char decoded[FEC_ENTRY_NAME_CAPACITY];
        DecodeName(m_entry.m_name, decoded, m_entry.m_nameLen);
        if (!file.Open(decoded, CFile::modeCreate | CFile::modeReadWrite)) {
            _chdir(cwd);
            return false;
        }
        if (m_file.Seek(m_offsets[i], CFile::begin) != m_offsets[i]) {
            _chdir(cwd);
            return false;
        }
        b32 done = false;
        u32 copied = 0;
        while (!done) {
            if (pProgress != NULL) {
                MSG msg;
                if (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {
                    TranslateMessage(&msg);
                    DispatchMessage(&msg);
                }
            }
            if (*pCancel) {
                // Retail bug: the working directory is not put back to cwd as on the other ways
                // out.
                return false;
            }
            u32 chunk;
            if (copied + sizeof(m_copyBuf) > m_entry.m_fileSize) {
                chunk = m_entry.m_fileSize - copied;
            } else {
                chunk = sizeof(m_copyBuf);
            }
            m_file.Read(m_copyBuf, chunk);
            file.Write(m_copyBuf, chunk);
            copied += chunk;
            if (copied == m_entry.m_fileSize) {
                done = true;
            }
        }
        file.Flush();
        file.Close();
    }

    _chdir(cwd);
    return true;
}

RVA(0x0017bf60, 0x5)
i32 CFecMgr::Random() {
    return rand();
}

RVA(0x0017bf70, 0x65)
void CFecMgr::EncodeName(const char* src, char* dst) {
    for (u16 i = 0; i < strlen(src); i++) {
        if (i % 2 == 0) {
            dst[i] = src[i] + FEC_EVEN_NAME_SHIFT;
        } else {
            dst[i] = src[i] + FEC_ODD_NAME_SHIFT;
        }
    }
}

RVA(0x0017bfe0, 0x5d)
void CFecMgr::DecodeName(const char* src, char* dst, u16 len) {
    for (u16 i = 0; i < len; i++) {
        if (i % 2 == 0) {
            dst[i] = src[i] - FEC_EVEN_NAME_SHIFT;
        } else {
            dst[i] = src[i] - FEC_ODD_NAME_SHIFT;
        }
    }
    dst[len] = '\0';
}
