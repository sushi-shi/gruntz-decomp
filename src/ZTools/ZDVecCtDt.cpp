#include <StdAfx.h>

#include <rva.h>

#include <ZTools/ZVec.h>

// @identity-TODO: the original zTools file name is unknown; no surviving library carries this
// object. The retail contribution band proves only that it is its own translation unit.

RVA(0x0016dda0, 0x3c)
_zdvec::_zdvec(size_t s, i32 l, i32 h, void* overflow) : _zvec(s, l, h, overflow) {
    init = vec;
    initcount = hi - lo + 1;
}

RVA_COMPGEN(0x0016dde0, 0x1e, ??_G_zdvec@@UAEPAXI@Z)

RVA_COMPGEN(0x0016de00, 0x5, ??1_zdvec@@UAE@XZ)
