#include <FaderMgr/StdAfx.h>

#include <rva.h>

#include <FaderMgr/Fader.h>
#include <Ints.h>

#include <stdlib.h>

RVA(0x00182940, 0x13c)
void ScatterSamples(i32* out, i32 start, i32 end, i32 seed) {
    if (start > end) {
        return;
    }
    if (start == end) {
        return;
    }

    i32 span = end - start;
    i32 prime;
    for (i32 candidate = span; candidate < 100000; candidate++) {
        if (IsPrime(candidate)) {
            prime = candidate;
            break;
        }
    }

    b32* used = new b32[prime];
    if (used == NULL) {
        return;
    }

    i32 i;
    i32 sample;
    i32 step;
    for (i32 root = 1; root < prime - 1; root++) {
        b32 isGenerator = true;
        for (i = 0; i < prime; i++) {
            used[i] = false;
        }
        sample = seed;
        for (i = 0; i < prime - 1; i++) {
            sample = (root * sample) % prime;
            if (used[sample - 1]) {
                isGenerator = false;
                break;
            }
            used[sample - 1] = true;
        }
        if (isGenerator) {
            step = root;
            break;
        }
    }

    sample = seed;
    for (i = 0; i < prime; i++) {
        sample = (step * sample) % prime;
        if (sample - 1 <= span) {
            *out++ = __max(0, __min(sample + start - 1, end));
        }
    }

    delete[] used;
}

RVA(0x00182a80, 0x2e)
b32 IsPrime(i32 n) {
    for (i32 divisor = 2; divisor < n; divisor++) {
        if (n % divisor == 0) {
            return false;
        }
    }
    return true;
}
