#include <StdAfx.h>

#include <rva.h>

#include <ZTools/Error.h>

RVA(0x0016d990, 0x3)
__declspec(naked) unsigned long __ip() {
    __asm {
        pop  eax
        push eax
        ret
    }
}
