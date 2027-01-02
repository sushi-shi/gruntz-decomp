#ifndef GRUNTZ_GRUNTZ_ACTNAMES_H
#define GRUNTZ_GRUNTZ_ACTNAMES_H

#include <rva.h>

#include <Gruntz/ActId.h>
#include <ZTools/ZDArray.h>

extern zDArray<CString> g_actNames;

extern i32 g_nextActId;

inline const CString& GetAnimationActName(i32 id) {
    return g_actNames[id];
}

#endif // GRUNTZ_GRUNTZ_ACTNAMES_H
