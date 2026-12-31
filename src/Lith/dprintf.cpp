#include <Lith/StdAfx.h>

#include <rva.h>

#include <Lith/dprintf.h>

#include <Lith/dprintfinternals.h>

#include <dos.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define BUFSIZE 256 // buffer size
#define CPL 80      // Number of characters per line
#define LPP 25      // number of lines per page
#define ATTR 0x700  // the monochrome video attribute for white on black

// pointer to B000
DATA(0x002bf84c)
unsigned short far* dprintfmonoscreen;

// current line
DATA(0x002bf8d4)
unsigned int dbprintfcurrentLine = 0;
// current char
DATA(0x002bf8d8)
unsigned int dprintfcurrentChar = 0;
DATA(0x002bf8dc)
dprintfOutputType dprintfOutType = DPRINTF_UNKNOWN;
DATA(0x002bf8e0)
FILE* dprintffile = NULL;

RVA_DYNINIT(0x00184b60, 0xa, dprintfinit)
RVA_DYNINIT(0x00184b70, 0xa, dprintfinit)
RVA_DYNINIT(0x00184b80, 0xe, dprintfinit)
RVA_DYNINIT(0x00184b90, 0xa, dprintfinit)
DATA(0x002bf848)
static dprintfinittype dprintfinit;

/***************************  LEVEL EXCLUDE ROUTINES ***************************/

RVA(0x00184ba0, 0x33)
BOOLEAN dprintfExcludeRegions::In(unsigned int Num) {
    unsigned int Loop;
    for (Loop = 0; Loop < NumRegions; Loop++) {
        if ((Num >= Ary[Loop].From) && (Num <= Ary[Loop].To)) {
            return TRUE;
        }
    }
    return FALSE;
}

RVA(0x00184be0, 0x24)
void dprintfExcludeRegions::Add(unsigned int From, unsigned int To) {
    if ((NumRegions + 1) < MaxExcludeRegions) {
        Ary[NumRegions].From = From;
        Ary[NumRegions].To = To;
        NumRegions++;
    }
}

RVA(0x00184c10, 0x136)
void dprintfExcludeRegions::Scan(char* Str) {
    char TmpStr[BUFSIZE];
    char* P;
    int From;
    int To;
    while (*Str != '\0') {
        Str = strstr(Str, "X");
        if (Str == NULL) {
            return;
        }
        Str = strpbrk(Str, "0123456789");
        if (Str == NULL) {
            return;
        }
        strcpy(TmpStr, Str);
        P = TmpStr;
        while (*P != '\0') {
            if ((*P >= '0') && (*P <= '9')) {
                P++;
                Str++;
            } else {
                *P = '\0';
            }
        }
        From = atol(TmpStr);
        if (*Str == '-') {
            Str = strpbrk(Str, "0123456789");
            if (Str == NULL) {
                return;
            }
            strcpy(TmpStr, Str);
            P = TmpStr;
            while (*P != '\0') {
                if ((*P >= '0') && (*P <= '9')) {
                    P++;
                    Str++;
                } else {
                    *P = '\0';
                }
            }
            To = atol(TmpStr);
        } else {
            To = From;
        }
        Add(From, To);
    }
}

DATA(0x002bf850)
dprintfExcludeRegions dprintfExReg;

/********************************  MONOCHROME ROUTINES *****************************/

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00184d50, 0x5f)
void dprintfmonoincline(void) {
    //  This is a local routine.  It increments the
    //  current line pointer and performs the scroll
    //  function if required.

    int i;
    dprintfcurrentChar = 0;
    dbprintfcurrentLine++;
    /* scroll the screen if required */
    if (dbprintfcurrentLine == LPP) {
        /* move lines 2 thru 25 up one line */
        for (i = CPL; i < (CPL * LPP); i++) {
            dprintfmonoscreen[i - CPL] = dprintfmonoscreen[i];
        }
        /* clear last line */
        for (i = CPL * (LPP - 1); i < (CPL * LPP); i++) {
            dprintfmonoscreen[i] = ATTR + ' ';
        }
        /* decrement current line pointer */
        dbprintfcurrentLine -= 1;
    }
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00184db0, 0x28)
void dprintfmonoclrscr(void)
// This is a local routine used to clear the
// screen and reposition the pointers
{
    int i;
    for (i = 0; i < (CPL * LPP); i++) {
        dprintfmonoscreen[i] = ATTR + ' ';
    }
    dbprintfcurrentLine = 0;
    dprintfcurrentChar = 0;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00184de0, 0xc)
void dprintfmonoprint(char far* message) {
    //  This function will display a string on the
    //  secondary monitor and generate a CR/LF if
    //  requested. Wrapping is supported and any
    //  string that extends past column 79 is wrapped
    //  around.  Scrolling is also supported once line
    //  25 is written to.

    OutputDebugString(message);
}

/********************************  GENERAL ROUTINES *****************************/

RVA(0x00184df0, 0x1)
void dprintfdoprint(char* Str) {}

RVA(0x00184e00, 0x55)
void dprintf(char* format, ...) {
    if ((dprintfOutType == DPRINTF_NOTHING) || (dprintfOutType == DPRINTF_UNKNOWN)) {
        return;
    }
    if (dprintfExReg.In(0)) {
        return;
    }

    va_list argptr;
    char buf[BUFSIZE];

    va_start(argptr, format);
    vsprintf(buf, format, argptr);
    va_end(argptr);

    dprintfdoprint(buf);
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00184e60, 0x6d)
void dprintf(int X, int Y, char* format, ...) {
    if ((dprintfOutType == DPRINTF_NOTHING) || (dprintfOutType == DPRINTF_UNKNOWN)) {
        return;
    }
    if (dprintfExReg.In(0)) {
        return;
    }

    dgotoxy(X, Y);

    va_list argptr;
    char buf[BUFSIZE];

    va_start(argptr, format);
    vsprintf(buf, format, argptr);
    va_end(argptr);

    dprintfdoprint(buf);
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00184ed0, 0x5b)
void dprintf(unsigned int Level, char* format, ...) {
    if ((dprintfOutType == DPRINTF_NOTHING) || (dprintfOutType == DPRINTF_UNKNOWN)) {
        return;
    }
    if (dprintfExReg.In(Level)) {
        return;
    }

    va_list argptr;
    char buf[BUFSIZE];

    va_start(argptr, format);
    vsprintf(buf, format, argptr);
    va_end(argptr);

    dprintfdoprint(buf);
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00184f30, 0x73)
void dprintf(unsigned int Level, int X, int Y, char* format, ...) {
    if ((dprintfOutType == DPRINTF_NOTHING) || (dprintfOutType == DPRINTF_UNKNOWN)) {
        return;
    }
    if (dprintfExReg.In(Level)) {
        return;
    }

    dgotoxy(X, Y);

    va_list argptr;
    char buf[BUFSIZE];

    va_start(argptr, format);
    vsprintf(buf, format, argptr);
    va_end(argptr);

    dprintfdoprint(buf);
}

RVA(0x00184fb0, 0x15)
void dgotoxy(int X, int Y) {
    dgotoxy(0, X, Y);
}

RVA(0x00184fd0, 0x1)
void dgotoxy(unsigned int Level, int X, int Y) {
    return;

    if (dprintfExReg.In(Level)) {
        return;
    }
    switch (dprintfOutType) {
        case DPRINTF_MONOCHROME:
            dbprintfcurrentLine = Y;
            dprintfcurrentChar = X;
            break;
        default:
            dprintfdoprint("\n");
            break;
    }
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00184fe0, 0xb)
void dclrscr() {
    dclrscr(0);
}

RVA(0x00184ff0, 0x1)
void dclrscr(unsigned int Level) {
    return;

    if (dprintfExReg.In(Level)) {
        return;
    }
    switch (dprintfOutType) {
        case DPRINTF_MONOCHROME:
            dbprintfcurrentLine = 0;
            dprintfcurrentChar = 0;
            dprintfmonoclrscr();
            break;
        default:
            dprintfdoprint("\n");
            break;
    }
}

RVA(0x00185000, 0x1a6)
dprintfinittype::dprintfinittype() {
    // set up initial variables
    dprintfExReg.NumRegions = 0;

    dprintfOutType = DPRINTF_NOTHING;

    dprintfOutType = DPRINTF_NOTHING;

    // search environment for flags
    char* Str = getenv("DPRINTF");
    if (Str != NULL) {
        char Buf[BUFSIZE];
        strcpy(Buf, Str); // this could be a problem if environment string is greater than BUFSIZE

        strupr(Buf); // convert buf to upper case
        if (strstr(Buf, "MONO") != NULL) {
            dprintfOutType = DPRINTF_MONOCHROME;
        }
        if (strstr(Buf, "FILE") != NULL) {
            dprintfOutType = DPRINTF_FILE;
        }
        if (strstr(Buf, "FILEAPPEND") != NULL) {
            dprintfOutType = DPRINTF_FILEAPPEND;
        }
        if (strstr(Buf, "COM1") != NULL) {
            dprintfOutType = DPRINTF_COM1;
        }
        if (strstr(Buf, "COM2") != NULL) {
            dprintfOutType = DPRINTF_COM2;
        }
        if (strstr(Buf, "STDOUT") != NULL) {
            dprintfOutType = DPRINTF_STDOUT;
        }
        if (strstr(Buf, "LPT1") != NULL) {
            dprintfOutType = DPRINTF_LPT1;
        }
        if (strstr(Buf, "LPT2") != NULL) {
            dprintfOutType = DPRINTF_LPT1;
        }
        if (strstr(Buf, "PRN") != NULL) {
            dprintfOutType = DPRINTF_PRN;
        }

        dprintfExReg.Scan(Buf);
    }

    dprintfOutType = DPRINTF_MONOCHROME;

    // open file if necessary
    switch (dprintfOutType) {
        case DPRINTF_FILE:
            dprintffile = fopen("DPRINTF.OUT", "w");
            if (dprintffile == NULL) {
                dprintfOutType = DPRINTF_NOTHING;
            }
            break;
        case DPRINTF_FILEAPPEND:
            dprintffile = fopen("DPRINTF.OUT", "w");
            fclose(dprintffile);
            break;

        case DPRINTF_LPT1:
            dprintffile = fopen("LPT1", "w");
            if (dprintffile == NULL) {
                dprintfOutType = DPRINTF_NOTHING;
            }
            break;
        case DPRINTF_LPT2:
            dprintffile = fopen("LPT2", "w");
            if (dprintffile == NULL) {
                dprintfOutType = DPRINTF_NOTHING;
            }
            break;
        case DPRINTF_PRN:
            dprintffile = fopen("PRN", "w");
            if (dprintffile == NULL) {
                dprintfOutType = DPRINTF_NOTHING;
            }
            break;
    }
}

RVA(0x001851b0, 0x23)
dprintfinittype::~dprintfinittype() {
    switch (dprintfOutType) {
        case DPRINTF_FILE:
        case DPRINTF_LPT1:
        case DPRINTF_LPT2:
        case DPRINTF_PRN:
            fclose(dprintffile);
            break;
    }
}
