#ifndef GRUNTZ_ZTOOLS_PTREE_H
#define GRUNTZ_ZTOOLS_PTREE_H

#include <rva.h>

#include <Enums.h>
#include <ZTools/Error.h>

#include <stddef.h>

// signature of general purpose visit function
typedef void (*vf_t)(void*, void*); // visit function pointer
typedef void (*dtorf_t)(void*);     // explicit destructor function pointer

class zPtrColl {
public:
    GZ_ENUM_BEGIN(cleanup_behaviour)
        PASSIVE = 0,
        NONE = 1,
        ACTIVE = 2
    GZ_ENUM_END(cleanup_behaviour)

    GZ_ENUM_BEGIN(marker_validity)
        SUSPECT = 4
    GZ_ENUM_END(marker_validity)

    size_t count() const {
        return _count;
    }
    int valid() const {
        return !(flags & IDX(SUSPECT));
    }
    // any attached markers ok?
    void noclean() {
        flags |= IDX(NONE);
    } // suppress destruction

    // In collections of pointers it will sometimes be necessary to test
    // if two pointers address the same object.
    static int same(void* a, void* b);

    int purge() const {
        return flags & IDX(ACTIVE);
    }
    int leave() const {
        return flags & IDX(NONE);
    }

    void makevalid() {
        flags &= ~IDX(SUSPECT);
    }
    void invalidate() {
        flags |= IDX(SUSPECT);
    }

    void incc() {
        ++_count;
    }
    void decc() {
        --_count;
    }
    void resetc(size_t v = 0) {
        _count = v;
    }

    void destroy(void* p) {
        dtor(p);
    }
    virtual ~zPtrColl();

protected:
    zPtrColl(cleanup_behaviour, dtorf_t);
    dtorf_t destructor() const {
        return dtor;
    }

private:
    dtorf_t dtor;
    short flags;
    size_t _count;
};

inline int zPtrColl::same(void* a, void* b) {
    return (a == b);
}

// Symbol table visit function type
typedef int (*stvf_t)(const char*, void*, void*);
// the visit function will be called with a pointer to the key,
// a pointer to the associated object and a supplementary
// pointer provided by the user of traverse.

class zPTreeNode {
    friend class zPTree;
    zPTreeNode*& ptr(int d) {
        return d ? right : left;
    }

    zPTreeNode *left, *right;
    int index;
    char* symbol;
    void* body;
};

class zPTree : public zErrHandling, public zPtrColl {
public:
    static ehm_t class_error_mode(ehm_t em) {
        return ceh.setmode(em);
    }

    RVA(0x000212a0, 0x21)
    void clear() {
        cleanup();
        root = NULL;
        preview = 0;
        resetc();
    }

protected:
    zPTree(dtorf_t, cleanup_behaviour = zPtrColl::ACTIVE);
    virtual ~zPTree() OVERRIDE {
        cleanup();
    }

    void* insert(const char*, void*);
    void* lookup(const char*);
    void* add(const char*, void*);
    void _trav(stvf_t, void* supplementary, zPTreeNode*);

private:
    void cleanup(zPTreeNode* = NULL);
    static int bit(const char* s, int n) {
        return s[n >> 3] & (1 << (n & 7));
    }
    static int diffpos(const char*, const char*);

    zPTreeNode* root;
    zPTreeNode *p, *q;
    int sbits;
    int preview;
    static zErrHandler ceh;
};

template<class T> class zSymTab : public zPTree {
public:
    // PROVEN: ztools.h erases the typed destructor to dtorf_t at this seam.
    zSymTab(cleanup_behaviour cb = zPtrColl::ACTIVE) : zPTree(reinterpret_cast<dtorf_t>(dtf), cb) {}
    T* insert(const char* s, T* a) {
        return static_cast<T*>(zPTree::insert(s, a));
    }
    T* lookup(const char* s) {
        return static_cast<T*>(zPTree::lookup(s));
    }
    T* add(const char* s, T* a) {
        return static_cast<T*>(zPTree::add(s, a));
    }
    // PROVEN: ztools.h erases the typed visit function to stvf_t at this seam.
    void traverse(void (*vf)(const char*, T*, void*), void* supplementary = NULL) {
        zPTree::_trav(reinterpret_cast<stvf_t>(vf), supplementary, NULL);
    }

private:
    static void dtf(T*);
    zSymTab(const zSymTab<T>&);
    zSymTab<T>& operator=(const zSymTab<T>&);
};

template<class T> void zSymTab<T>::dtf(T* p) {
    p->T::~T();
}

#endif // GRUNTZ_ZTOOLS_PTREE_H
