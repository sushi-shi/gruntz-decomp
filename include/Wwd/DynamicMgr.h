#ifndef GRUNTZ_DDRAWMGR_CDYNAMICMGR_H
#define GRUNTZ_DDRAWMGR_CDYNAMICMGR_H

#include <rva.h>

#include <Enums.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Ints.h>
#include <Utils/MapTyped.h>
#include <Wap32/WapObj.h>
#include <Wwd/DynamicMgrFlags.h>
#include <Wwd/WwdGameObjectFlags.h>
#include <Wwd/WwdObjectType.h>

class CLogic;
class CDynamic;
class CSprite;
class CContainerObject;
class CDotObject;
class CDeferredObject;
class CPage;
class CVirtPage;

class CDynamicMgr : public CWapObj {
public:
    CDynamicMgr(CWap* owner);

    virtual ~CDynamicMgr() OVERRIDE;
    virtual b32 IsValid() OVERRIDE;
    virtual b32 Init() OVERRIDE;
    virtual void Term() OVERRIDE;
    virtual unsigned long GetType() OVERRIDE;

    virtual void UpdateObjects(b32 advanceClock);
    virtual void RenderChildren(CVirtPage* target);

    virtual void BltDirtyChildren(CVirtPage* dst, CVirtPage* src);

    virtual void BltDirtyChildrenEx(CPage* dst, CVirtPage* src, CVirtPage* restoreSrc);
    virtual void BltDirtyChildRegions(CVirtPage* dst, CVirtPage* src, CVirtPage* restoreSrc);
    virtual void InvalidateLastDirtyRects();
    virtual void DestroyChildren();
    virtual void CollideBroadcast();

    CDotObject* CreateDotObject(
        int id,
        int x,
        int y,
        int sortKey,
        CLogic* logicTemplate,
        int dotColor,
        int objectFlags
    );
    CDeferredObject*
    CreateDeferredObject(int id, int sortKey, CLogic* logicTemplate, int objectFlags);
    CSprite*
    CreateSpriteObject(int id, int x, int y, int sortKey, CLogic* logicTemplate, int objectFlags);
    CContainerObject* CreateContainerObject(
        int id,
        int x,
        int y,
        int sortKey,
        CLogic* logicTemplate,
        int objectFlags
    );

    CDotObject* CreateNamedDotObject(
        int id,
        int x,
        int y,
        int sortKey,
        const char* name,
        int dotColor,
        int objectFlags
    );
    CDeferredObject*
    CreateNamedDeferredObject(int id, int sortKey, const char* name, int objectFlags);
    CContainerObject* CreateNamedContainerObject(
        int id,
        int x,
        int y,
        int sortKey,
        const char* name,
        int objectFlags
    );

    CSprite* CreateSprite(i32 id, i32 x, i32 y, i32 sortKey, const char* name, i32 objectFlags);

    b32 AddObject(CDynamic* obj);
    b32 AddNamedSprite(CSprite* obj, i32 x, i32 y, i32 sortKey, const char* name, i32 objectFlags);

    b32 LoadObjects(CArchiver* ar, u32 count, u32 flags);

    void UnregisterObjectAt(POSITION pos, CDynamic* obj);
    void DeactivateObjectAt(POSITION pos, CDynamic* obj);
    void RegisterObjectId(CDynamic* obj);
    void PruneList();
    i32 CountSerializableObjects();

    b32 DispatchSerializationToObjects(CArchiver* ar, SerialMode mode, u32 flags);
    b32 WriteObjectSnapshots(CArchiver* ar, u32 flags);
    b32 SerializeObjects(CArchiver* ar, u32 flags);
    b32 DeserializeObjects(CArchiver* ar, u32 count, u32 flags);
    i32 PruneOrphans();
    void RemoveAndDelete(CDynamic* obj);
    void ReinsertSorted(CDynamic* obj);
    void InsertSorted(CDynamic* obj, b32 addToMaps);
    b32 CheckSortOrder();
    CDynamic* FindById(i32 id);
    CDynamic* FindSpriteById(i32 id);
    CDynamic* FindByLogicRecord(i32 id, CLogic* logicRecord);
    CDynamic* FindByIdAndObjectType(i32 id, GZ_ENUM_PARAM(WwdObjectType, u32) objectType);

    CDynamic* Find(i32 id, const char* key);
    BOOL LookupRegisteredObject(i32 objectId, CDynamic*& object) {
        return MapLookupById(m_objectsById, objectId, object);
    }

    CDynamic* GetObjectById(i32 objectId) {
        CDynamic* found = NULL;
        if (MapLookupById(m_objectsById, objectId, found) == false) {
            return NULL;
        }
        if (found == NULL) {
            return NULL;
        }
        return found;
    }
    CSprite* GetSpriteById(i32 objectId);

    CDynamic* FindByObjectId(i32 objectId);
    CDynamic* FindSpriteByObjectId(i32 objectId);
    b32 IsIdUnique(i32 id);
    i32 CountById(i32 id);
    i32 ComputeChecksum();

    CObList m_list;

    CObList* GetList() {
        return &m_list;
    }

    i32 GetCount() const {
        return m_list.GetCount();
    }

    POSITION GetHeadPosition() const {
        return m_list.GetHeadPosition();
    }

    inline CDynamic* GetFirstObject();
    inline CDynamic* GetNextObject();
    CDynamic* GetNextObject(POSITION& pos);
    CDynamic* HeadChild() const;
    CMapPtrToPtr m_activeObjectsById;
    CMapPtrToPtr m_objectsById;

    POSITION m_walkCursor;

    POSITION m_spriteScanCursor;

    void DrawObjectDebugGeometry();
    void DrawObjectSortKeys();

    void ClearChildren();

    b32 RectsOverlap(RECT* a, RECT* b);
    b32 BoxesOverlap(CDynamic* areaObj, CDynamic* switchObj);
    void CollideObjects(CDynamic* first, CDynamic* second);

    inline CSprite* GetNextSprite();
    inline CSprite* GetFirstSprite();
};

inline CDynamic* CDynamicMgr::GetFirstObject() {
    m_walkCursor = m_list.GetHeadPosition();
    if (m_walkCursor == NULL) {
        return NULL;
    }
    return GetNextObject(m_walkCursor);
}

inline CDynamic* CDynamicMgr::GetNextObject() {
    if (m_walkCursor == NULL) {
        return NULL;
    }
    return GetNextObject(m_walkCursor);
}

#endif // GRUNTZ_DDRAWMGR_CDYNAMICMGR_H
