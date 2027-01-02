#ifndef BASELIST_H
#define BASELIST_H

#include <Lith/lithtypes.h>

// User must derive all list elements from this class.
class CBaseListItem {
public:
    // Returns the next element in the list after this one
    CBaseListItem* Next() {
        return m_pNext;
    };
    // Returns the previous element in the list before this one
    CBaseListItem* Prev() {
        return m_pPrev;
    };

public:
    friend class CBaseList;

protected:
    CBaseListItem* m_pNext;
    CBaseListItem* m_pPrev;
};

// User can derive new list classes from this class, or use it as is.
class CBaseList {
public:
    // Constructors and destructors
    CBaseList() {
        m_pFirst = NULL;
        m_pLast = NULL;
    };
    ~CBaseList() {};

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
    CBaseListItem* GetFirst() {
        return m_pFirst;
    };
    // Returns the last element in the list (NULL if list is empty)
    CBaseListItem* GetLast() {
        return m_pLast;
    };

    // this function will reinitialize the list first and last pointer making the list seem empty
    // without deleting the items
    // this does not clean up the item pointers so this should only be used when the items in the
    // list will never be used again
    void FastDeleteAll() {
        m_pFirst = NULL;
        m_pLast = NULL;
    };

protected:
    // internal member variables
    CBaseListItem* m_pFirst;
    CBaseListItem* m_pLast;
};

#endif
