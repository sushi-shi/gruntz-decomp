#ifndef GRUNTZ_DDRAWMGR_CDYNAMICMGR_H
#define GRUNTZ_DDRAWMGR_CDYNAMICMGR_H

#include <rva.h>

#include <DDrawMgr/DynamicMgrFlags.h>
#include <Enums.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Ints.h>
#include <Utils/MapTyped.h>
#include <Wap32/WapObj.h>
#include <Wwd/WwdGameObjectFlags.h>
#include <Wwd/WwdObjectType.h>

class CLogic;

class CDynamic;

class CDynamic;
class CSprite;
class CWwdGameObject;
class CWwdDotObject;
class CWwdDeferredObject;
class CRenderSurface;

class CDynamicMgr : public CWapObj {
public:
    inline CDynamic* NextChild();
    inline CDynamic* FirstChild();
    CDynamicMgr(CWap* owner) : CWapObj(owner, 0, 0) {
        m_walkCursor = NULL;
        m_spriteScanCursor = NULL;
    }

    virtual ~CDynamicMgr() OVERRIDE;
    virtual i32 IsValid() OVERRIDE;
    virtual i32 IsReady() OVERRIDE;
    virtual void Unload() OVERRIDE;
    virtual unsigned long GetType() OVERRIDE;

    virtual void UpdateObjects(i32 advanceClock);
    virtual void RenderChildren(class CVirtPage* target);

    virtual void BltDirtyChildren(CVirtPage* dst, CVirtPage* src);

    virtual void BltDirtyChildrenEx(CRenderSurface* dst, CVirtPage* src, CVirtPage* restoreSrc);
    virtual void BltDirtyChildRegions(CVirtPage* dst, CVirtPage* src, CVirtPage* restoreSrc);
    virtual void InvalidateChildShadows();
    virtual void DestroyChildren();
    virtual void CollideBroadcast();

    CWwdDotObject* CreateDotObject(
        int id,
        int x,
        int y,
        int sortKey,
        CLogic* logicTemplate,
        int dotColor,
        int objectFlags
    );
    CWwdDeferredObject*
    CreateDeferredObject(int id, int sortKey, CLogic* logicTemplate, int objectFlags);
    CSprite*
    CreateSpriteObject(int id, int x, int y, int sortKey, CLogic* logicTemplate, int objectFlags);
    CWwdGameObject* CreateContainerObject(
        int id,
        int x,
        int y,
        int sortKey,
        CLogic* logicTemplate,
        int objectFlags
    );

    CWwdDotObject* CreateNamedDotObject(
        int id,
        int x,
        int y,
        int sortKey,
        const char* name,
        int dotColor,
        int objectFlags
    );
    CWwdDeferredObject*
    CreateNamedDeferredObject(int id, int sortKey, const char* name, int objectFlags);
    CWwdGameObject* CreateNamedContainerObject(
        int id,
        int x,
        int y,
        int sortKey,
        const char* name,
        int objectFlags
    );

    CSprite* CreateSprite(i32 id, i32 x, i32 y, i32 sortKey, const char* name, i32 objectFlags);

    i32 AddObject(CDynamic* obj);
    i32
    AttachSprite(CWwdGameObject* obj, i32 x, i32 y, i32 sortKey, const char* name, i32 objectFlags);

    i32 LoadObjects(class CArchiver* reader, u32 count, LogicTypeId unused);

    void UnregisterObjectAt(POSITION pos, CDynamic* obj);
    void DeactivateObjectAt(POSITION pos, CDynamic* obj);
    void RegisterObjectId(CWwdGameObject* obj);
    void PruneList();
    i32 CountSerializableObjects();

    i32 DispatchSerializationToObjects(CArchiver* ar, SerialMode mode, LogicTypeId typeId);
    i32 WriteObjectSnapshots(CArchiver* ar, LogicTypeId typeId);
    i32 SerializeObjects(class CArchiver* ar, LogicTypeId typeId);
    i32 DeserializeObjects(class CArchiver* ar, u32 count, LogicTypeId typeId);
    i32 PruneOrphans();
    void RemoveAndDelete(CWwdGameObject* obj);
    void ReinsertUnflagged(CWwdGameObject* obj);
    void InsertSorted(CDynamic* obj, i32 addToMaps);
    i32 CheckSortOrder();
    CWwdGameObject* FindById(i32 id);
    CWwdGameObject* FindSpriteById(i32 id);
    CWwdGameObject* FindByLogicRecord(i32 id, CLogic* logicRecord);
    CWwdGameObject*
    FindByIdAndCollisionCategory(i32 id, GZ_ENUM_PARAM(WwdObjectType, u32) collisionCategory);

    CDynamic* Find(i32 id, const char* key);
    BOOL LookupRegisteredObject(i32 objectId, CDynamic*& object) {
        return MapLookupById(m_registeredGameObjectsById, objectId, object);
    }

    CWwdGameObject* FindByObjectId(i32 objectId);
    CWwdGameObject* FindSpriteByObjectId(i32 objectId);
    i32 IsKindUnique(i32 kind);
    i32 CountByKind(i32 kind);
    i32 SumWeighted();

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

    CDynamic* NextChild(POSITION& pos);
    CDynamic* HeadChild() const;
    CMapPtrToPtr m_activeGameObjectsById;
    CMapPtrToPtr m_registeredGameObjectsById;

    POSITION m_walkCursor;

    POSITION m_spriteScanCursor;

    void DrawObjectDebugGeometry();
    void DrawObjectCounts();

    void ClearChildren();

    i32 RectsOverlap(RECT* a, RECT* b);
    i32 BoxesOverlap(CDynamic* areaObj, CDynamic* switchObj);
    void CollideObjects(CDynamic* first, CDynamic* second);

    inline CDynamic* NextSpriteChild();
    inline CDynamic* FirstSpriteChild();
};

inline CDynamic* CDynamicMgr::FirstChild() {
    m_walkCursor = m_list.GetHeadPosition();
    if (m_walkCursor == NULL) {
        return NULL;
    }
    return NextChild(m_walkCursor);
}

inline CDynamic* CDynamicMgr::NextChild() {
    if (m_walkCursor == NULL) {
        return NULL;
    }
    return NextChild(m_walkCursor);
}

#endif // GRUNTZ_DDRAWMGR_CDYNAMICMGR_H
