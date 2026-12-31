#include <StdAfx.h>

#include <rva.h>

#include <ZTools/Error.h>

// @identity-TODO: the original zTools file of __ip is unknown; the NOLF library carries only
// __cipp.cpp, so this file name follows that sibling.
RVA(0x0016d990, 0x3)
__declspec(naked) unsigned long __ip() {
    __asm {
        pop  eax
        push eax
        ret
    }
}
