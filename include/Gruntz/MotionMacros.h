#ifndef GRUNTZ_GRUNTZ_MOTIONMACROS_H
#define GRUNTZ_GRUNTZ_MOTIONMACROS_H

#include <Lith/BDefs.h>

// The step keeps its parentheses: they fix the operand order of the addition.
#define STEP_AXIS(arrivalVel, v, a, s, vmax, loBand, hiBand, posClamp, scr)                        \
    do {                                                                                           \
        double step0 = dt * a;                                                                     \
        double t = (v - step0 * -0.5) * dt;                                                        \
        (scr) = t;                                                                                 \
        do {                                                                                       \
            double c;                                                                              \
            if (t > vmax) {                                                                        \
                c = vmax;                                                                          \
            } else if (t < -vmax) {                                                                \
                c = -vmax;                                                                         \
            } else {                                                                               \
                break;                                                                             \
            }                                                                                      \
            (scr) = c;                                                                             \
            v = arrivalVel(c + s);                                                                 \
        } while (0);                                                                               \
        double oldS = s;                                                                           \
        s += (scr);                                                                                \
        if (s > hiBand) {                                                                          \
            v = arrivalVel(hiBand);                                                                \
            (scr) = hiBand - oldS;                                                                 \
            s = hiBand;                                                                            \
        } else if (s < loBand) {                                                                   \
            v = arrivalVel(loBand);                                                                \
            (scr) = loBand - oldS;                                                                 \
            s = loBand;                                                                            \
        } else {                                                                                   \
            v += step0;                                                                            \
        }                                                                                          \
        if (v > posClamp)                                                                          \
            v = posClamp;                                                                          \
    } while (0)

#endif // GRUNTZ_GRUNTZ_MOTIONMACROS_H
