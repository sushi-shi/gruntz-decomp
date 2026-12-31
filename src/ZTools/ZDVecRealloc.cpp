#include <StdAfx.h>

#include <rva.h>

#include <ZTools/ZVec.h>

#include <stdlib.h>
#include <string.h>

// @identity-TODO: the original zTools file name is unknown; no surviving library carries this
// object. The retail contribution band proves only that it is its own translation unit.

DATA(0x0021adf4)
char g_out_of_memory[] = "out of memory";

RVA(0x0016da80, 0x10b)
i32 _zdvec::realloc(i32 idx, i32 at) {
    char* p;
    if (idx < lo) {
        idx -= at;
        p = static_cast<char*>(::realloc(vec, (hi - idx + 1) * size));
        if (!p) {
            handle(g_out_of_memory, 0x22);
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
            handle(g_out_of_memory, 0x22);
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
