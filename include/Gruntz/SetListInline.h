#ifndef GRUNTZ_SETLISTINLINE_H
#define GRUNTZ_SETLISTINLINE_H

#include <Gruntz/SetList.h>

inline CSetInfo* CSetList::FirstEntry() {
    m_cursor = m_entries.GetHeadPosition();
    if (!m_cursor) {
        return NULL;
    }
    return NextEntry();
}

inline CSetInfo* CSetList::NextEntry() {
    if (!m_cursor) {
        return NULL;
    }
    return NextEntry(m_cursor);
}

inline CSetInfo* CSetList::GetEntry(i32 index) {
    if (index >= GetCount()) {
        return NULL;
    }
    CSetInfo* entry = FirstEntry();
    for (i32 remaining = index; remaining > 0; remaining--) {
        entry = NextEntry();
    }
    return entry;
}

#endif // GRUNTZ_SETLISTINLINE_H
