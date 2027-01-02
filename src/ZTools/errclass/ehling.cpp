#include <StdAfx.h>

#include <rva.h>

#include <ZTools/ztools.h>

RVA_DYNINIT(0x0016d9a0, 0x5, _)
RVA_DYNINIT(0x0016d9b0, 0x10, _)
DATA(0x002bf430)
static zErrHandler _("Global Error: ");

DATA(0x002bf448)
char* zErrHandling::_inval;
DATA(0x002bf44c)
char* zErrHandling::_overflow;
DATA(0x002bf450)
char* zErrHandling::_range;
DATA(0x002bf454)
char* zErrHandling::_nullparg;
DATA(0x002bf458)
char* zErrHandling::_exists;
DATA(0x002bf45c)
char* zErrHandling::_badarg;
DATA(0x002bf460)
char* zErrHandling::_nosuch;
DATA(0x002bf464)
char* zErrHandling::_nomem;

RVA(0x0016d9c0, 0x75)
RVA_COMPGEN(0x0016da40, 0x1e, ??_GzErrHandling@@UAEPAXI@Z)
zErrHandling::zErrHandling(zErrHandler* p)

    : hp(p ? p : &_) {

    if (_nomem == NULL) {
        _nomem = "Out of memory";
        _inval = "Data structure is invalid";
        _overflow = "Overflow";
        _nosuch = "No such file, handle or object";
        _range = "Out of range";
        _exists = "Target alrready exisits";
        _nullparg = "Null pointer argument";
        _badarg = "Bad argument value";
    }
}

RVA(0x0016da60, 0x12)
zErrHandling::~zErrHandling() {

    hp->set_ef(this, NULL);
}
