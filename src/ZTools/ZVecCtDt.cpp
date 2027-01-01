#include <StdAfx.h>

#include <rva.h>

#include <ZTools/ZVec.h>

#include <stdlib.h>
#include <string.h>

// @identity-TODO: the original zTools file name is unknown; no surviving library carries this
// object. The retail contribution band proves only that it is its own translation unit.

RVA_DYNINIT(0x0016de10, 0x5, _zvec::ceh)
RVA_DYNINIT(0x0016de20, 0x10, _zvec::ceh)
DATA(0x002bf468)
zErrHandler _zvec::ceh("Dynamic Array: ");

RVA(0x0016de30, 0xe7)
_zvec::_zvec(size_t s, i32 l, i32 h, void* overflow)
    : zErrHandling(&_zvec::ceh), lo(l), hi(h), vec(NULL), ovf(overflow), size(s) {
    if (lo > hi) {
        handle("Inconsistent bounds", 0x16);
        return;
    }
    i32 total = (hi - lo + 1) * s;
    char* buf = static_cast<char*>(malloc(total));
    vec = buf;
    if (buf != NULL) {
        memset(buf, 0, total);
        if (ovf != NULL) {
            return;
        }
        ovf = malloc(size);
        if (ovf != NULL) {
            return;
        }
    }
    handle("out of memory", 0xc);
}

RVA_COMPGEN(0x0016df20, 0x1e, ??_G_zvec@@MAEPAXI@Z)

RVA(0x0016df40, 0x22)
_zvec::~_zvec() {
    char* p = vec;
    if (p) {
        free(p);
    }
}
