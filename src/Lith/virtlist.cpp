#include <Lith/StdAfx.h>

#include <rva.h>

#include <Lith/virtlist.h>

RVA(0x001851e0, 0x2a)
void CVirtBaseList::InsertFirst(CVirtBaseListItem* pItem) {
    ASSERT(pItem != NULL);
    pItem->m_pNext = m_pFirst;
    pItem->m_pPrev = NULL;
    if (m_pFirst != NULL) {
        m_pFirst->m_pPrev = pItem;
    } else {
        m_pLast = pItem;
    }
    m_pFirst = pItem;
};

RVA(0x00185210, 0x2a)
void CVirtBaseList::InsertLast(CVirtBaseListItem* pItem) {
    ASSERT(pItem != NULL);
    pItem->m_pNext = NULL;
    pItem->m_pPrev = m_pLast;
    if (m_pLast != NULL) {
        m_pLast->m_pNext = pItem;
    } else {
        m_pFirst = pItem;
    }
    m_pLast = pItem;
};

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00185240, 0x48)
void CVirtBaseList::InsertAfter(CVirtBaseListItem* pBeforeItem, CVirtBaseListItem* pNewItem) {
    ASSERT(pNewItem != NULL);
    if (pBeforeItem == NULL) {
        InsertFirst(pNewItem); // Insert at start of list if pBeforeItem is NULL
    }
    if (pBeforeItem->m_pNext != NULL) {
        pBeforeItem->m_pNext->m_pPrev = pNewItem;
    } else {
        m_pLast = pNewItem;
    }
    pNewItem->m_pPrev = pBeforeItem;
    pNewItem->m_pNext = pBeforeItem->m_pNext;
    pBeforeItem->m_pNext = pNewItem;
};

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00185290, 0x48)
void CVirtBaseList::InsertBefore(CVirtBaseListItem* pAfterItem, CVirtBaseListItem* pNewItem) {
    ASSERT(pNewItem != NULL);
    if (pAfterItem == NULL) {
        InsertLast(pNewItem); // Insert at end of list if pAfterItem is NULL
    }
    if (pAfterItem->m_pPrev != NULL) {
        pAfterItem->m_pPrev->m_pNext = pNewItem;
    } else {
        m_pFirst = pNewItem;
    }
    pNewItem->m_pNext = pAfterItem;
    pNewItem->m_pPrev = pAfterItem->m_pPrev;
    pAfterItem->m_pPrev = pNewItem;
};

RVA(0x001852e0, 0x35)
void CVirtBaseList::Delete(CVirtBaseListItem* pItem) {
    ASSERT(pItem != NULL);
    if (pItem->m_pPrev != NULL) {
        pItem->m_pPrev->m_pNext = pItem->m_pNext;
    } else {
        m_pFirst = pItem->m_pNext;
    }
    if (pItem->m_pNext != NULL) {
        pItem->m_pNext->m_pPrev = pItem->m_pPrev;
    } else {
        m_pLast = pItem->m_pPrev;
    }
};
