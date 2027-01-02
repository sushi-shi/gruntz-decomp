#include <StdAfx.h>

#include <rva.h>

#include <ZTools/ztools.h>

#include <stdlib.h>

RVA(0x0016e220, 0x139)
void zMinErr::catcher(const char* prefix, i32 e) {
    char numbuf[10];
    char* en = &numbuf[9];
    *en = 0;
    if (e != 0) {
        do {
            *--en = static_cast<char>((e % 10)) + '0';
            e = e / 10;
        } while (e != 0);
    }

    char buf[0x54];
    char* q = buf;
    while (0 != *prefix) {
        if (q >= &buf[0x40]) {
            break;
        }
        *q++ = *prefix++;
    }
    const char* s;
    s = " - error #";
    while (*s != 0) {
        *q++ = *s++;
    }
    while (*en != 0) {
        *q++ = *en++;
    }
    s = " Caller IP = ";
    while (*s != 0) {
        *q++ = *s++;
    }

    u32 v = 0xffff & caller_ip;
    char* hp = &numbuf[9];
    *hp = 0;
    i32 i;
    i = 7;
    do {

        --hp;
        i32 digit = v & 0xf;
        *hp = static_cast<char>((digit > 9 ? digit + 0x37 : digit + 0x30));
        v >>= 4;
        if (4 == i) {
            break;
        }
    } while (i-- != 0);
    caller_ip = v;
    while (*hp != 0) {
        *q++ = *hp++;
    }
    *q++ = '\n';
    *q = 0;

    MessageBeep(MB_OK);
    MessageBoxA(NULL, buf, "C++ Tools error handler", MB_TASKMODAL | MB_ICONHAND);
    FatalAppExitA(0, "The error handler terminated the application");
    exit(1);
}
