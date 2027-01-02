#ifndef GRUNTZ_GRUNTZ_ARCHIVE_H
#define GRUNTZ_GRUNTZ_ARCHIVE_H

#include <rva.h>

#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Ints.h>

class CGruntzMgr;
class CWap;
class CArchiver;

i32 Archive_Save(CGruntzMgr* gameMgr, const char* name);
b32 Archive_Load(CGruntzMgr* mgr, const char* path);

b32 __cdecl GameSerializationCallback(
    CWap* world,
    CArchiver* archive,
    SerialMode mode,
    LogicTypeId typeId,
    void* payload
);

extern i32 g_saveGameInfo[0x24];

#endif // GRUNTZ_GRUNTZ_ARCHIVE_H
