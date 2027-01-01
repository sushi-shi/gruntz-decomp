#ifndef SRC_IO_FILEMEM_H
#define SRC_IO_FILEMEM_H

#include <rva.h>

#include <Enums.h>
#include <Gruntz/FileStream.h>
#include <Ints.h>

class CArchiver {
public:
    RVA(0x00157850, 0x54)
    CArchiver() {
        m_option = 0;
        m_mode = 0;
        m_name.Empty();
    }
    virtual ~CArchiver() {
        Close();
    }
    virtual i32 SetName(const char* name, i32 mode, i32 option);
    RVA(0x00157910, 0x5)
    virtual void Close() {
        Reset();
    }

    virtual void Reset();
    RVA(0x00157920, 0x20)
    virtual CString GetName() {
        return m_name;
    }
    virtual i32 GetLength() = 0;
    virtual i32 GetOffset() = 0;
    RVA(0x00157940, 0x4)
    virtual i32 WantRead() {
        return m_mode;
    }
    RVA(0x00157950, 0xb)
    virtual i32 WantCreate() {
        return m_mode == 0;
    }
    virtual i32 Open() = 0;
    virtual i32 Ready() = 0;
    virtual i32 Read(void* buf, i32 n) = 0;
    virtual i32 Write(const void* buf, i32 n) = 0;

    i32 m_option;
    i32 m_mode;
    CString m_name;
};

class CFileMem : public CArchiver {
public:
    CFileMem() {
        Reset();
    }
    virtual ~CFileMem() OVERRIDE {
        Close();
    }
    virtual void Close() OVERRIDE;
    virtual void Reset() OVERRIDE;
    RVA(0x00157a00, 0x4)
    virtual i32 GetLength() OVERRIDE {
        return m_length;
    }
    RVA(0x00157a10, 0x4)
    virtual i32 GetOffset() OVERRIDE {
        return m_offset;
    }
    virtual i32 Open() OVERRIDE;
    virtual i32 Ready() OVERRIDE;
    virtual i32 Read(void* buf, i32 n) OVERRIDE;
    virtual i32 Write(const void* buf, i32 n) OVERRIDE;

    CFile m_file;
    i32 m_length;
    i32 m_offset;
};

RVA(0x00157a40, 0x10)
inline void CArchiver::Reset() {
    m_option = 0;
    m_mode = 0;
    m_name.Empty();
}

RVA(0x00157a50, 0x16)
inline void CFileMem::Reset() {
    m_length = 0;
    m_offset = 0;
    m_option = 0;
    m_mode = 0;
    m_name.Empty();
}

RVA(0x00157a70, 0x5)
inline void CFileMem::Close() {
    Reset();
}

#endif // SRC_IO_FILEMEM_H
