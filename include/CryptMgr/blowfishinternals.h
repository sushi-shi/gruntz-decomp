#ifndef GRUNTZ_CRYPTMGR_BLOWFISHINTERNALS_H
#define GRUNTZ_CRYPTMGR_BLOWFISHINTERNALS_H

// The head of blowfish.cpp: the reference program's blowfish.h, which the
// original file holds pasted in front of its tables.

#define ORDER_DCBA 1

/*********************blowfish.h********************/

/* $Id: blowfish.h,v 1.3 1995/01/23 12:38:02 pr Exp pr $*/

#define MAXKEYBYTES 56 /* 448 bits */
#define bf_N 16
#define noErr 0
#define DATAERROR -1
#define KEYBYTES 8
#define subkeyfilename "Blowfish.dat"

#define UWORD_32bits unsigned long
#define UWORD_16bits unsigned short
#define UBYTE_08bits unsigned char

/* choose a byte order for your hardware */
/* ABCD - big endian - motorola */
#ifdef ORDER_ABCD
union aword {
    UWORD_32bits word;
    UBYTE_08bits byte[4];
    struct {
        unsigned int byte0 : 8;
        unsigned int byte1 : 8;
        unsigned int byte2 : 8;
        unsigned int byte3 : 8;
    } w;
};
#endif /* ORDER_ABCD */

/* DCBA - little endian - intel */
#ifdef ORDER_DCBA
union aword {
    UWORD_32bits word;
    UBYTE_08bits byte[4];
    struct {
        unsigned int byte3 : 8;
        unsigned int byte2 : 8;
        unsigned int byte1 : 8;
        unsigned int byte0 : 8;
    } w;
};
#endif /* ORDER_DCBA */

/* BADC - vax */
#ifdef ORDER_BADC
union aword {
    UWORD_32bits word;
    UBYTE_08bits byte[4];
    struct {
        unsigned int byte1 : 8;
        unsigned int byte0 : 8;
        unsigned int byte3 : 8;
        unsigned int byte2 : 8;
    } w;
};
#endif /* ORDER_BADC */

short opensubkeyfile(void);
unsigned long F(unsigned long x);
void Blowfish_encipher(unsigned long* xl, unsigned long* xr);
void Blowfish_decipher(unsigned long* xl, unsigned long* xr);
short InitializeBlowfish(unsigned char key[], short keybytes);

#endif // GRUNTZ_CRYPTMGR_BLOWFISHINTERNALS_H
