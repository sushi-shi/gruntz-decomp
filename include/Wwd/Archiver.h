#ifndef GRUNTZ_WWD_ARCHIVER_H
#define GRUNTZ_WWD_ARCHIVER_H

#include <rva.h>

#include <Enums.h>
#include <Ints.h>

GZ_ENUM_CONST_BEGIN(ArchiverMode)
    ARCHIVER_WRITE = 0,
    ARCHIVER_READ = 1
GZ_ENUM_CONST_END(ArchiverMode)

class CArchiver {
public:
    RVA(0x00157850, 0x54)
    CArchiver() {
        m_option = 0;
        m_mode = ARCHIVER_WRITE;
        m_name.Empty();
    }
    virtual ~CArchiver() {
        Term();
    }
    virtual i32 SetName(const char* name, i32 mode, i32 option);
    RVA(0x00157910, 0x5)
    virtual void Term() {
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
    virtual i32 IsReading() {
        return m_mode;
    }
    RVA(0x00157950, 0xb)
    virtual i32 IsWriting() {
        return m_mode == ARCHIVER_WRITE;
    }
    virtual i32 Open() = 0;
    virtual i32 Close() = 0;
    virtual i32 Read(void* buf, i32 n) = 0;
    virtual i32 Write(const void* buf, i32 n) = 0;

    i32 m_option;
    i32 m_mode;
    CString m_name;
};

class CFileArchiver : public CArchiver {
public:
    CFileArchiver() {
        Reset();
    }
    virtual ~CFileArchiver() OVERRIDE {
        Term();
    }
    virtual void Term() OVERRIDE;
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
    virtual i32 Close() OVERRIDE;
    virtual i32 Read(void* buf, i32 n) OVERRIDE;
    virtual i32 Write(const void* buf, i32 n) OVERRIDE;

    CFile m_file;
    i32 m_length;
    i32 m_offset;
};

RVA(0x00157a40, 0x10)
inline void CArchiver::Reset() {
    m_option = 0;
    m_mode = ARCHIVER_WRITE;
    m_name.Empty();
}

RVA(0x00157a50, 0x16)
inline void CFileArchiver::Reset() {
    m_length = 0;
    m_offset = 0;
    m_option = 0;
    m_mode = ARCHIVER_WRITE;
    m_name.Empty();
}

RVA(0x00157a70, 0x5)
inline void CFileArchiver::Term() {
    Reset();
}

#endif // GRUNTZ_WWD_ARCHIVER_H
