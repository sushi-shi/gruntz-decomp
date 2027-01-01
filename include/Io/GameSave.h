#ifndef GRUNTZ_IO_GAMESAVE_H
#define GRUNTZ_IO_GAMESAVE_H

#include <rva.h>

#include <Enums.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/SerialObjectFactory.h>
#include <Ints.h>

class CGruntzMgr;
i32 Archive_Save(CGruntzMgr* gameMgr, const char* name);

extern i32 g_saveGameInfo[0x24];

#endif // GRUNTZ_IO_GAMESAVE_H
