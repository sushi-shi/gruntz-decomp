#ifndef GRUNTZ_ZTOOLS_ZTOOLS_H
#define GRUNTZ_ZTOOLS_ZTOOLS_H

#include <rva.h>

#include <Enums.h>
#include <Ints.h>

#include <errno.h>
#include <stddef.h>

typedef void(__cdecl* erf_t)(const char*, i32);
unsigned long __caller_ip();
unsigned long __ip();

class zMinErr {
    friend class zErrHandler;
    friend class zErrHandling;

public:
    zMinErr();
    static erf_t set_erf(erf_t f) {
        erf_t t = ef;
        ef = f;
        return t;
    }
    static void quiet() {
        _quiet = 1;
    }
    static void use_error_function() {
        _quiet = 0;
    }
    static unsigned long caller() {
        return caller_ip;
    }

protected:
    static void handle(const char* s, i32 e) {
        caller_ip = __caller_ip();
        if (_quiet) {
            errno = e;
        } else {
            ef(s, e);
        }
    }
    static void handle_inl(const char* s, i32 e) {
        caller_ip = __ip();
        if (_quiet) {
            errno = e;
        } else {
            ef(s, e);
        }
    }

private:
    static unsigned long caller_ip;
    static erf_t ef;
    static i32 _quiet;
    static void catcher(const char*, i32);
};

const i32 MAX_DEDICATED = 32;

class _dhandler {
    friend class zErrHandler;

public:
    _dhandler() {}

private:
    void* object;
    erf_t handler;
    short lasterr;
};

class zErrHandler {
    friend class zErrHandling;
    friend class zErrHandler_default;

public:
    GZ_ENUM_BEGIN(error_mode)
        logging = 1,
        fcall = 2,
        quickest = 4,
        exception = 8
    GZ_ENUM_END(error_mode)

    zErrHandler(const char*);
    error_mode setmode(error_mode em) {
        prevmode = mode;
        mode = em;
        return static_cast<error_mode>(prevmode);
    }

protected:
    void log() {
        prevmode = mode;
        mode = logging;
    }
    void callfunc() {
        prevmode = mode;
        mode = fcall;
    }
    void fast() {
        prevmode = mode;
        mode = quickest;
    }
    void prevstate() {
        mode = prevmode;
    }
    void handle(void*, const char*, i32);
    i32 geterr(void*, i32 = 0);
    i32 ok_set_ef() {
        return ndh < MAX_DEDICATED;
    }
    erf_t set_ef(void*, erf_t);
    erf_t set_default_ef(erf_t);

private:
    i32 srch(void*);
    static _dhandler dl[MAX_DEDICATED];
    static i32 ndh;
    erf_t default_ef;
    i32 slot;
    short evalue;
    GZ_ENUM_STORAGE(error_mode, i32) mode;
    GZ_ENUM_STORAGE(error_mode, i32) prevmode;
    const char* id;
};

typedef zErrHandler::error_mode ehm_t;

class zErrHandling {
public:
    virtual ~zErrHandling();
    void log() {
        hp->log();
    }
    void callfunc() {
        hp->callfunc();
    }
    void fast() {
        hp->fast();
    }
    void prevstate() {
        hp->prevstate();
    }
    void handle(const char* s, i32 e) const {
        zMinErr::caller_ip = __caller_ip();
        // The sourced const wrapper passes identity; the error table does not write through it.
        hp->handle(const_cast<zErrHandling*>(this), s, e);
    }
    void handle_inl(const char* s, i32 e) const {
        zMinErr::caller_ip = __ip();
        // The sourced const wrapper passes identity; the error table does not write through it.
        hp->handle(const_cast<zErrHandling*>(this), s, e);
    }
    i32 geterr() {
        return hp->geterr(this);
    }
    void reseterr(i32 n = 0) {
        hp->geterr(this, n);
    }
    i32 ok_set_ef() {
        return hp->ok_set_ef();
    }
    erf_t set_ef(erf_t f) {
        return hp->set_ef(this, f);
    }
    erf_t set_default_ef(erf_t f) {
        return hp->set_default_ef(f);
    }

protected:
    zErrHandling(zErrHandler* p = 0);
    static char* _nomem;
    static char* _inval;
    static char* _overflow;
    static char* _nosuch;
    static char* _range;
    static char* _exists;
    static char* _nullparg;
    static char* _badarg;

private:
    zErrHandler* hp;
};

// signature of general purpose visit function
typedef void (*vf_t)(void*, void*); // visit function pointer
typedef void (*dtorf_t)(void*);     // explicit destructor function pointer

class zPtrColl {
public:
    GZ_ENUM_BEGIN(cleanup_behaviour)
        passive = 0,
        none = 1,
        active = 2
    GZ_ENUM_END(cleanup_behaviour)

    GZ_ENUM_BEGIN(marker_validity)
        suspect = 4
    GZ_ENUM_END(marker_validity)

    size_t count() const {
        return _count;
    }
    int valid() const {
        return !(flags & IDX(suspect));
    }
    // any attached markers ok?
    void noclean() {
        flags |= IDX(none);
    } // suppress destruction

    // In collections of pointers it will sometimes be necessary to test
    // if two pointers address the same object.
    static int same(void* a, void* b);

    int purge() const {
        return flags & IDX(active);
    }
    int leave() const {
        return flags & IDX(none);
    }

    void makevalid() {
        flags &= ~IDX(suspect);
    }
    void invalidate() {
        flags |= IDX(suspect);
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
    zPTree(dtorf_t, cleanup_behaviour = zPtrColl::active);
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
    zSymTab(cleanup_behaviour cb = zPtrColl::active) : zPTree(reinterpret_cast<dtorf_t>(dtf), cb) {}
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

class istream;
class ostream;

// The bits that fit in the place of a pointer.
const i32 UPB = 8 * sizeof(u32*);

class zBitSet : public zErrHandling {
    friend ostream& operator<<(ostream& accum, const zBitSet& bits);
    friend istream& operator>>(istream& accum, zBitSet& bits);

public:
    zBitSet();
    zBitSet(u32 idx, u32 sizehint = 0);
    zBitSet(const char* tokens, u32 minSize = 0);
    virtual ~zBitSet() OVERRIDE;

    static ehm_t class_error_mode(ehm_t em) {
        return ceh.setmode(em);
    }

    zBitSet& operator=(const zBitSet& that);
    zBitSet& operator+=(u32 idx) {
        if (idx >= max) {
            return extend(idx);
        }
        body()[idx >> 5] |= 1u << (idx & 31);
        return *this;
    }
    zBitSet& operator+=(const zBitSet& that);

    i32 operator()(u32 idx) const {
        if (idx >= max) {
            return 0;
        }
        return (body()[idx >> 5] & (1u << (idx & 31))) != 0;
    }

private:
    u32* body() const {
        // PROVEN: ztools.h keeps a set of up to UPB bits in the pointer itself.
        return max > UPB ? _body : reinterpret_cast<u32*>(const_cast<u32**>(&_body));
    }
    zBitSet& extend(u32 idx);
    i32 fixup(u32 nbits);
    i32 realloc(u32 nbits);

    static u32 defcap;
    u32 max;
    u32* _body;
    static zErrHandler ceh;
};

inline void* operator new(size_t size, void* ptr, int dummy1, int dummy2) {
    return ptr;
}

GZ_ENUM_CONST_BEGIN(ZVecSentinel)
    ZVEC_NO_SCRATCH_ADDRESS = 1
GZ_ENUM_CONST_END(ZVecSentinel)

inline char* ZVecNoScratch() {

    // byte-evidenced: ztools marks "no scratch" with a fixed non-null address.
    return reinterpret_cast<char*>(ZVEC_NO_SCRATCH_ADDRESS);
}

class _zvec : public zErrHandling {
public:
    i32 high() const {
        return hi;
    }
    i32 low() const {
        return lo;
    }
    static ehm_t class_error_mode(ehm_t em) {
        return ceh.setmode(em);
    }

protected:
    _zvec(size_t s, i32 l, i32 h, void* overflow);
    virtual ~_zvec() OVERRIDE;
    void* get(i32 i) {
        return (i < lo || hi < i) ? (handle_inl(_range, ERANGE), ovf) : vec + (i - lo) * size;
    }
    i32 lo;
    i32 hi;
    char* vec;
    void* ovf;
    size_t size;
    static zErrHandler ceh;
};

class _zdvec : public _zvec {
protected:
    _zdvec(size_t s, i32 l, i32 h, void* overflow);
    void* get(i32 i) {
        initcount = 0;
        return (i < lo || i > hi)
                   ? (realloc(i) ? vec + size * (i - lo) : (handle_inl(_nomem, ENOMEM), ovf))
                   : vec + size * (i - lo);
    }
    i32 realloc(i32 i, i32 batch = 0);
    void* init;
    i32 initcount;
};

template<class T> class zDArray : public _zdvec {
public:
    zDArray(i32 lo = 0, i32 hi = 0);
    virtual ~zDArray() OVERRIDE;

    T& operator[](i32 id);
    void extend(i32 l, i32 h);
};

template<class T> zDArray<T>::zDArray(i32 lo, i32 hi) : _zdvec(sizeof(T), lo, hi, ZVecNoScratch()) {
    T* p = static_cast<T*>(init);
    if (!p) {
        return;
    }
    for (i32 i = initcount; i--; ++p) {
        T* t = new (p, 0, 0) T;
    }
}

template<class T> zDArray<T>::~zDArray() {
    T* p = static_cast<T*>(static_cast<void*>(vec));
    if (!p) {
        return;
    }
    for (i32 i = hi - lo + 1; i--; ++p) {
        p->~T();
    }
}

template<class T> T& zDArray<T>::operator[](i32 i) {
    T *t, *rv = static_cast<T*>(get(i)), *p = static_cast<T*>(init);
    for (i32 j = initcount; j--; ++p) {
        t = new (p, 0, 0) T;
    }
    return *rv;
}

template<class T> void zDArray<T>::extend(i32 l, i32 h) {
    T *t, *p;
    if (l > h) {
        handle("Inconsistent bounds", EINVAL);
        return;
    }
    if (l < lo) {
        realloc(l);
        p = static_cast<T*>(init);
        for (i32 j = initcount; j--; ++p) {
            t = new (p, 0, 0) T;
        }
    }
    if (h > hi) {
        realloc(h);
        p = static_cast<T*>(init);
        for (i32 j = initcount; j--; ++p) {
            t = new (p, 0, 0) T;
        }
    }
}

#endif // GRUNTZ_ZTOOLS_ZTOOLS_H
