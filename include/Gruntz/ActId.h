#ifndef GRUNTZ_GRUNTZ_ACTID_H
#define GRUNTZ_GRUNTZ_ACTID_H

#include <Ints.h>
#include <ZTools/ztools.h>

extern zSymTab<i32> g_actIds;

static inline i32 ActFindId(const char* key) {
    // PROVEN: action IDs occupy pointer-valued slots in the 32-bit symbol table.
    i32 id = reinterpret_cast<i32>(g_actIds.lookup(key));
    return id;
}
static inline void ActInsertId(const char* key, i32 id) {
    // PROVEN: this slot carries an integer action ID, not an owned pointee.
    g_actIds.add(key, reinterpret_cast<i32*>(id));
}

#endif // GRUNTZ_GRUNTZ_ACTID_H
