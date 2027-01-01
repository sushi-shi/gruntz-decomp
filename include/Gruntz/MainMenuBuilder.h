#ifndef GRUNTZ_GRUNTZ_MAINMENUBUILDER_H
#define GRUNTZ_GRUNTZ_MAINMENUBUILDER_H

#include <Gruntz/GruntDirStatics.h>
#include <Ints.h>

class CMenuTree;

static CRect s_rcVersion(5, 453, 635, 478);

b32 BuildMainMenu(CMenuTree* menuTree, i32 previousStateId);

#endif // GRUNTZ_GRUNTZ_MAINMENUBUILDER_H
