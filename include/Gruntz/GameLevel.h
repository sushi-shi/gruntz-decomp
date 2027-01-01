#ifndef SRC_GRUNTZ_GAMELEVEL_H
#define SRC_GRUNTZ_GAMELEVEL_H

#include <rva.h>

#include <DDrawMgr/DDrawWorkerHost.h>
#include <Enums.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/TileCollisionKind.h>
#include <Wap32/Object.h>
#include <Wap32/WapObj.h>
#include <Wwd/WwdFile.h>
#include <Wwd/WwdTileHandle.h>

class CArchiver;
class CVirtPage;
struct WwdTileImageRecord;

static const i32 s_tileInvisible = -1;

#define PROBE_TILE(LVL, X, Y, RESULT)                                                              \
    do {                                                                                           \
        i32 py_ = (Y);                                                                             \
        i32 px_ = (X);                                                                             \
        CLAMP_PIXEL_TO_PLANE(px_, py_, (LVL)->m_mainPlane);                                        \
        CLevelPlane* pl_ = (LVL)->m_mainPlane;                                                     \
        i32 qx_ = px_ >> pl_->m_shiftX;                                                            \
        i32 qy_ = py_ >> pl_->m_shiftY;                                                            \
        i32 col_ = qx_;                                                                            \
        i32 subX_ = px_ - (qx_ << pl_->m_shiftX);                                                  \
        i32 idx_ = pl_->m_tileRowOffsets[qy_] + col_;                                              \
        i32 subY_ = py_ - (qy_ << pl_->m_shiftY);                                                  \
        i32 tile_ = pl_->m_tileHandles[idx_];                                                      \
        (RESULT) = (LVL)->CollisionAtHandle(tile_, subX_, subY_);                                  \
    } while (0)

#define PROBE_TILE_VIA_HANDLE(LVL, X, Y, RESULT)                                                   \
    do {                                                                                           \
        i32 py_ = (Y);                                                                             \
        i32 px_ = (X);                                                                             \
        CLAMP_PIXEL_TO_PLANE(px_, py_, (LVL)->m_mainPlane);                                        \
        CLevelPlane* pl_ = (LVL)->m_mainPlane;                                                     \
        i32 qx_ = px_ >> pl_->m_shiftX;                                                            \
        i32 qy_ = py_ >> pl_->m_shiftY;                                                            \
        i32 col_ = qx_;                                                                            \
        i32 subX_ = px_ - (qx_ << pl_->m_shiftX);                                                  \
        i32 subY_ = py_ - (qy_ << pl_->m_shiftY);                                                  \
        i32 tile_ = pl_->GetTileHandle(col_, qy_);                                                 \
        (RESULT) = (LVL)->CollisionAtHandle(tile_, subX_, subY_);                                  \
    } while (0)

#include <Gruntz/ImageSets.h>
#include <Wap32/CoordUnset.h>

class CRezItm;

class CDynamic;
class CDynamicMgr;
class CWap;

struct LevelDims {
    i32 m_w;
    i32 m_h;
};

GZ_ENUM_CONST_BEGIN(LevelPlaneLayout)
    LEVEL_EXTENDED_PLANE_COUNT = 4
GZ_ENUM_CONST_END(LevelPlaneLayout)

class CGameLevel : public CWapObj {
public:
    CGameLevel(CWap* owner, i32 id, i32 flags);
    virtual ~CGameLevel() OVERRIDE;

    RVA(0x00161190, 0x1f)
    virtual b32 IsValid() OVERRIDE {
        if (m_viewportRect.left != COORD_UNSET && m_world != NULL && m_id != WAPOBJ_ID_NONE) {
            return true;
        }
        return false;
    }
    virtual void Unload() OVERRIDE;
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
                static_cast<CLevelPlane*>(m_planes[i])->SetScrollPosition(scrollX, scrollY);
            }
        }
    }

    CLevelPlane* ReadObjectPlane(
        i32 tileColumns,
        i32 tileRows,
        i32 tileWidthPx,
        i32 tileHeightPx,
        i32 movementXPercent,
        i32 movementYPercent,
        const char* name
    );
    CLevelPlane* FindPlaneByName(const char* name);
    CLevelPlane* GetPlane(i32 index) {
        return (index >= 0 && index < m_planes.GetSize())
                   ? static_cast<CLevelPlane*>(m_planes[index])
                   : NULL;
    }

    void VisitVisible(CVirtPage* target, CDynamicMgr* objects);
    void NotifyAllPlanes();
    b32 ValidateAllPlanes(char* errorText);

    void SetSpatialDefaults();
    void MainPlaneNotify();
    i32 ActivateVisibleObjectsOnMainPlane();
    i32 DeactivateDistantObjectsOnMainPlane();

    TileCollisionKind LookupTile(i32 x, i32 y);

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

    static b32 PointInBounds(const LevelCoordRect* r, i32 x, i32 y);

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

    CLevelPlane* ReadPlane(const WwdPlaneHeader* header, const char* block, RECT* unused);
    i32 ReadImageSets(const WwdTileDescTable* table, char* cursor);
    CTileImageSet* ReadImageSet(WwdTileImageRecord* record);

    b32 RemovePlane(i32 index);
    b32 MovePlane(i32 from, i32 to);
    void ResetMainPlane();

    void DrawThroughMainPlane(CVirtPage* target);
    void DrawAfterMainPlane(CVirtPage* target);

    TileCollisionKind AxisProbe(i32 x, i32 y);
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
    i32 BacktrackRightX(CDynamic* t, i32 x, i32 y);
    i32 BacktrackLeftX(CDynamic* t, i32 x, i32 y);
    i32 BacktrackBottomY(CDynamic* t, i32 x, i32 y);
    i32 BacktrackTopY(CDynamic* t, i32 x, i32 y);

public:
    LevelCoordRect m_viewportRect;
    // @identity-TODO: constructed and destroyed with the level; nothing fills or reads it.
    CObArray m_unusedArray;
    CObArray m_planes;
    CObArray m_imageSets;
    CLevelPlane* m_mainPlane;
    i32 m_mainIndex;
    i32 m_maxStepX;
    i32 m_maxStepY;
    char m_levelName[64];
    u32 m_checksum;

    i32 m_defaultActiveGridCellSize[2];
    i32 m_largeActiveGridCellSize[2];
    i32 m_smallActiveGridCellSize[2];

    LevelDims m_defaultActiveRegionSize;
    LevelDims m_largeActiveRegionSize;
    LevelDims m_smallActiveRegionSize;
    WwdHeader m_header;
};

RVA(0x000d53a0, 0x19)
inline i32 CLevelPlane::GetTileHandle(i32 tileX, i32 tileY) {
    i32 index = m_tileRowOffsets[tileY] + tileX;
    return m_tileHandles[index];
}

RVA(0x001611e0, 0x82)
inline CGameLevel::~CGameLevel() {
    Unload();
}

#define RELEASE_LEVEL_CHILDREN                                                                     \
    i32 i;                                                                                         \
    for (i = 0; i < m_planes.GetSize(); i++) {                                                     \
        CLevelPlane* child = static_cast<CLevelPlane*>(m_planes.GetAt(i));                         \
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

#endif // SRC_GRUNTZ_GAMELEVEL_H
