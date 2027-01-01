#include <StdAfx.h>

#include <rva.h>

#include <ZTools/BitSet.h>

#include <stdlib.h>

// @identity-TODO: the original zTools file name is unknown; no surviving library carries this
// object. Claw and Get Medieval keep it away from the other members of its class.

RVA(0x0016d2a0, 0x26)
zBitSet::~zBitSet() {
    if (m_capacity > UPB) {
        free(m_words);
    }
}

RVA_COMPGEN(0x0016d2d0, 0x1e, ??_GzBitSet@@UAEPAXI@Z)
