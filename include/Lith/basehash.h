#ifndef BASEHASH_H
#define BASEHASH_H

#include <Lith/lithtypes.h>
#include <Lith/baselist.h>

class CBaseHashItem;

// The basic hash table class can be used as is if desired.
class CBaseHash {
public:
    // constructors and destructors

    // only use this one if you are not going to use the hash table at all (UNUSUAL!)
    CBaseHash();
    CBaseHash(unsigned int NumBins);
    ~CBaseHash();

    // access functions
    void Insert(CBaseHashItem* pItem);
    void Delete(CBaseHashItem* pItem);
    CBaseHashItem* GetFirst();
    CBaseHashItem* GetLast();

protected:
    // protected access functions
    CBaseHashItem* GetFirstInBin(unsigned int Bin);
    unsigned int GetNumBins() {
        return m_nNumBins;
    };

private:
    friend class CBaseHashItem;

    // internal class to hold array of hash elements
    class CHashBin : CBaseListItem {
    public:
        CBaseList m_lstItems;
    };

    // internal member variables
    unsigned int m_nNumBins;
    CHashBin* m_pBinAry;
};

// User must derive all hash table elements from this class
class CBaseHashItem : public CBaseListItem {
public:
    CBaseHashItem* Next();
    CBaseHashItem* Prev();
    CBaseHashItem* NextInBin() {
        return (CBaseHashItem*)CBaseListItem::Next();
    };
    CBaseHashItem* PrevInBin() {
        return (CBaseHashItem*)CBaseListItem::Prev();
    };

protected:
    virtual unsigned int HashFunc() = 0;

    CBaseHash* GetParentHash() {
        return m_pParentHash;
    };

private:
    friend class CBaseHash;

    // The hash table that contains this item
    CBaseHash* m_pParentHash;
    // The bin we are currently stored in
    unsigned int m_nCurBin;
};

#endif
