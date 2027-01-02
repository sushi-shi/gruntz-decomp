#ifndef GRUNTZ_SETLIST_H
#define GRUNTZ_SETLIST_H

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
    b32 m_marked;
    i32 m_data;
};

GZ_ENUM_CONST_BEGIN(SetListIndex)
    SET_INDEX_NONE = -1
GZ_ENUM_CONST_END(SetListIndex)

class CSetList {
public:
    CSetList() {
        m_cursor = NULL;
        m_lastPicked = SET_INDEX_NONE;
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
    CSetInfo* FirstEntry() {
        m_cursor = m_entries.GetHeadPosition();
        if (!m_cursor) {
            return NULL;
        }
        return NextEntry();
    }
    CSetInfo* NextEntry() {
        if (!m_cursor) {
            return NULL;
        }
        return NextEntry(m_cursor);
    }
    CSetInfo* GetEntry(i32 index) {
        if (index >= GetCount()) {
            return NULL;
        }
        CSetInfo* entry = FirstEntry();
        for (i32 remaining = index; remaining > 0; remaining--) {
            entry = NextEntry();
        }
        return entry;
    }
    POSITION m_cursor;
    i32 m_lastPicked;
};

inline CSetList::~CSetList() {
    RemoveAll();
}

#endif // GRUNTZ_SETLIST_H
