#ifndef GRUNTZ_DDRAWMGR_CDDRAWCHILDGROUP_H
#define GRUNTZ_DDRAWMGR_CDDRAWCHILDGROUP_H

#include <rva.h>

#include <DDrawMgr/DDrawChildGroupFlags.h>
#include <Enums.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Ints.h>
#include <Utils/MapTyped.h>
#include <Wap32/WapObj.h>
#include <Wwd/WwdGameObjectFlags.h>
#include <Wwd/WwdObjectType.h>

struct CLogicRecord;

struct CGameObject;

struct CGameObject;
class CWwdSpriteObject;
class CWwdGameObject;
class CWwdDotObject;
class CWwdDeferredObject;
class CRenderSurface;

class CDDrawChildGroup : public CWapObj {
public:
    inline CGameObject* NextChild();
    inline CGameObject* FirstChild();
    CDDrawChildGroup(CGameWorld* owner) : CWapObj(owner, 0, 0) {
        m_walkCursor = NULL;
        m_spriteScanCursor = NULL;
    }

    virtual ~CDDrawChildGroup() OVERRIDE;
    virtual i32 IsLoaded() OVERRIDE;
    virtual i32 IsReady() OVERRIDE;
    virtual void Unload() OVERRIDE;
    virtual LoadableClassId GetClassId() OVERRIDE;

    virtual void UpdateObjects(i32 advanceClock);
    virtual void RenderChildren(class CRenderBuffer* target);

    virtual void BltDirtyChildren(CRenderBuffer* dst, CRenderBuffer* src);

    virtual void
    BltDirtyChildrenEx(CRenderSurface* dst, CRenderBuffer* src, CRenderBuffer* restoreSrc);
    virtual void
    BltDirtyChildRegions(CRenderBuffer* dst, CRenderBuffer* src, CRenderBuffer* restoreSrc);
    virtual void InvalidateChildShadows();
    virtual void DestroyChildren();
    virtual void CollideBroadcast();

    CWwdDotObject* CreateDotObject(
        int id,
        int x,
        int y,
        int sortKey,
        CLogicRecord* logicTemplate,
        int dotColor,
        int objectFlags
    );
    CWwdDeferredObject*
    CreateDeferredObject(int id, int sortKey, CLogicRecord* logicTemplate, int objectFlags);
    CWwdSpriteObject* CreateSpriteObject(
        int id,
        int x,
        int y,
        int sortKey,
        CLogicRecord* logicTemplate,
        int objectFlags
    );
    CWwdGameObject* CreateContainerObject(
        int id,
        int x,
        int y,
        int sortKey,
        CLogicRecord* logicTemplate,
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

    CWwdSpriteObject*
    CreateSprite(i32 id, i32 x, i32 y, i32 sortKey, const char* name, i32 objectFlags);

    i32 AddObject(CGameObject* obj);
    i32
    AttachSprite(CWwdGameObject* obj, i32 x, i32 y, i32 sortKey, const char* name, i32 objectFlags);

    i32 LoadObjects(class CFileMemBase* reader, u32 count, LogicTypeId unused);

    void UnregisterObjectAt(POSITION pos, CGameObject* obj);
    void DeactivateObjectAt(POSITION pos, CGameObject* obj);
    void RegisterObjectId(CWwdGameObject* obj);
    void PruneList();
    i32 CountSerializableObjects();

    i32 DispatchSerializationToObjects(CFileMemBase* ar, SerialMode mode, LogicTypeId typeId);
    i32 WriteObjectSnapshots(CFileMemBase* ar, LogicTypeId typeId);
    i32 SerializeObjects(class CFileMemBase* ar, LogicTypeId typeId);
    i32 DeserializeObjects(class CFileMemBase* ar, u32 count, LogicTypeId typeId);
    i32 PruneOrphans();
    void RemoveAndDelete(CWwdGameObject* obj);
    void ReinsertUnflagged(CWwdGameObject* obj);
    void InsertSorted(CGameObject* obj, i32 addToMaps);
    i32 CheckSortOrder();
    CWwdGameObject* FindById(i32 id);
    CWwdGameObject* FindSpriteById(i32 id);
    CWwdGameObject* FindByLogicRecord(i32 id, CLogicRecord* logicRecord);
    CWwdGameObject*
    FindByIdAndCollisionCategory(i32 id, GZ_ENUM_PARAM(WwdObjectType, u32) collisionCategory);

    CGameObject* Find(i32 id, const char* key);
    BOOL LookupRegisteredObject(i32 objectId, CGameObject*& object) {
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

    CGameObject* NextChild(POSITION& pos);
    CGameObject* HeadChild() const;
    CMapPtrToPtr m_activeGameObjectsById;
    CMapPtrToPtr m_registeredGameObjectsById;

    POSITION m_walkCursor;

    POSITION m_spriteScanCursor;

    void DrawObjectDebugGeometry();
    void DrawObjectCounts();

    void ClearChildren();

    i32 RectsOverlap(RECT* a, RECT* b);
    i32 BoxesOverlap(CGameObject* areaObj, CGameObject* switchObj);

    inline CGameObject* NextSpriteChild();
    inline CGameObject* FirstSpriteChild();
};

inline CGameObject* CDDrawChildGroup::FirstChild() {
    m_walkCursor = m_list.GetHeadPosition();
    if (m_walkCursor == NULL) {
        return NULL;
    }
    return NextChild(m_walkCursor);
}

inline CGameObject* CDDrawChildGroup::NextChild() {
    if (m_walkCursor == NULL) {
        return NULL;
    }
    return NextChild(m_walkCursor);
}

#endif // GRUNTZ_DDRAWMGR_CDDRAWCHILDGROUP_H
