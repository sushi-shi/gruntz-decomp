#ifndef GRUNTZ_GRUNTPICKUPINLINE_H
#define GRUNTZ_GRUNTPICKUPINLINE_H

#include <Gruntz/BattlezRouteMaskPreset.h>
#include <Gruntz/Grunt.h>

// The text of CGrunt::GetEquippedToolType, where a helper is missing in front: with the getter the
// inline budget of these callers is wrong.
#define ACTIVE_OR_SAVED_TOOL(grunt)                                                                \
    ((grunt->GetActivePickupType() <= PICKUP_TOOLZ_LAST) ? grunt->GetActivePickupType()            \
                                                         : grunt->GetSavedToolType())

#define SAVED_OR_ACTIVE_TOOL(grunt)                                                                \
    ((grunt->GetActivePickupType() > PICKUP_TOOLZ_LAST) ? grunt->GetSavedToolType()                \
                                                        : grunt->GetActivePickupType())

#define ADD_BATTLEZ_TRAVERSAL_FLAGS(grunt, flags)                                                  \
    {                                                                                              \
        if ((grunt)->GetEquippedToolType() == PICKUP_TOOB) {                                       \
            (flags) |= BATTLEZ_ROUTE_TOOB_TRAVERSAL;                                               \
        } else if ((grunt)->GetEquippedToolType() == PICKUP_SPRING) {                              \
            (flags) |= BATTLEZ_ROUTE_SPRING_TRAVERSAL;                                             \
        } else if ((grunt)->GetEquippedToolType() == PICKUP_WINGZ) {                               \
            (flags) |= BATTLEZ_ROUTE_WINGZ_TRAVERSAL;                                              \
        }                                                                                          \
    }

#endif // GRUNTZ_GRUNTPICKUPINLINE_H
