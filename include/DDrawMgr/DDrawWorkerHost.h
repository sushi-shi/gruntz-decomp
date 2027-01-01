#ifndef GRUNTZ_CDDRAWWORKERHOST_H
#define GRUNTZ_CDDRAWWORKERHOST_H

#include <rva.h>

#include <DDrawMgr/DDrawWorker.h>
#include <Enums.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Ints.h>
#include <Wap32/WapObj.h>
#include <Wwd/WwdPlaneFlags.h>

#include <ddraw.h>

typedef struct tagRECT LevelCoordRect;

struct CWwdSpatialMgr;

class CWap;
class CVirtPage;

class CImageSet;

class CArchiver;

struct PlaneObjectRecord;
struct WwdPlaneHeader;

// @identity-TODO: original class spelling is unavailable; runtime class is inherited.
class CLevelPlane : public CWapObj {
public:
    LevelCoordRect* GetPlaneViewRect() {
        return &m_planeViewRect;
    }

    i32 GetPlanePixelWidth() const {
        return m_planePixelWidth;
    }
    i32 GetPlanePixelHeight() const {
        return m_planePixelHeight;
    }

    i32 GetScrollPixelX() const {
        return m_scrollPixelX;
    }
    i32 GetScrollPixelY() const {
        return m_scrollPixelY;
    }

    i32 GetTileColumns() const {
        return m_tileColumns;
    }
    i32 GetTileRows() const {
        return m_tileRows;
    }

    CLevelPlane(CWap* owner, i32 id, i32 flags);
    virtual ~CLevelPlane() OVERRIDE;

    RVA(0x00163a90, 0x17)
    virtual b32 IsValid() OVERRIDE {
        if (m_tileHandles != NULL && m_tileRowOffsets != NULL) {
            return true;
        }
        return false;
    }

    virtual void Unload() OVERRIDE;
    RVA(0x00163ab0, 0x6)
    virtual unsigned long GetType() OVERRIDE {
        return CLASSID_LEVEL_PLANE;
    }

    virtual i32 InitGeometry(
        i32 tileColumns,
        i32 tileRows,
        i32 tileWidthPx,
        i32 tileHeightPx,
        i32 movementXPercent,
        i32 movementYPercent,
        LevelCoordRect* viewportRect,
        const char* planeName
    );

    virtual i32
    Read(const WwdPlaneHeader* planeData, const char* blockBase, LevelCoordRect* bounds);

    RVA(0x00163ac0, 0x3)
    virtual void UnusedPlaneHook(i32) {}

    void SetImageSetByName(char index, const char* key);

    RVA(0x00077dc0, 0x1d)
    void SetCell(i32 tileX, i32 tileY, i32 tileHandle) {
        i32 index = m_tileRowOffsets[tileY] + tileX;
        m_tileHandles[index] = tileHandle;
    }
    void UpdatePlaneViewRect();
    void SetScrollPosition(i32 x, i32 y) {
        if (!HAS(static_cast<WwdPlaneFlags>(m_flags), WWD_PLANE_FLAG_MAIN_PLANE)) {
            m_scrollCenterX = static_cast<float>(x) * m_scrollScaleX;
            m_scrollCenterY = static_cast<float>(y) * m_scrollScaleY;
        } else {
            m_scrollCenterX = static_cast<float>(x);
            m_scrollCenterY = static_cast<float>(y);
        }
        UpdatePlaneViewRect();
    }
    void SetViewportRect(LevelCoordRect* coords);
    void SetTileSize(i32 tileWidthPx, i32 tileHeightPx);

    void SetTileSizeFromImage(CImage* image);
    void SetTileSizeFromImageSet(CImageSet* set);
    void Draw(CVirtPage* ctx);
    i32 Prune();
    i32 ActivateVisibleObjects();
    i32 DeactivateDistantObjects();
    i32 ActivateKeepActiveObjects();
    i32 ActivateAllObjects();
    void UpdateActiveRegionSizes();
    i32 ValidateTiles(char* errOut);
    void ResolveColorKey();

    i32 Archive(CArchiver* ar, i32 mode, u32 typeId, long payload);
    i32 CanSave(CArchiver* s);
    i32 Save(CArchiver* s);
    i32 Load(CArchiver* s);
    i32 CanLoad(CArchiver* s);

    i32 LoadObjectRecords(const char* recordCursor, i32 objectCount);
    i32 ReadObjectRecord(const PlaneObjectRecord* record);

    void WorldToViewport(LONG* px, LONG* py);

    void SnapToTileCenter(struct Coord* out, i32 x, i32 y);
    RVA(0x000d53a0, 0x19)
    i32 GetTileHandle(i32 tileX, i32 tileY) {
        i32 index = m_tileRowOffsets[tileY] + tileX;
        return m_tileHandles[index];
    }

    CImageSet* ImageSetAt(u32 index) {

        return static_cast<CImageSet*>(m_imageSets[static_cast<int>(index)]);
    }

    float m_scrollCenterX;
    float m_scrollCenterY;
    float m_scrollScaleX;
    float m_scrollScaleY;
    i32* m_tileHandles;
    i32* m_tileRowOffsets;
    i32 m_tileColumns;
    i32 m_tileRows;
    i32 m_planePixelWidth;
    i32 m_planePixelHeight;
    i32 m_tileWidthPx;
    i32 m_tileHeightPx;
    RECT m_planeViewRect;

    LevelCoordRect m_viewportRect;
    RECT m_tileRect;

    i32 m_viewportWidth;
    i32 m_viewportHeight;
    i32 m_viewHalfWidth;
    i32 m_viewHalfHeight;
    i32 m_zCoord;
    i32 m_scrollPixelX;
    i32 m_scrollPixelY;
    i32 m_shiftX;
    i32 m_shiftY;
    i32 m_movementXPercent;
    i32 m_movementYPercent;
    CObArray m_imageSets;

    CWwdSpatialMgr* m_spatialMgr;
    char m_planeName[0xf4 - 0xb4];

    DDBLTFX m_fillFx;
};

#define TILE_SHIFT_INTO(shift, scratch, extent)                                                    \
    (shift) = 0;                                                                                   \
    (scratch) = (extent);                                                                          \
    while ((scratch) > 1) {                                                                        \
        (scratch) >>= 1;                                                                           \
        (shift) = (shift) + 1;                                                                     \
    }

#define CLAMP_TO_EXTENT(value, extent)                                                             \
    if ((value) < 0) {                                                                             \
        (value) = 0;                                                                               \
    } else if ((value) >= (extent)) {                                                              \
        (value) = (extent) - 1;                                                                    \
    }

#define CLAMP_TILE_TO_PLANE(tileX, tileY, plane)                                                   \
    CLAMP_TO_EXTENT(tileX, (plane)->GetTileColumns())                                              \
    CLAMP_TO_EXTENT(tileY, (plane)->GetTileRows())

#define CLAMP_PIXEL_TO_PLANE(pixelX, pixelY, plane)                                                \
    CLAMP_TO_EXTENT(pixelX, (plane)->GetPlanePixelWidth())                                         \
    CLAMP_TO_EXTENT(pixelY, (plane)->GetPlanePixelHeight())

#endif // GRUNTZ_CDDRAWWORKERHOST_H
