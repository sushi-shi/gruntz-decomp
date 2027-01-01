#ifndef GRUNTZ_GRUNTPICKUPINLINE_H
#define GRUNTZ_GRUNTPICKUPINLINE_H

#include <Gruntz/BattlezRouteMaskPreset.h>
#include <Gruntz/Grunt.h>

#define ACTIVE_OR_SAVED_TOOL(grunt)                                                                \
    ((grunt->GetActivePickupType() <= PICKUP_EQUIPPABLE_LAST) ? grunt->GetActivePickupType()       \
                                                              : grunt->GetSavedToolType())

#define SAVED_OR_ACTIVE_TOOL(grunt)                                                                \
    ((grunt->GetActivePickupType() > PICKUP_EQUIPPABLE_LAST) ? grunt->GetSavedToolType()           \
                                                             : grunt->GetActivePickupType())

#define ACTIVE_OR_SAVED_TOOL_OF(grunt, activePickupType)                                           \
    ((activePickupType <= PICKUP_EQUIPPABLE_LAST) ? activePickupType : grunt->GetSavedToolType())

#define ADD_BATTLEZ_TRAVERSAL_FLAGS(grunt, flags)                                                  \
    {                                                                                              \
        PickupType prim = (grunt)->GetActivePickupType();                                          \
        if (ACTIVE_OR_SAVED_TOOL_OF((grunt), prim) == PICKUP_TOOB) {                               \
            (flags) |= BATTLEZ_ROUTE_TOOB_TRAVERSAL;                                               \
        } else if ((grunt)->ResolveEquippedToolType(prim) == PICKUP_SPRING) {                      \
            (flags) |= BATTLEZ_ROUTE_SPRING_TRAVERSAL;                                             \
        } else if ((grunt)->ResolveEquippedToolType(prim) == PICKUP_WINGZ) {                       \
            (flags) |= BATTLEZ_ROUTE_WINGZ_TRAVERSAL;                                              \
        }                                                                                          \
    }

#endif // GRUNTZ_GRUNTPICKUPINLINE_H
