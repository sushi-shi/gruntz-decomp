#include <Lith/StdAfx.h>

#include <rva.h>

#include <Lith/basehash.h>

RVA(0x001848b0, 0x47)
CBaseHashItem* CBaseHashItem::Next() {
    CBaseHashItem* pItem;
    pItem = (CBaseHashItem*)CBaseListItem::Next();
    if (pItem == NULL) {
        unsigned int Bin = m_nCurBin + 1;
        while (Bin < m_pParentHash->m_nNumBins) {
            pItem = (CBaseHashItem*)m_pParentHash->m_pBinAry[Bin].m_lstItems.GetFirst();
            if (pItem != NULL) {
                break;
            }
            Bin++;
        };
    }
    return pItem;
};

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00184900, 0x43)
CBaseHashItem* CBaseHashItem::Prev() {
    CBaseHashItem* pItem;
    pItem = (CBaseHashItem*)CBaseListItem::Prev();
    if (pItem == NULL) {
        unsigned int Bin = m_nCurBin;
        while (Bin > 0) {
            Bin--;
            pItem = (CBaseHashItem*)m_pParentHash->m_pBinAry[Bin].m_lstItems.GetLast();
            if (pItem != NULL) {
                break;
            }
        };
    }
    return pItem;
};

RVA(0x00184950, 0x10)
CBaseHash::CBaseHash() {
    m_nNumBins = 0;
    m_pBinAry = NULL;
};

RVA(0x00184960, 0x70)
CBaseHash::CBaseHash(unsigned int NumBins) {
    m_nNumBins = NumBins;
    m_pBinAry = new CHashBin[m_nNumBins];
    ASSERT(m_pBinAry != NULL);
};

RVA_COMPGEN(0x001849d0, 0x50, ??_ECHashBin@CBaseHash@@QAEPAXI@Z)
RVA_COMPGEN(0x00184a20, 0xb, ??0CHashBin@CBaseHash@@QAE@XZ)
RVA_COMPGEN(0x00184a30, 0x1, ??1CHashBin@CBaseHash@@QAE@XZ)

RVA(0x00184a40, 0x27)
CBaseHash::~CBaseHash() {
    if (m_pBinAry != NULL) {
        delete[] m_pBinAry;
    }
};

RVA(0x00184a70, 0x34)
void CBaseHash::Insert(CBaseHashItem* pItem) {
    pItem->m_pParentHash = this;
    unsigned int CurBin = pItem->HashFunc();
    ASSERT(CurBin < m_nNumBins);
    pItem->m_nCurBin = CurBin;
    m_pBinAry[CurBin].m_lstItems.InsertFirst(pItem);
};

RVA(0x00184ab0, 0x25)
void CBaseHash::Delete(CBaseHashItem* pItem) {
    ASSERT(pItem->m_nCurBin < m_nNumBins);
    m_pBinAry[pItem->m_nCurBin].m_lstItems.Delete(pItem);
};

RVA(0x00184ae0, 0x24)
CBaseHashItem* CBaseHash::GetFirst() {
    unsigned int Bin = 0;
    CBaseHashItem* pElem;
    do {
        pElem = (CBaseHashItem*)m_pBinAry[Bin].m_lstItems.GetFirst();
        Bin++;
    } while ((pElem == NULL) && (Bin < m_nNumBins));
    return pElem;
};

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00184b10, 0x29)
CBaseHashItem* CBaseHash::GetLast() {
    unsigned int Bin = m_nNumBins - 1;
    CBaseHashItem* pElem;
    do {
        pElem = (CBaseHashItem*)m_pBinAry[Bin].m_lstItems.GetLast();
        if (Bin > 0) {
            Bin--;
        } else {
            break;
        }
    } while (pElem == NULL);
    return pElem;
};

RVA(0x00184b40, 0x1d)
CBaseHashItem* CBaseHash::GetFirstInBin(unsigned int Bin) {
    ASSERT(Bin < m_nNumBins);
    return (CBaseHashItem*)m_pBinAry[Bin].m_lstItems.GetFirst();
};
