#include <StdAfx.h>

#include <rva.h>

#include <ZTools/ztools.h>

#include <string.h>

RVA(0x0016d850, 0x11e)

void zErrHandler::handle(void* o, const char* s, i32 e) {
    i32 rv;
    char buf[0xa0];
    if (mode == quickest) {
        evalue = static_cast<short>(e);
        return;
    }
    if (ndh != 0) {
        rv = srch(o);
    } else {
        rv = -1;
    }
    if (rv == -1) {
        if (mode == fcall) {

            strcpy(buf, id);

            strncat(buf, s, 0x4f);
            default_ef(buf, e);
        } else if (mode == logging) {
            evalue = static_cast<short>(e);
        }
    } else {
        if (mode == fcall) {
            dl[rv].handler(s, e);
        } else if (mode == logging) {
            dl[rv].lasterr = static_cast<short>(e);
        }
    }
}
