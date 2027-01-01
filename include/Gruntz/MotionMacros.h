#ifndef GRUNTZ_GRUNTZ_MOTIONMACROS_H
#define GRUNTZ_GRUNTZ_MOTIONMACROS_H

#include <Lith/BDefs.h>

#define ARRIVAL_V(v, a, s, target)                                                                 \
    do {                                                                                           \
        double targetPosition = (target);                                                          \
        double nv;                                                                                 \
        if (a == 0.0) {                                                                            \
            nv = v;                                                                                \
        } else {                                                                                   \
            double distance = targetPosition - (s);                                                \
            double disc = max(0.0, SQR(v) - distance * a * -2.0);                                  \
            double r = sqrt(disc);                                                                 \
            nv = (v > 0.0) ? r : -r;                                                               \
        }                                                                                          \
        v = nv;                                                                                    \
    } while (0)

#define STEP_AXIS(v, a, s, vmax, loBand, hiBand, posClamp, scr)                                    \
    do {                                                                                           \
        double step0 = dt * a;                                                                     \
        double t = (v - step0 * -0.5) * dt;                                                        \
        scr = t;                                                                                   \
        do {                                                                                       \
            double c;                                                                              \
            if (t > vmax) {                                                                        \
                c = vmax;                                                                          \
            } else if (t < -vmax) {                                                                \
                c = -vmax;                                                                         \
            } else {                                                                               \
                break;                                                                             \
            }                                                                                      \
            scr = c;                                                                               \
            ARRIVAL_V(v, a, s, c + s);                                                             \
        } while (0);                                                                               \
        double oldS = s;                                                                           \
        s += scr;                                                                                  \
        if (s > hiBand) {                                                                          \
            ARRIVAL_V(v, a, s, hiBand);                                                            \
            scr = hiBand - oldS;                                                                   \
            s = hiBand;                                                                            \
        } else if (s < loBand) {                                                                   \
            ARRIVAL_V(v, a, s, loBand);                                                            \
            scr = loBand - oldS;                                                                   \
            s = loBand;                                                                            \
        } else {                                                                                   \
            v += step0;                                                                            \
        }                                                                                          \
        if (v > posClamp)                                                                          \
            v = posClamp;                                                                          \
    } while (0)

#endif // GRUNTZ_GRUNTZ_MOTIONMACROS_H
