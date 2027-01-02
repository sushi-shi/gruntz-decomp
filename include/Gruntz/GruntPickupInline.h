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

#endif // GRUNTZ_GRUNTPICKUPINLINE_H
