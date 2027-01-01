#include <CryptMgr/StdAfx.h>

#include <rva.h>

#include <CryptMgr/CryptMgr.h>

#include <CryptMgr/Blowfish.h>

#include <string.h>

RVA(0x0016f680, 0x3)
CCryptMgr::CCryptMgr() {}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0016f690, 0x18)
CCryptMgr::CCryptMgr(char* key) {
    InitializeBlowfish((UBYTE_08bits*)key, sizeof(key));
}

RVA(0x0016f6b0, 0x1)
CCryptMgr::~CCryptMgr() {}

RVA(0x0016f6c0, 0x12)
void CCryptMgr::SetKey(const char* key) {
    InitializeBlowfish((UBYTE_08bits*)key, sizeof(key));
}

RVA(0x0016f6e0, 0x76)
void CCryptMgr::Encrypt(istream& is, ostream& os) {
    int n = 0;
    char buf[8];

    while (!is.eof()) {
        memset(buf, 0, 8);
        is.read(buf, 8);
        n = is.gcount();
        Blowfish_encipher((UWORD_32bits*)buf, (UWORD_32bits*)&buf[4]);
        os.write(buf, 8);
    }
    os.put((char)n);
}

RVA(0x0016f760, 0x82)
void CCryptMgr::Decrypt(istream& is, ostream& os) {
    int n = 0;
    char buf[8];
    char tbuf[8];
    bool bFirstTime = true;

    // I know theres a better way - will fix later [Jpl]
    while (!is.eof()) {
        is.read(buf, 8);
        n = is.gcount();
        if (n == 1) {
            n = (int)buf[0];
        }
        if (!bFirstTime) {
            os.write(tbuf, n);
        } else {
            bFirstTime = false;
        }
        Blowfish_decipher((UWORD_32bits*)buf, (UWORD_32bits*)&buf[4]);
        memcpy(tbuf, buf, 8);
    }
}
