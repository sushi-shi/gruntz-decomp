#ifndef GRUNTZ_GRUNTZ_TYPEKEYCOLL_H
#define GRUNTZ_GRUNTZ_TYPEKEYCOLL_H

#include <rva.h>

#include <Gruntz/ActRegistry.h>
#include <ZTools/ZDArray.h>

extern zDArray<CString> g_actNames;

extern i32 g_nextActId;

inline const CString& GetAnimationActName(i32 id) {
    return g_actNames[id];
}

#endif // GRUNTZ_GRUNTZ_TYPEKEYCOLL_H
