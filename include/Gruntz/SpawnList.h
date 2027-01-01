#ifndef GRUNTZ_GRUNTZ_SPAWNLIST_H
#define GRUNTZ_GRUNTZ_SPAWNLIST_H

#include <rva.h>

#include <Enums.h>
#include <Ints.h>

class CSetInfo {
public:
    CSetInfo(CString name, unsigned long data);
    RVA(0x0009a260, 0x1d)
    CString GetSetString() {
        return m_name;
    }
    CString GetRezString();

    CString m_name;
    b32 m_resourcePresent;
    // @identity-TODO: constructor-written payload; no consumer establishes its meaning.
    i32 m_data;
};

class CSetList {
public:
    CSetList() {
        m_cursor = NULL;
        m_lastPicked = -1;
    }
    ~CSetList();
    void UnMarkSets();
    void RemoveAll();
    CSetInfo* GetSetInfo(CString name, b32 allowPrefixMatch);
    CSetInfo* FindSetInfo(CString& name);
    void AddSetInfo(CString resourceName, i32 data);

    i32 GetCount() const {
        return m_entries.GetCount();
    }

    i32 GetLastPicked() const {
        return m_lastPicked;
    }

    void SetLastPicked(i32 index) {
        m_lastPicked = index;
    }

    CPtrList m_entries;

    CSetInfo* NextEntry(POSITION& pos) {
        return static_cast<CSetInfo*>(m_entries.GetNext(pos));
    }
    CSetInfo* FirstEntry();
    CSetInfo* NextEntry();
    CSetInfo* GetEntry(i32 index);
    POSITION m_cursor;
    i32 m_lastPicked;
};

inline CSetList::~CSetList() {
    RemoveAll();
}

#endif // GRUNTZ_GRUNTZ_SPAWNLIST_H
