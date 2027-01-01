#ifndef GRUNTZ_IO_FECMGR_H
#define GRUNTZ_IO_FECMGR_H

#include <rva.h>

#include <Enums.h>
#include <Ints.h>

GZ_ENUM_CONST_BEGIN(FecFormatSize)
    FEC_MAGIC_SIZE = 3,
    FEC_ENTRY_NAME_CAPACITY = 0x100,
    FEC_RANDOM_BYTE_MODULUS = 0xff,
    FEC_EVEN_NAME_SHIFT = 0x4f,
    FEC_ODD_NAME_SHIFT = 0x53,
    FEC_PADDING_BIAS = 0x2b8,
    FEC_PADDING_RANGE = 0x400,
    FEC_COPY_BUFFER_SIZE = 0x8000
GZ_ENUM_CONST_END(FecFormatSize)

struct FecEntry {
    u32 m_index;
    u16 m_nameLen;
    char m_name[FEC_ENTRY_NAME_CAPACITY];
    u16 m_padding;
    u32 m_fileSize;
};

struct FecArchiveHeader {
    u32 m_versionMajor;
    u32 m_versionMinor;
    u32 m_fileCount;
};

GZ_ENUM_CONST_BEGIN(FecFormatOffset)
    FEC_FILE_COUNT_OFFSET = FEC_MAGIC_SIZE + sizeof(u32) * 2,
    FEC_ENTRY_TABLE_OFFSET = FEC_MAGIC_SIZE + sizeof(FecArchiveHeader)
GZ_ENUM_CONST_END(FecFormatOffset)

class CFecMgr {
public:
    CFecMgr();
    ~CFecMgr();
    b32 Init();
    void Close();
    HFILE SeekFile(u32 idx);
    b32 CreateArchive(const char* name);
    b32 OpenArchive(const char* name);
    b32 CloseArchive();
    b32 AddFile(const char* name, b32* pCancel, void* pProgress);
    b32 ExtractArchive(const char* dir, b32* pCancel, void* pProgress);

    i32 Random();

    void EncodeName(const char* src, char* dst);
    void DecodeName(const char* src, char* dst, u16 len);

    b32 m_initialized;
    b32 m_readOpen;
    b32 m_writeOpen;
    FecArchiveHeader m_header;
    FecEntry m_entry;

    CFile m_file;
    u32 m_nextIndex;
    CDWordArray m_offsets;
    char m_copyBuf[FEC_COPY_BUFFER_SIZE];
};

inline CFecMgr::~CFecMgr() {
    Close();
}

#endif // GRUNTZ_IO_FECMGR_H
