#include <StdAfx.h>

#include <rva.h>

#include <ZTools/ztools.h>

RVA(0x0016df70, 0x22)
zPtrColl::zPtrColl(cleanup_behaviour cleanup, dtorf_t destructor)

    : dtor(destructor), flags(static_cast<short>(cleanup)), _count(0) {}

RVA_COMPGEN(0x0016dfa0, 0x1e, ??_GzPtrColl@@UAEPAXI@Z)
RVA(0x0016dfc0, 0x7)
zPtrColl::~zPtrColl() {}
