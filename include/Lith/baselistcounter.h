#ifndef BASELISTCOUNTER_H
#define BASELISTCOUNTER_H

#include <Lith/lithtypes.h>
#include <Lith/baselist.h>

#include <limits.h>

// User must derive all list elements from this class.
class CBaseListCounterItem : public CBaseListItem {
public:
    // Returns the next element in the list after this one
    CBaseListCounterItem* Next() {
        return (CBaseListCounterItem*)CBaseListItem::Next();
    };
    // Returns the previous element in the list before this one
    CBaseListCounterItem* Prev() {
        return (CBaseListCounterItem*)CBaseListItem::Prev();
    };

public:
    friend class CBaseListCounter;

protected:
};

// User can derive new list classes from this class, or use it as is.
class CBaseListCounter : public CBaseList {
public:
    // Constructors and destructors
    CBaseListCounter() {
        m_nCount = 0;
// Clang takes this call of the constructor for a type.
#ifndef __clang__
        CBaseList::CBaseList();
#endif
    };
    ~CBaseListCounter() {};

    // member insert and delete functions

    // Same as InsertFirst
    void Insert(CBaseListItem* pItem) {
        InsertFirst(pItem);
    };
    // Inserts item at the start of the list
    void InsertFirst(CBaseListItem* pItem);
    // Inserts item at the end of the list
    void InsertLast(CBaseListItem* pItem);
    // Inserts item after pBeforeItem in the list (if pBeforeItem is NULL puts at start of list)
    void InsertAfter(CBaseListItem* pBeforeItem, CBaseListItem* pNewItem);
    // Inserts item before pAfterItem in the list (if pAfterItem is NULL puts at end of list)
    void InsertBefore(CBaseListItem* pAfterItem, CBaseListItem* pNewItem);
    // Removes the given item from the list
    void Delete(CBaseListItem* pItem);

    // member access functions

    // Returns the first element in the list (NULL if list is empty)
    CBaseListCounterItem* GetFirst() {
        return (CBaseListCounterItem*)CBaseList::GetFirst();
    };
    // Returns the last element in the list (NULL if list is empty)
    CBaseListCounterItem* GetLast() {
        return (CBaseListCounterItem*)CBaseList::GetLast();
    };

    // this function will reinitialize the list first and last pointer making the list seem empty
    // without deleting the items
    // this does not clean up the item pointers so this should only be used when the items in the
    // list will never be used again
    void FastDeleteAll() {
        m_nCount = 0;
        CBaseList::FastDeleteAll();
    };

    // counter functions
    unsigned int GetNumItems() {
        return m_nCount;
    };
    BOOL IsEmpty() {
        return (m_nCount == 0);
    };

protected:
    // internal member variables
    unsigned int m_nCount;
};

inline void CBaseListCounter::InsertFirst(CBaseListItem* pItem) {
    ASSERT(m_nCount < UINT_MAX);
    m_nCount++;
    CBaseList::InsertFirst(pItem);
};

inline void CBaseListCounter::InsertLast(CBaseListItem* pItem) {
    ASSERT(m_nCount < UINT_MAX);
    m_nCount++;
    CBaseList::InsertLast(pItem);
};

inline void CBaseListCounter::InsertAfter(CBaseListItem* pBeforeItem, CBaseListItem* pNewItem) {
    ASSERT(m_nCount < UINT_MAX);
    m_nCount++;
    CBaseList::InsertAfter(pBeforeItem, pNewItem);
};

inline void CBaseListCounter::InsertBefore(CBaseListItem* pAfterItem, CBaseListItem* pNewItem) {
    ASSERT(m_nCount < UINT_MAX);
    m_nCount++;
    CBaseList::InsertBefore(pAfterItem, pNewItem);
};

inline void CBaseListCounter::Delete(CBaseListItem* pItem) {
    ASSERT(m_nCount > 0);
    m_nCount--;
    CBaseList::Delete(pItem);
};

#endif
