#include <StdAfx.h>

#include <rva.h>

#include <ZTools/ztools.h>

RVA_DYNINIT(0x0016e180, 0x5, zErrHandler::dl)
RVA_DYNINIT(0x0016e190, 0x1, zErrHandler::dl)
DATA(0x002bf498)
_dhandler zErrHandler::dl[32];
DATA(0x002bf618)
i32 zErrHandler::ndh = 0;

RVA(0x0016e1a0, 0x23)
zErrHandler::zErrHandler(const char* s) {
    mode = fcall;
    prevmode = fcall;

    default_ef = zMinErr::catcher;
    evalue = 0;
    id = s;
}
