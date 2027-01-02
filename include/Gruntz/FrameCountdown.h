#ifndef INCLUDE_REZ_FRAMECOUNTDOWN_H
#define INCLUDE_REZ_FRAMECOUNTDOWN_H

#include <Ints.h>

template<class T> inline void CountDown(T& remaining, const u32& elapsed) {
    if (elapsed >= static_cast<u32>(remaining)) {
        remaining = 0;
    } else {
        remaining -= elapsed;
    }
}

#endif // INCLUDE_REZ_FRAMECOUNTDOWN_H
