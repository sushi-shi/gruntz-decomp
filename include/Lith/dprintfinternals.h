#ifndef __DPRINTFINTERNALS_H
#define __DPRINTFINTERNALS_H

#include <Enums.h>

GZ_ENUM_BEGIN(dprintfOutputType)
    DPRINTF_UNKNOWN = 0,
    DPRINTF_NOTHING = 1,
    DPRINTF_MONOCHROME = 2,
    DPRINTF_COM1 = 3,
    DPRINTF_COM2 = 4,
    DPRINTF_FILE = 5,
    DPRINTF_FILEAPPEND = 6,
    DPRINTF_STDOUT = 7,
    DPRINTF_LPT1 = 8,
    DPRINTF_LPT2 = 9,
    DPRINTF_PRN = 10
GZ_ENUM_END(dprintfOutputType)

class dprintfinittype {
public:
    dprintfinittype();
    ~dprintfinittype();
};

#define MaxExcludeRegions 16

class dprintfFromTo {
public:
    unsigned int From;
    unsigned int To;
};

class dprintfExcludeRegions {
public:
    unsigned int NumRegions;
    dprintfFromTo Ary[MaxExcludeRegions];
    BOOLEAN In(unsigned int Num);
    void Add(unsigned int From, unsigned int To);
    // scans a string and adds excludes for all x=from-to or x=num
    void Scan(char* Str);
};

#endif
