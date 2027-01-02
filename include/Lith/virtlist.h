#ifndef VIRTBASELIST_H
#define VIRTBASELIST_H

#include <Lith/lithtypes.h>

// User must derive all list elements from this class.
class CVirtBaseListItem {
public:
    // Returns the next element in the list after this one
    CVirtBaseListItem* Next() {
        return m_pNext;
    };
    // Returns the previous element in the list before this one
    CVirtBaseListItem* Prev() {
        return m_pPrev;
    };

    virtual void VirtualFoo() = 0;

public:
    friend class CVirtBaseList;

protected:
    CVirtBaseListItem* m_pNext;
    CVirtBaseListItem* m_pPrev;
};

// User can derive new list classes from this class, or use it as is.
class CVirtBaseList {
public:
    // Constructors and destructors
    CVirtBaseList() {
        m_pFirst = NULL;
        m_pLast = NULL;
    };
    ~CVirtBaseList() {};

    // member insert and delete functions

    // Same as InsertFirst
    void Insert(CVirtBaseListItem* pItem) {
        InsertFirst(pItem);
    };
    // Inserts item at the start of the list
    void InsertFirst(CVirtBaseListItem* pItem);
    // Inserts item at the end of the list
    void InsertLast(CVirtBaseListItem* pItem);
    // Inserts item after pBeforeItem in the list (if pBeforeItem is NULL puts at start of list)
    void InsertAfter(CVirtBaseListItem* pBeforeItem, CVirtBaseListItem* pNewItem);
    // Inserts item before pAfterItem in the list (if pAfterItem is NULL puts at end of list)
    void InsertBefore(CVirtBaseListItem* pAfterItem, CVirtBaseListItem* pNewItem);
    // Removes the given item from the list
    void Delete(CVirtBaseListItem* pItem);

    // member access functions

    // Returns the first element in the list (NULL if list is empty)
    CVirtBaseListItem* GetFirst() {
        return m_pFirst;
    };
    // Returns the last element in the list (NULL if list is empty)
    CVirtBaseListItem* GetLast() {
        return m_pLast;
    };

    virtual void VirtualFoo() = 0;

private:
    // internal member functions
    CVirtBaseListItem* m_pFirst;
    CVirtBaseListItem* m_pLast;
};

#endif
