#ifndef RezFile_H
#define RezFile_H

#include <rva.h>

#include <Lith/lith.h>

// forward classes
class CRezMgr;
class CBaseRezFile;
class CRezFileSingleFile;

// CBaseRezFileList

class CBaseRezFileList : public CVirtBaseList {
public:
    CBaseRezFile* GetFirst() {
        return (CBaseRezFile*)CVirtBaseList::GetFirst();
    };
    CBaseRezFile* GetLast() {
        return (CBaseRezFile*)CVirtBaseList::GetLast();
    };
    void VirtualFoo() OVERRIDE;
};

// CRezFileSingleFileList

class CRezFileSingleFileList : public CVirtBaseList {
public:
    CRezFileSingleFile* GetFirst() {
        return (CRezFileSingleFile*)CVirtBaseList::GetFirst();
    };
    CRezFileSingleFile* GetLast() {
        return (CRezFileSingleFile*)CVirtBaseList::GetLast();
    };
    void VirtualFoo() OVERRIDE;
};

// CBaseRezFile

class CBaseRezFile : public CVirtBaseListItem {
public:
    CBaseRezFile(CRezMgr* pRezMgr);
    virtual ~CBaseRezFile();
    virtual DWORD Read(DWORD nItemPos, DWORD nItemOffset, DWORD nSize, void* pData) = 0;
    virtual DWORD Write(DWORD nItemPos, DWORD nItemOffset, DWORD nSize, void* pData) = 0;
    virtual BOOL Open(const char* sFileName, BOOL bReadOnly, BOOL bCreateNew) = 0;
    virtual BOOL Close() = 0;
    virtual BOOL Flush() = 0;
    virtual BOOL VerifyFileOpen() = 0;
    CBaseRezFile* Next() {
        return (CBaseRezFile*)CVirtBaseListItem::Next();
    };
    void VirtualFoo() OVERRIDE;

protected:
    CRezMgr* m_pRezMgr;
};

// CRezFile

class CRezFile : public CBaseRezFile {
public:
    CRezFile(CRezMgr* pRezMgr);
    ~CRezFile() OVERRIDE;
    virtual DWORD Read(DWORD nItemPos, DWORD nItemOffset, DWORD nSize, void* pData) OVERRIDE;
    virtual DWORD Write(DWORD nItemPos, DWORD nItemOffset, DWORD nSize, void* pData) OVERRIDE;
    virtual BOOL Open(const char* sFileName, BOOL bReadOnly, BOOL bCreateNew) OVERRIDE;
    virtual BOOL Close() OVERRIDE;
    virtual BOOL Flush() OVERRIDE;
    virtual BOOL VerifyFileOpen() OVERRIDE;

private:
    FILE* m_pFile;
    char* m_sFileName;
    BOOL m_bReadOnly;
    BOOL m_bCreateNew;
    DWORD m_nLastSeekPos;
};

// CRezFileDirectory

class CRezFileDirectoryEmulation : public CBaseRezFile {
public:
    CRezFileDirectoryEmulation(CRezMgr* pRezMgr, int nMaxOpenFiles);
    ~CRezFileDirectoryEmulation() OVERRIDE;
    virtual DWORD Read(DWORD nItemPos, DWORD nItemOffset, DWORD nSize, void* pData) OVERRIDE;
    virtual DWORD Write(DWORD nItemPos, DWORD nItemOffset, DWORD nSize, void* pData) OVERRIDE;
    virtual BOOL Open(const char* sFileName, BOOL bReadOnly, BOOL bCreateNew) OVERRIDE;
    virtual BOOL Close() OVERRIDE;
    virtual BOOL Flush() OVERRIDE;
    virtual BOOL VerifyFileOpen() OVERRIDE;

private:
    friend class CRezFileSingleFile;
    CRezFileSingleFileList lstOpenFiles;
    CRezFileSingleFileList lstClosedFiles;
    int m_nNumOpenFiles;
    int m_nMaxOpenFiles;
    BOOL m_bReadOnly;
    BOOL m_bCreateNew;
};

// CRezFileSingleFile

class CRezFileSingleFile : public CBaseRezFile {
public:
    CRezFileSingleFile(
        CRezMgr* pRezMgr,
        const char* sFileName,
        CRezFileDirectoryEmulation* pDirEmulation
    );
    ~CRezFileSingleFile() OVERRIDE;
    virtual DWORD Read(DWORD nItemPos, DWORD nItemOffset, DWORD nSize, void* pData) OVERRIDE;
    virtual DWORD Write(DWORD nItemPos, DWORD nItemOffset, DWORD nSize, void* pData) OVERRIDE;
    virtual BOOL Open(const char* sFileName, BOOL bReadOnly, BOOL bCreateNew) OVERRIDE;
    virtual BOOL Close() OVERRIDE;
    virtual BOOL Flush() OVERRIDE;
    virtual BOOL VerifyFileOpen() OVERRIDE;
    void VirtualFoo() OVERRIDE;

private:
    friend class CRezFileDirectoryEmulation;
    BOOL ReallyOpen();
    BOOL ReallyClose();
    char* m_sFileName;
    FILE* m_pFile;
    CRezFileDirectoryEmulation* m_pDirEmulation;
};

#endif
