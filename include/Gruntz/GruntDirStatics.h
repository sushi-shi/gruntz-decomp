#ifndef SRC_GRUNTZ_GRUNTDIRSTATICS_H
#define SRC_GRUNTZ_GRUNTDIRSTATICS_H

#include <Gruntz/GruntDirection.h>

static GruntDirectionCell N(0, 1, DIR_NORTH);
static GruntDirectionCell NE(0, 2, DIR_NORTHEAST);
static GruntDirectionCell E(1, 2, DIR_EAST);
static GruntDirectionCell SE(2, 2, DIR_SOUTHEAST);
static GruntDirectionCell S(2, 1, DIR_SOUTH);
static GruntDirectionCell SW(2, 0, DIR_SOUTHWEST);
static GruntDirectionCell W(1, 0, DIR_WEST);
static GruntDirectionCell NW(0, 0, DIR_NORTHWEST);
static GruntDirectionCell None(1, 1, DIR_CENTER);

#endif // SRC_GRUNTZ_GRUNTDIRSTATICS_H
