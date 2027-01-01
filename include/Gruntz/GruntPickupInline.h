#ifndef GRUNTZ_GRUNTPICKUPINLINE_H
#define GRUNTZ_GRUNTPICKUPINLINE_H

#include <Gruntz/BattlezRouteMaskPreset.h>
#include <Gruntz/Grunt.h>

#define EQUIPPED_TOOL_TERNARY_LE(grunt)                                                            \
    ((grunt->GetActivePickupType() <= PICKUP_EQUIPPABLE_LAST) ? grunt->GetActivePickupType()       \
                                                              : grunt->GetSavedToolType())

#define EQUIPPED_TOOL_TERNARY_GT(grunt)                                                            \
    ((grunt->GetActivePickupType() > PICKUP_EQUIPPABLE_LAST) ? grunt->GetSavedToolType()           \
                                                             : grunt->GetActivePickupType())

#define EQUIPPED_TOOL_OF_TERNARY_LE(grunt, activePickupType)                                       \
    ((activePickupType <= PICKUP_EQUIPPABLE_LAST) ? activePickupType : grunt->GetSavedToolType())

#define ADD_BATTLEZ_TRAVERSAL_FLAGS(grunt, flags)                                                  \
    {                                                                                              \
        PickupType prim = (grunt)->GetActivePickupType();                                          \
        if (EQUIPPED_TOOL_OF_TERNARY_LE((grunt), prim) == PICKUP_TOOB) {                           \
            (flags) |= BATTLEZ_ROUTE_TOOB_TRAVERSAL;                                               \
        } else if ((grunt)->ResolveEquippedToolType(prim) == PICKUP_SPRING) {                      \
            (flags) |= BATTLEZ_ROUTE_SPRING_TRAVERSAL;                                             \
        } else if ((grunt)->ResolveEquippedToolType(prim) == PICKUP_WINGZ) {                       \
            (flags) |= BATTLEZ_ROUTE_WINGZ_TRAVERSAL;                                              \
        }                                                                                          \
    }

#endif // GRUNTZ_GRUNTPICKUPINLINE_H
