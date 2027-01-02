#include <StdAfx.h>

#include <rva.h>

#include <ZTools/ztools.h>

DATA(0x002bf420)
erf_t zMinErr::ef = NULL;
DATA(0x002bf424)
i32 zMinErr::_quiet = 0;
DATA(0x002bf428)
unsigned long zMinErr::caller_ip = 0;

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0016d970, 0x17)
zMinErr::zMinErr() {
    if (zMinErr::ef == NULL) {
        ef = catcher;
    }
}
