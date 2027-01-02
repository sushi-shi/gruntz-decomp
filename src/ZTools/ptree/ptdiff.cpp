#include <StdAfx.h>

#include <rva.h>

#include <ZTools/ztools.h>

RVA(0x0016e480, 0x3e)
int zPTree::diffpos(const char* a, const char* b) {
    int i = 0;
    while (*a == *b) {
        i += 8;
        ++a;
        ++b;
    }
    int t = *a ^ *b;
    int j = 0;
    while (!(t & 1)) {
        t >>= 1;
        ++j;
    }
    return j + i;
}
