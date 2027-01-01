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

// @identity-TODO: our name. CDynamic::WriteSnapshot asks an object of CLASSID_CALLBACKOBJ for
// its type through the virtual behind CSprite's last one. No class of Gruntz answers that id,
// and the callback that would make such an object gives none.
class CCallbackObject : public CSprite {
public:
    virtual i32 GetSerialTypeId();
};

#endif // GRUNTZ_WAP_CALLBACKOBJECT_H
