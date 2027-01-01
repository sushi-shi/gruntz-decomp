#include <RezMgr/StdAfx.h>

#include <rva.h>

#include <RezMgr/rezmgr.h>

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

// CBaseRezFileList

RVA(0x0013c4c0, 0x1)
void CBaseRezFileList::VirtualFoo() {};

// CRezFileSingleFileList

RVA(0x0013c4d0, 0x1)
void CRezFileSingleFileList::VirtualFoo() {};

// CBaseRezFile

RVA(0x0013c4e0, 0x12)
CBaseRezFile::CBaseRezFile(CRezMgr* pRezMgr) {
    ASSERT(pRezMgr != NULL);
    m_pRezMgr = pRezMgr;
};

RVA_COMPGEN(0x0013c500, 0x1e, ??_GCBaseRezFile@@UAEPAXI@Z)
RVA(0x0013c520, 0xe)
CBaseRezFile::~CBaseRezFile() {
    m_pRezMgr = NULL;
};

RVA(0x0013c530, 0x1)
void CBaseRezFile::VirtualFoo() {};

// CRezFile

RVA(0x0013c540, 0x28)
CRezFile::CRezFile(CRezMgr* pRezMgr) : CBaseRezFile(pRezMgr) {
    ASSERT(pRezMgr != NULL);
    m_pFile = NULL;
    m_sFileName = NULL;
    m_nLastSeekPos = 0xFFFFFFFF;
};

RVA_COMPGEN(0x0013c570, 0x1e, ??_GCRezFile@@UAEPAXI@Z)
RVA(0x0013c590, 0x66)
CRezFile::~CRezFile() {
    if (m_pFile != NULL) {
        Close();
    }
    if (m_sFileName != NULL) {
        delete[] m_sFileName;
    }
};

RVA(0x0013c600, 0xbd)
DWORD CRezFile::Read(DWORD nItemPos, DWORD nItemOffset, DWORD nSize, void* pData) {
    ASSERT(m_pFile != NULL);
    ASSERT(pData != NULL);
    ASSERT(m_pRezMgr != NULL);

    // if size is zero just return
    if (nSize <= 0) {
        return 0;
    }

    DWORD nSeekPos = nItemPos + nItemOffset;
    if (m_nLastSeekPos != nSeekPos) {
        while (fseek(m_pFile, nSeekPos, SEEK_SET) != 0) {
            if (!m_pRezMgr->DiskError()) {
                m_nLastSeekPos = 0xFFFFFFFF;
                ASSERT(FALSE); // Seek Failed!
                return 0;
            }
        }
    }

    DWORD nRetVal;
    while ((nRetVal = fread(pData, 1, nSize, m_pFile)) != nSize) {
        if (!m_pRezMgr->DiskError()) {
            m_nLastSeekPos = 0xFFFFFFFF;
            ASSERT(FALSE); // Read Failed!
            return 0;
        };
    };

    m_nLastSeekPos = nSeekPos + nRetVal;

    return nRetVal;
};

RVA(0x0013c6c0, 0x97)
DWORD CRezFile::Write(DWORD nItemPos, DWORD nItemOffset, DWORD nSize, void* pData) {
    ASSERT(m_pFile != NULL);
    ASSERT(pData != NULL);
    ASSERT(m_bReadOnly != TRUE);
    ASSERT(m_pRezMgr != NULL);

    m_nLastSeekPos = 0xFFFFFFFF;

    // if size is zero just return
    if (nSize <= 0) {
        return 0;
    }

    while (fseek(m_pFile, nItemPos + nItemOffset, SEEK_SET) != 0) {
        if (!m_pRezMgr->DiskError()) {
            ASSERT(FALSE); // Seek Failed!
            return 0;
        }
    }

    DWORD nRetVal;
    while ((nRetVal = fwrite(pData, 1, nSize, m_pFile)) != nSize) {
        if (!m_pRezMgr->DiskError()) {
            ASSERT(FALSE); // Write Failed!
            return 0;
        };
    };

    return nRetVal;
};

RVA(0x0013c760, 0xc1)
BOOL CRezFile::Open(const char* sFileName, BOOL bReadOnly, BOOL bCreateNew) {
    do {
        if (bCreateNew) {
            if (bReadOnly) {
                return FALSE;
            } else {
                m_pFile = fopen(sFileName, "w+b");
            }
        } else {
            if (bReadOnly) {
                m_pFile = fopen(sFileName, "rb");
            } else {
                m_pFile = fopen(sFileName, "r+b");
            }
        }
        if (m_pFile == NULL) {
            if (!m_pRezMgr->DiskError()) {
                return FALSE;
            }
        }
    } while (m_pFile == NULL);
    m_bReadOnly = bReadOnly;

    if (m_sFileName != NULL) {
        delete[] m_sFileName;
    }

    m_sFileName = new char[strlen(sFileName) + 1];

    if (m_sFileName != NULL) {
        strcpy(m_sFileName, sFileName);
    }

    m_nLastSeekPos = 0xFFFFFFFF;
    return TRUE;
};

RVA(0x0013c830, 0x63)
BOOL CRezFile::Close() {
    ASSERT(m_pRezMgr != NULL);
    BOOL bRetVal;
    int nCheck;
    if (m_pFile != NULL) {
        do {
            nCheck = fclose(m_pFile);
            if (nCheck == 0) {
                bRetVal = TRUE;
            } else {
                bRetVal = FALSE;
                if (!m_pRezMgr->DiskError()) {
                    return FALSE;
                }
            }
        } while (bRetVal == FALSE);
    } else {
        return FALSE;
    }
    m_pFile = NULL;
    if (m_sFileName != NULL) {
        delete[] m_sFileName;
    }
    m_sFileName = NULL;
    m_nLastSeekPos = 0xFFFFFFFF;
    return bRetVal;
};

RVA(0x0013c8a0, 0x45)
BOOL CRezFile::Flush() {
    ASSERT(m_pFile != NULL);
    ASSERT(m_pRezMgr != NULL);
    m_nLastSeekPos = 0xFFFFFFFF;
    if (m_pFile != NULL) {
        BOOL bRetVal;
        int nCheck;
        do {
            nCheck = fflush(m_pFile);
            if (nCheck == 0) {
                bRetVal = TRUE;
            } else {
                bRetVal = FALSE;
                if (!m_pRezMgr->DiskError()) {
                    return FALSE;
                }
            }
        } while (bRetVal == FALSE);
        return bRetVal;
    } else {
        return FALSE;
    }
};

RVA(0x0013c8f0, 0x41)
BOOL CRezFile::VerifyFileOpen() {
    m_nLastSeekPos = 0xFFFFFFFF;

    // check if the files is even supposed to be open
    if (m_pFile == NULL) {
        return FALSE;
    }

    // test to see if the file is open
    if (ftell(m_pFile) != -1L) {
        return TRUE;
    } else {

        // try to open the file again
        if (!Open(m_sFileName, m_bReadOnly, FALSE)) {
            return FALSE;
        }
    }

    return TRUE;
};

// CRezFileDirectory

RVA(0x0013c940, 0x46)
CRezFileDirectoryEmulation::CRezFileDirectoryEmulation(CRezMgr* pRezMgr, int nMaxOpenFiles)
    : CBaseRezFile(pRezMgr) {
    ASSERT(nMaxOpenFiles > 0);
    m_nNumOpenFiles = 0;
    m_nMaxOpenFiles = nMaxOpenFiles;
    m_bReadOnly = TRUE;
    m_bCreateNew = FALSE;
};

RVA_COMPGEN(0x0013c990, 0x1e, ??_GCRezFileDirectoryEmulation@@UAEPAXI@Z)
RVA(0x0013c9b0, 0x7f)
CRezFileDirectoryEmulation::~CRezFileDirectoryEmulation() {
    CRezFileSingleFile* pItm;

    // delete all the open single files
    while ((pItm = lstOpenFiles.GetFirst()) != NULL) {
        delete pItm;
    };

    // delete all the closed single files
    while ((pItm = lstClosedFiles.GetFirst()) != NULL) {
        delete pItm;
    };
};

RVA_COMPGEN(0x0013ca30, 0x7, ??1CRezFileSingleFileList@@QAE@XZ)
RVA(0x0013ca40, 0x5)
DWORD CRezFileDirectoryEmulation::Read(
    DWORD nItemPos,
    DWORD nItemOffset,
    DWORD nSize,
    void* pData
) {
    ASSERT(FALSE); // this should never be called!
    return 0;
};

RVA(0x0013ca50, 0x5)
DWORD CRezFileDirectoryEmulation::Write(
    DWORD nItemPos,
    DWORD nItemOffset,
    DWORD nSize,
    void* pData
) {
    ASSERT(FALSE); // this should never be called!
    return 0;
};

RVA(0x0013ca60, 0x16)
BOOL CRezFileDirectoryEmulation::Open(const char* sFileName, BOOL bReadOnly, BOOL bCreateNew) {
    m_bReadOnly = bReadOnly;
    m_bCreateNew = bCreateNew;
    return TRUE;
};

RVA(0x0013ca80, 0x1d)
BOOL CRezFileDirectoryEmulation::Close() {
    CRezFileSingleFile* pItm;
    while ((pItm = lstOpenFiles.GetFirst()) != NULL) {
        pItm->ReallyClose();
    };
    return TRUE;
};

RVA(0x0013caa0, 0x6)
BOOL CRezFileDirectoryEmulation::Flush() {
    return TRUE;
};

RVA(0x0013cab0, 0x6)
BOOL CRezFileDirectoryEmulation::VerifyFileOpen() {
    return TRUE;
};

// CRezFileSingleFile

RVA(0x0013cac0, 0x9b)
CRezFileSingleFile::CRezFileSingleFile(
    CRezMgr* pRezMgr,
    const char* sFileName,
    CRezFileDirectoryEmulation* pDirEmulation
)
    : CBaseRezFile(pRezMgr) {
    ASSERT(sFileName != NULL);
    ASSERT(pDirEmulation != NULL);

    m_pDirEmulation = pDirEmulation;
    m_pFile = NULL;

    m_sFileName = new char[strlen(sFileName) + 1];
    ASSERT(m_sFileName != NULL);
    strcpy(m_sFileName, sFileName);

    m_pDirEmulation->lstClosedFiles.Insert(this);
};

RVA_COMPGEN(0x0013cb60, 0x1e, ??_GCRezFileSingleFile@@UAEPAXI@Z)
RVA(0x0013cb80, 0x72)
CRezFileSingleFile::~CRezFileSingleFile() {
    if (m_pFile != NULL) {
        ReallyClose();
    }
    if (m_sFileName != NULL) {
        delete[] m_sFileName;
    }
    m_pDirEmulation->lstClosedFiles.Delete(this);
};

RVA(0x0013cc00, 0x9f)
DWORD CRezFileSingleFile::Read(DWORD nItemPos, DWORD nItemOffset, DWORD nSize, void* pData) {
    ASSERT(pData != NULL);
    ASSERT(m_pDirEmulation != NULL);
    ASSERT(m_pDirEmulation->m_pRezMgr != NULL);

    // if size is zero just return
    if (nSize <= 0) {
        return 0;
    }

    // make sure this file is open
    if (m_pFile == NULL) {
        ReallyOpen();
    }

    while (fseek(m_pFile, nItemOffset, SEEK_SET) != 0) {
        if (!m_pDirEmulation->m_pRezMgr->DiskError()) {
            ASSERT(FALSE); // Seek Failed!
            return 0;
        }
    }

    DWORD nRetVal;
    while ((nRetVal = fread(pData, 1, nSize, m_pFile)) != nSize) {
        if (!m_pDirEmulation->m_pRezMgr->DiskError()) {
            ASSERT(FALSE); // Read Failed!
            return 0;
        };
    };

    return nRetVal;
};

RVA(0x0013cca0, 0x9f)
DWORD CRezFileSingleFile::Write(DWORD nItemPos, DWORD nItemOffset, DWORD nSize, void* pData) {
    ASSERT(pData != NULL);
    ASSERT(m_pDirEmulation != NULL);
    ASSERT(m_pDirEmulation->m_bReadOnly != TRUE);
    ASSERT(m_pDirEmulation->m_pRezMgr != NULL);

    // if size is zero just return
    if (nSize <= 0) {
        return 0;
    }

    // make sure this file is open
    if (m_pFile == NULL) {
        ReallyOpen();
    }

    while (fseek(m_pFile, nItemOffset, SEEK_SET) != 0) {
        if (!m_pDirEmulation->m_pRezMgr->DiskError()) {
            ASSERT(FALSE); // Seek Failed!
            return 0;
        }
    }

    DWORD nRetVal;
    while ((nRetVal = fwrite(pData, 1, nSize, m_pFile)) != nSize) {
        if (!m_pDirEmulation->m_pRezMgr->DiskError()) {
            ASSERT(FALSE); // Write Failed!
            return 0;
        };
    };

    return nRetVal;
};

RVA(0x0013cd40, 0x5)
BOOL CRezFileSingleFile::Open(const char* sFileName, BOOL bReadOnly, BOOL bCreateNew) {
    ASSERT(FALSE); // this should never be called!
    return FALSE;
};

RVA(0x0013cd50, 0x3)
BOOL CRezFileSingleFile::Close() {
    ASSERT(FALSE); // this should never be called!
    return FALSE;
};

RVA(0x0013cd60, 0x49)
BOOL CRezFileSingleFile::Flush() {
    ASSERT(m_pDirEmulation->m_pRezMgr != NULL);
    if (m_pFile != NULL) {
        BOOL bRetVal;
        while ((bRetVal = (fflush(m_pFile) == 0)) == FALSE) {
            if (!m_pDirEmulation->m_pRezMgr->DiskError()) {
                return FALSE;
            }
        };
        return bRetVal;
    } else {
        return TRUE;
    }
};

RVA(0x0013cdb0, 0x3)
BOOL CRezFileSingleFile::VerifyFileOpen() {
    ASSERT(FALSE); // this should never be called!
    return FALSE;
};

RVA(0x0013cdc0, 0xad)
BOOL CRezFileSingleFile::ReallyOpen() {
    ASSERT(m_sFileName != NULL);
    ASSERT(m_pDirEmulation != NULL);
    ASSERT(m_pDirEmulation->m_pRezMgr != NULL);
    if (m_pFile != NULL) {
        return TRUE;
    }

    // check if we need to close another file because we have too many open
    if (m_pDirEmulation->m_nNumOpenFiles > m_pDirEmulation->m_nMaxOpenFiles) {
        CRezFileSingleFile* pItm = m_pDirEmulation->lstOpenFiles.GetLast();
        ASSERT(pItm != NULL);
        if (pItm != NULL) {
            pItm->ReallyClose();
        }
    }

    do {
        if (m_pDirEmulation->m_bCreateNew) {
            if (m_pDirEmulation->m_bReadOnly) {
                return FALSE;
            } else {
                m_pFile = fopen(m_sFileName, "w+b");
            }
        } else {
            if (m_pDirEmulation->m_bReadOnly) {
                m_pFile = fopen(m_sFileName, "rb");
            } else {
                m_pFile = fopen(m_sFileName, "r+b");
            }
        }
        if (m_pFile == NULL) {
            if (!m_pDirEmulation->m_pRezMgr->DiskError()) {
                return FALSE;
            }
        }
    } while (m_pFile == NULL);

    m_pDirEmulation->lstClosedFiles.Delete(this);
    m_pDirEmulation->lstOpenFiles.InsertFirst(this);
    m_pDirEmulation->m_nNumOpenFiles++;

    return TRUE;
};

RVA(0x0013ce70, 0x7c)
BOOL CRezFileSingleFile::ReallyClose() {
    ASSERT(m_pDirEmulation != NULL);
    ASSERT(m_pDirEmulation->m_pRezMgr != NULL);
    if (m_pFile == NULL) {
        return TRUE;
    }

    BOOL bRetVal;
    while ((bRetVal = (fclose(m_pFile) == 0)) == FALSE) {
        if (!m_pDirEmulation->m_pRezMgr->DiskError()) {
            return FALSE;
        }
    };

    m_pDirEmulation->m_nNumOpenFiles--;
    m_pDirEmulation->lstOpenFiles.Delete(this);
    m_pDirEmulation->lstClosedFiles.Insert(this);

    m_pFile = NULL;

    return bRetVal;
};

RVA(0x0013cef0, 0x1)
void CRezFileSingleFile::VirtualFoo() {};
