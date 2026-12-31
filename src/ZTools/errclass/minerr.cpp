#include <StdAfx.h>

#include <rva.h>

#include <ZTools/Error.h>

DATA(0x002bf420)
erf_t zMinErr::ef;

DATA(0x002bf428)
unsigned long zMinErr::caller_ip;

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0016d970, 0x17)
zMinErr::zMinErr() {
    if (zMinErr::ef == NULL) {
        ef = catcher;
    }
}
