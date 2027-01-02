#ifndef SRC_GRUNTZ_WORLDMGR_H
#define SRC_GRUNTZ_WORLDMGR_H

#include <rva.h>

#include <Enums.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/TileCollisionKind.h>
#include <Wap32/Object.h>
#include <Wap32/WapObj.h>
#include <Wwd/Plane.h>
#include <Wwd/WwdFile.h>
#include <Wwd/WwdTileHandle.h>

class CArchiver;
class CVirtPage;
struct WwdTileImageRecord;

static const i32 s_tileInvisible = -1;

#include <Wwd/TileImageSet.h>
#include <Wap32/CoordUnset.h>

class CRezItm;

class CDynamic;
class CDynamicMgr;
class CWap;

GZ_ENUM_CONST_BEGIN(LevelPlaneLayout)
    PLANE_INDEX_NONE = -1,
    LEVEL_EXTENDED_PLANE_COUNT = 4
GZ_ENUM_CONST_END(LevelPlaneLayout)

class CWorldMgr : public CWapObj {
public:
    CWorldMgr(CWap* owner, i32 id, i32 flags);
    virtual ~CWorldMgr() OVERRIDE;

    RVA(0x00161190, 0x1f)
    virtual b32 IsValid() OVERRIDE {
        if (m_viewportRect.left != COORD_UNSET && m_world != NULL && m_id != WAPOBJ_ID_NONE) {
            return true;
        }
        return false;
    }
    virtual void Term() OVERRIDE;
    RVA(0x001611b0, 0x6)
    virtual unsigned long GetType() OVERRIDE {
        return CLASSID_GAMELEVEL;
    }

    virtual b32 LoadWwdWithViewport(WwdHeader* hdr, LevelCoordRect* viewport);
    virtual b32 LoadSourceWithViewport(CRezItm* source, LevelCoordRect* viewport);
    virtual b32 LoadFileWithViewport(const char* path, LevelCoordRect* viewport);
    virtual b32 SetViewportRect(LevelCoordRect* viewport);
    virtual b32 SetViewportSize(i32 w, i32 h);
    virtual b32 LoadWwd(WwdHeader* hdr);
    virtual b32 LoadFromSource(CRezItm* source);
    virtual b32 LoadFromFile(const char* path);
    virtual void ReleaseChildren();

    b32 IsValidWwd(const char* path, WwdHeader* header);
    b32 ReadWwdHeaderName(const char* path, char* name);
    Bytef* InflateMainBlock(WwdHeader* src, Bytef* dest, u32 destLen);
    u32 DeflateMainBlock(const Bytef* src, u32 srcLen, Bytef* dest, u32 destLen);

    b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long payload);

    CPoint ViewportToWorld(const CPoint& point) const {
        const RECT* planeView = m_mainPlane->GetPlaneViewRect();
        return CPoint(
            planeView->left - m_viewportRect.left + point.x,
            planeView->top - m_viewportRect.top + point.y
        );
    }

    void ViewportToWorld(i32 x, i32 y, i32* worldX, i32* worldY) const {
        const RECT* planeView = m_mainPlane->GetPlaneViewRect();
        *worldX = planeView->left - m_viewportRect.left + x;
        *worldY = planeView->top - m_viewportRect.top + y;
    }

    LevelCoordRect GetViewportRect() const {
        return m_viewportRect;
    }

    b32 SetViewportSizeAndUpdatePlanes(i32 w, i32 h);
    void UpdatePlaneViewports(LevelCoordRect* viewport);

    void SetScrollPosition(i32 x, i32 y) {
        m_mainPlane->SetScrollPosition(x, y);

        i32 scrollX = m_mainPlane->GetScrollPixelX();
        i32 scrollY = m_mainPlane->GetScrollPixelY();
        for (i32 i = 0; i < m_planes.GetSize(); i++) {
            if (i != m_mainIndex) {
                static_cast<CPlane*>(m_planes[i])->SetScrollPosition(scrollX, scrollY);
            }
        }
    }

    CPlane* ReadObjectPlane(
        i32 tileColumns,
        i32 tileRows,
        i32 tileWidthPx,
        i32 tileHeightPx,
        i32 movementXPercent,
        i32 movementYPercent,
        const char* name
    );
    CPlane* FindPlaneByName(const char* name);
    CPlane* GetPlane(i32 index) {
        return (index >= 0 && index < m_planes.GetSize()) ? static_cast<CPlane*>(m_planes[index])
                                                          : NULL;
    }

    void Draw(CVirtPage* target, CDynamicMgr* objects);
    void ResolveFillColors();
    b32 ValidateAllPlanes(char* errorText);

    void SetSpatialDefaults();
    void UpdateActiveRegionSizes();
    i32 ActivateObjects();
    i32 DeactivateObjects();

    const SIZE
    &GetDefaultActiveGridCellSize() const {
        return m_defaultActiveGridCellSize;
    }
    const SIZE
    &GetLargeActiveGridCellSize() const {
        return m_largeActiveGridCellSize;
    }
    const SIZE
    &GetSmallActiveGridCellSize() const {
        return m_smallActiveGridCellSize;
    }
    const SIZE
    &GetDefaultActiveRegionSize() const {
        return m_defaultActiveRegionSize;
    }
    const SIZE
    &GetLargeActiveRegionSize() const {
        return m_largeActiveRegionSize;
    }
    const SIZE
    &GetSmallActiveRegionSize() const {
        return m_smallActiveRegionSize;
    }
    CPlane* const& GetMainPlane() const {
        return m_mainPlane;
    }

    POINT Align(i32 x, i32 y) {
        return m_mainPlane->Align(x, y);
    }

    void WorldToViewport(LONG* x, LONG* y) {
        m_mainPlane->WorldToLocal(x, y);
    }

    RVA(0x00082600, 0x73)
    TileCollisionKind LookupTile(i32 x, i32 y) {
        CLAMP_TILE_TO_PLANE(x, y, GetMainPlane());
        i32 tile = GetMainPlane()->GetValue(x, y);
        if (tile == WWD_TILE_FILLED || tile == s_tileInvisible) {
            return TILEKIND_CLEAR;
        }
        CTileImageSet* image =
            static_cast<CTileImageSet*>(m_imageSets[tile & WWD_TILE_IMAGE_SET_INDEX_MASK]);
        return image->GetCollisionAt(0, 0);
    }

    TileCollisionKind GetTileAttribute(i32 x, i32 y);

    CTileImageSet* TileImageAt(i32 handle) const {
        return static_cast<CTileImageSet*>(
            m_imageSets.GetAt(handle & WWD_TILE_IMAGE_SET_INDEX_MASK)
        );
    }

    TileCollisionKind CollisionAtHandle(i32 handle, i32 x, i32 y) {
        if (handle == WWD_TILE_FILLED || handle == s_tileInvisible) {
            return TILEKIND_CLEAR;
        }
        return TileImageAt(handle)->GetCollisionAt(x, y);
    }

    i32 MoveToward(CDynamic* object, i32 destX, i32 destY, i32 moveFlags);

    TileCollisionKind GetTileAtFeet(CDynamic* object, i32 deltaX);
    TileCollisionKind GetTileAtHead(CDynamic* object, i32 deltaX);
    b32 IsOnGround(CDynamic* object, i32 deltaX);
    b32 IsOnFloor(CDynamic* object, i32 deltaX);
    b32 IsSolidAbove(CDynamic* object, i32 deltaY);
    b32 IsRowClear(i32 startX, i32 y, i32 endX, i32 step);
    b32 DropToFloor(CDynamic* object, i32 unused);

private:
    b32 CanSave(CArchiver* ar);
    b32 Save(CArchiver* ar);
    b32 Load(CArchiver* ar);
    b32 CanLoad(CArchiver* ar);

    CPlane* ReadPlane(const WwdPlaneHeader* header, const char* block, RECT* unused);
    i32 ReadImageSets(const WwdTileDescTable* table, char* cursor);
    CTileImageSet* ReadImageSet(WwdTileImageRecord* record);

    b32 RemovePlane(i32 index);
    b32 MovePlane(i32 from, i32 to);
    void ResetMainPlane();

    void DrawThroughMainPlane(CVirtPage* target);
    void DrawAfterMainPlane(CVirtPage* target);

    b32 GetTileSpan(i32 x, i32 y, i32* left, i32* right);

    i32 DispatchMove(CDynamic* object, i32 destX, i32 destY, i32 moveFlags);
    i32 MoveGrounded(CDynamic* object, i32 destX, i32 destY, i32 moveFlags);
    i32 MoveRising(CDynamic* object, i32 destX, i32 destY, i32 moveFlags);
    i32 MoveFalling(CDynamic* object, i32 destX, i32 destY, i32 moveFlags);
    i32 MoveClimbing(CDynamic* object, i32 destX, i32 destY, i32 moveFlags);

    i32 ResolveRightCollision(CDynamic* object, i32 destX, i32 destY, i32* x, i32 moveFlags);
    i32 ResolveLeftCollision(CDynamic* object, i32 destX, i32 destY, i32* x, i32 moveFlags);
    i32 ResolveFloorCollision(CDynamic* object, i32 destX, i32 destY, i32 moveFlags);
    i32 ResolveCeilingCollision(CDynamic* object, i32 destX, i32 destY, i32 moveFlags);
    b32 FindFloor(CDynamic* object, i32 x, i32 y, i32* floorY);
    b32 FindCeiling(CDynamic* object, i32 x, i32 y, i32* ceilingY);
    i32 StopAtCeiling(CDynamic* object, i32 destX, i32 destY, i32 moveFlags);
    i32 CheckFooting(CDynamic* object, i32 destX, i32 destY, i32 moveFlags);

    i32 ClimbUp(CDynamic* object, i32 destX, i32 destY, i32 moveFlags);
    i32 ClimbDown(CDynamic* object, i32 destX, i32 destY, i32 moveFlags);
    b32 IsTouchingClimb(CDynamic* object, i32 x, i32 y);
    b32 IsClimbTop(i32 x, i32 y);
    b32 FindClimbTop(i32 x, i32 endY, i32 startY, i32* topY);
    b32 FindClimbAbove(CDynamic* object, i32 x, i32 y, i32* climbX, i32 moveFlags);
    b32 FindClimbBelow(CDynamic* object, i32 x, i32 y, i32* climbX, i32 moveFlags);

    b32 TryLandOnPlatform(CDynamic* object, i32 destX, i32 destY, i32* landingY, i32 moveFlags);
    b32 CanLandOnPlatform(
        CDynamic* object,
        CDynamic* platform,
        i32 destX,
        i32 destY,
        i32* landingY,
        i32 moveFlags
    );
    b32 IsOnPlatform(CDynamic* object, CDynamic* platform, i32 destX, i32 destY, i32 moveFlags);

    i32 ApplyMove(CDynamic* target, i32 destX, i32 destY, i32 moveFlags);
    i32 MoveAxisAligned(CDynamic* t, i32 x, i32 y, i32 flags);
    i32 MoveStepXHi(CDynamic* t, i32 x, i32 y, i32* px, i32 flags);
    i32 MoveStepXLo(CDynamic* t, i32 x, i32 y, i32* px, i32 flags);
    i32 MoveStepYHi(CDynamic* t, i32 x, i32 y, i32* py, i32 flags);
    i32 MoveStepYLo(CDynamic* t, i32 x, i32 y, i32* py, i32 flags);
    b32 BroadPhase(CDynamic* t, i32 candX, i32 candY);

    i32 ResolveRightX(CDynamic* t, i32 x, i32 y);
    i32 ResolveLeftX(CDynamic* t, i32 x, i32 y);
    i32 ResolveBottomY(CDynamic* t, i32 x, i32 y);
    i32 ResolveTopY(CDynamic* t, i32 x, i32 y);

public:
    LevelCoordRect m_viewportRect;
    CObArray m_unusedArray;
    CObArray m_planes;
    CObArray m_imageSets;
    CPlane* m_mainPlane;
    i32 m_mainIndex;
    i32 m_maxStepX;
    i32 m_maxStepY;
    char m_levelName[64];
    u32 m_checksum;

    SIZE
    m_defaultActiveGridCellSize;
    SIZE
    m_largeActiveGridCellSize;
    SIZE
    m_smallActiveGridCellSize;

    SIZE
    m_defaultActiveRegionSize;
    SIZE
    m_largeActiveRegionSize;
    SIZE
    m_smallActiveRegionSize;
    WwdHeader m_header;
};

RVA(0x001611e0, 0x82)
inline CWorldMgr::~CWorldMgr() {
    Term();
}

RVA(0x00161270, 0xb2)
inline TileCollisionKind CWorldMgr::GetTileAttribute(i32 x, i32 y) {
    CLAMP_PIXEL_TO_PLANE(x, y, m_mainPlane);
    CPlane* plane = m_mainPlane;
    i32 tileX = x >> plane->m_shiftX;
    i32 tileY = y >> plane->m_shiftY;
    i32 subX = x - (tileX << plane->m_shiftX);
    i32 subY = y - (tileY << plane->m_shiftY);
    i32 tile = plane->GetValue(tileX, tileY);
    if (tile == WWD_TILE_FILLED || tile == s_tileInvisible) {
        return TILEKIND_CLEAR;
    }
    return TileImageAt(tile)->GetCollisionAt(subX, subY);
}

#define RELEASE_LEVEL_CHILDREN                                                                     \
    i32 i;                                                                                         \
    for (i = 0; i < m_planes.GetSize(); i++) {                                                     \
        CPlane* child = static_cast<CPlane*>(m_planes.GetAt(i));                                   \
        if (child) {                                                                               \
            delete child;                                                                          \
        }                                                                                          \
    }                                                                                              \
    m_planes.RemoveAll();                                                                          \
    for (i = 0; i < m_imageSets.GetSize(); i++) {                                                  \
        CTileImageSet* child = static_cast<CTileImageSet*>(m_imageSets.GetAt(i));                  \
        if (child) {                                                                               \
            delete child;                                                                          \
        }                                                                                          \
    }                                                                                              \
    m_imageSets.RemoveAll()

#endif // SRC_GRUNTZ_WORLDMGR_H
