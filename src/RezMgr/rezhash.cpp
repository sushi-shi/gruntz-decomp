#include <RezMgr/StdAfx.h>

#include <rva.h>

#include <RezMgr/rezmgr.h>

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// CRezItmHashByName

RVA(0x0013c230, 0xf)
unsigned int CRezItmHashByName::HashFunc() {
    return GetParentHash()->HashFunc(m_pRezItm->GetName());
};

// CRezItmHashTableByName

RVA(0x0013c240, 0x29)
unsigned int CRezItmHashTableByName::HashFunc(REZCNAME pStr) {
    if (pStr == NULL) {
        return 0;
    }
    unsigned int Count;
    for (Count = 0; *pStr != '\0'; pStr++) {
        Count++;
    };
    ASSERT(GetNumBins() > 0);
    return (Count % GetNumBins());
};

RVA(0x0013c270, 0xca)
CRezItm* CRezItmHashTableByName::Find(REZCNAME sName, BOOL bIgnoreCase) {
    ASSERT(sName != NULL);
    if (sName == NULL) {
        return NULL;
    }
    CRezItmHashByName* pItm = GetFirstInBin(HashFunc(sName));
    if (bIgnoreCase) {
        while (pItm != NULL) {
            ASSERT(pItm->GetRezItm() != NULL);
            ASSERT(pItm->GetRezItm()->GetName() != NULL);
            if (stricmp(pItm->GetRezItm()->GetName(), sName) == 0) {
                return pItm->GetRezItm();
            }
            pItm = pItm->NextInBin();
        }
    } else {
        while (pItm != NULL) {
            ASSERT(pItm->GetRezItm() != NULL);
            ASSERT(pItm->GetRezItm()->GetName() != NULL);
            if (strcmp(pItm->GetRezItm()->GetName(), sName) == 0) {
                return pItm->GetRezItm();
            }
            pItm = pItm->NextInBin();
        }
    }
    return NULL;
};

// CRezTypeHash

RVA(0x0013c340, 0xf)
unsigned int CRezTypeHash::HashFunc() {
    ASSERT(m_pRezTyp != NULL);
    return GetParentHash()->HashFunc(m_pRezTyp->GetType());
};

// CRezTypeHashTable

RVA(0x0013c350, 0xd)
unsigned int CRezTypeHashTable::HashFunc(REZTYPE nType) {
    ASSERT(GetNumBins() > 0);
    return (IDX(nType) % GetNumBins());
};

RVA(0x0013c360, 0x47)
CRezTyp* CRezTypeHashTable::Find(REZTYPE nType) {
    CRezTypeHash* pItm = GetFirstInBin(HashFunc(nType));
    while (pItm != NULL) {
        ASSERT(pItm->GetRezTyp() != NULL);
        if (pItm->GetRezTyp()->GetType() == nType) {
            return pItm->GetRezTyp();
        }
        pItm = pItm->NextInBin();
    }
    return NULL;
};

// CRezDirHash

RVA(0x0013c3b0, 0xf)
unsigned int CRezDirHash::HashFunc() {
    ASSERT(m_pRezDir != NULL);
    return GetParentHash()->HashFunc(m_pRezDir->GetDirName());
};

// CRezDirHashTable

RVA(0x0013c3c0, 0x29)
unsigned int CRezDirHashTable::HashFunc(REZCDIRNAME pStr) {
    ASSERT(pStr != NULL);
    if (pStr == NULL) {
        return 0;
    }
    unsigned int Count;
    for (Count = 0; *pStr != '\0'; pStr++) {
        Count++;
    };
    ASSERT(GetNumBins() > 0);
    return (Count % GetNumBins());
};

RVA(0x0013c3f0, 0xca)
CRezDir* CRezDirHashTable::Find(REZCDIRNAME sName, BOOL bIgnoreCase) {
    ASSERT(sName != NULL);
    if (sName == NULL) {
        return NULL;
    }
    CRezDirHash* pItm = GetFirstInBin(HashFunc(sName));
    if (bIgnoreCase) {
        while (pItm != NULL) {
            ASSERT(pItm->GetRezDir() != NULL);
            ASSERT(pItm->GetRezDir()->GetDirName() != NULL);
            if (stricmp(pItm->GetRezDir()->GetDirName(), sName) == 0) {
                return pItm->GetRezDir();
            }
            pItm = pItm->NextInBin();
        }
    } else {
        while (pItm != NULL) {
            ASSERT(pItm->GetRezDir() != NULL);
            ASSERT(pItm->GetRezDir()->GetDirName() != NULL);
            if (strcmp(pItm->GetRezDir()->GetDirName(), sName) == 0) {
                return pItm->GetRezDir();
            }
            pItm = pItm->NextInBin();
        }
    }
    return NULL;
};
