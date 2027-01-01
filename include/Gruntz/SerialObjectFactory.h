#ifndef GRUNTZ_SERIALOBJECTFACTORY_H
#define GRUNTZ_SERIALOBJECTFACTORY_H

#include <rva.h>

#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Ints.h>

class CGruntzMgr;
class CWap;
class CArchiver;

i32 RestoreGameFromFile(CGruntzMgr* mgr, char* path);

i32 __cdecl GameSerializationCallback(
    CWap* ctx,
    CArchiver* archive,
    SerialMode mode,
    LogicTypeId typeId,
    void* payload
);

#endif // GRUNTZ_SERIALOBJECTFACTORY_H
