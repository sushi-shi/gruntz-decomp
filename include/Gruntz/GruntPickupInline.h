#ifndef GRUNTZ_GRUNTPICKUPINLINE_H
#define GRUNTZ_GRUNTPICKUPINLINE_H

#include <Gruntz/BattlezRouteMaskPreset.h>
#include <Gruntz/Grunt.h>

// The text of CGrunt::GetEquippedToolType for RouteToNearbyEnemy, whose inline budget is wrong with
// the getter.
#define ACTIVE_OR_SAVED_TOOL(grunt)                                                                \
    ((grunt->GetActivePickupType() <= PICKUP_TOOLZ_LAST) ? grunt->GetActivePickupType()            \
                                                         : grunt->GetSavedToolType())

#endif // GRUNTZ_GRUNTPICKUPINLINE_H
