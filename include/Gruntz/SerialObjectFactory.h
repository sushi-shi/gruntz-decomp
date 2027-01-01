#ifndef GRUNTZ_SERIALOBJECTFACTORY_H
#define GRUNTZ_SERIALOBJECTFACTORY_H

#include <rva.h>

#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Ints.h>

class CGruntzMgr;
class CWap;
class CArchiver;

b32 Archive_Load(CGruntzMgr* mgr, const char* path);

b32 __cdecl GameSerializationCallback(
    CWap* world,
    CArchiver* archive,
    SerialMode mode,
    LogicTypeId typeId,
    void* payload
);

#endif // GRUNTZ_SERIALOBJECTFACTORY_H
