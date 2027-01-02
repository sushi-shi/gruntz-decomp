#include <StdAfx.h>

#include <rva.h>

#include <ZTools/ztools.h>

RVA(0x0016e0f0, 0x4)
__declspec(naked) unsigned long __caller_ip() {
    __asm {
        mov eax, [ebp + 4]
        ret
    }
}
