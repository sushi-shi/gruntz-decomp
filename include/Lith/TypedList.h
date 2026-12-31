#ifndef LITH_TYPEDLIST_H
#define LITH_TYPEDLIST_H

#include <Lith/baselist.h>

template<class T> class CLTList : public CBaseList {
public:
    T* GetFirst() {
        return static_cast<T*>(CBaseList::GetFirst());
    }
    T* GetLast() {
        return static_cast<T*>(CBaseList::GetLast());
    }
};

#endif // LITH_TYPEDLIST_H
