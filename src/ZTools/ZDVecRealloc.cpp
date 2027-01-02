#include <StdAfx.h>

#include <rva.h>

#include <ZTools/ztools.h>

#include <stdlib.h>
#include <string.h>

RVA(0x0016da80, 0x10b)
i32 _zdvec::realloc(i32 idx, i32 at) {
    char* p;
    if (idx < lo) {
        idx -= at;
        p = static_cast<char*>(::realloc(vec, (hi - idx + 1) * size));
        if (!p) {
            handle("out of memory", ERANGE);
            return 0;
        }
        i32 oldbytes = (hi - lo + 1) * size;
        i32 shift = lo - idx;
        initcount = shift;
        init = p;
        memmove(static_cast<char*>(init) + shift * size, p, oldbytes);
        memset(init, 0, initcount * size);
        lo = idx;
    } else {
        idx += at;
        p = static_cast<char*>(::realloc(vec, (idx - lo + 1) * size));
        if (!p) {
            handle("out of memory", ERANGE);
            return 0;
        }
        init = p + (hi - lo + 1) * size;
        initcount = idx - hi;
        memset(init, 0, initcount * size);
        hi = idx;
    }
    vec = p;
    // PROVEN: the integer status preserves the allocated-address bits on success.
    return reinterpret_cast<i32>(p);
}
