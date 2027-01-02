#include <StdAfx.h>

#include <rva.h>

#include <ZTools/ztools.h>

#include <string.h>

RVA(0x0016e360, 0x11a)
erf_t zErrHandler::set_ef(void* o, erf_t f) {
    i32 rv;
    if (f != NULL && ndh >= MAX_DEDICATED) {
        return NULL;
    }
    // Retail bug: srch is what sets slot. With an empty table slot still has its last value, and
    // the handler goes to a place where it is not found.
    rv = ndh ? srch(o) : -1;
    if (rv == -1) {
        if (f == NULL) {
            return NULL;
        }
        if (ndh != 0) {
            memmove(&dl[slot + 1], &dl[slot], (ndh - slot) * sizeof(_dhandler));
        }
        dl[slot].handler = f;
        dl[slot].object = o;
        dl[slot].lasterr = 0;
        ndh = ndh + 1;
        return NULL;
    } else {
        erf_t t = dl[rv].handler;
        if (f != NULL) {
            dl[rv].handler = f;
        } else {
            memmove(&dl[slot], &dl[slot + 1], (ndh - slot - 1) * sizeof(_dhandler));
            ndh = ndh - 1;
        }
        return t;
    }
}
