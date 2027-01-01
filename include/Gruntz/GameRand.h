#ifndef GRUNTZ_GAMERAND_H
#define GRUNTZ_GAMERAND_H

#include <Ints.h>

#include <stdlib.h>

__inline i32 GetRandom(i32 range) {
    if (range == -1) {
        return rand() % 2 - 1;
    }
    return rand() % (range + 1);
}

__inline i32 GetRandom(i32 lo, i32 hi) {
    if ((hi - lo + 1) == 0) {
        if (rand() & 1) {
            return lo;
        } else {
            return hi;
        }
    }
    return (rand() % (hi - lo + 1)) + lo;
}

#endif // GRUNTZ_GAMERAND_H
