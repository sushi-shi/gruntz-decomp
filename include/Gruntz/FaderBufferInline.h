#ifndef GRUNTZ_GRUNTZ_FADERBUFFERINLINE_H
#define GRUNTZ_GRUNTZ_FADERBUFFERINLINE_H

#include <Ints.h>

static inline void CopyBytes(u8* dst, const u8* src, i32 count) {
    while (count-- > 0) {
        *dst++ = *src++;
    }
}

static inline void ClearBytes(u8* dst, i32 count) {
    while (count-- > 0) {
        *dst++ = 0;
    }
}

#endif // GRUNTZ_GRUNTZ_FADERBUFFERINLINE_H
