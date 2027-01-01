#ifndef GRUNTZ_WAP_CALLBACKOBJECT_H
#define GRUNTZ_WAP_CALLBACKOBJECT_H

#include <rva.h>

#include <DDrawMgr/Logic.h>
#include <Gruntz/AniAdvanceCursor.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/UserLogic.h>
#include <Gruntz/WwdGridIter.h>
#include <Ints.h>
#include <Wap32/WapObj.h>

class CWap;

struct WwdSnapshot {
    i32 m_id;
    i32 m_objectId;
    LoadableClassId m_classId;
    i32 m_serialTypeId;
    LogicTypeId m_logicTypeId;
    char m_logicTypeName[0x80];
    i32 m_screenX;
    i32 m_screenY;
    i32 m_sortKey;
};

class CImageSet;

class CImage;
class CVirtPage;
class CSound;

// @identity-TODO
// The live callback-object snapshot branch proves slot 16, but the concrete owner
// remains absent from RTTI, allocation sites, and the factory, whose mode-10 arm
// returns failure without constructing an object.
class CCallbackObject : public CSprite {
public:
    virtual i32 GetSerialTypeId();
};

#endif // GRUNTZ_WAP_CALLBACKOBJECT_H
