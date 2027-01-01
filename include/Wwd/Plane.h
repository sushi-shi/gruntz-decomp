#ifndef GRUNTZ_WWD_PLANE_H
#define GRUNTZ_WWD_PLANE_H

#include <rva.h>

#include <Enums.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Ints.h>
#include <Wap/ImageSet.h>
#include <Wap32/WapObj.h>
#include <Wwd/WwdPlaneFlags.h>
#include <Wwd/WwdSpatialMgr.h>

#include <ddraw.h>

typedef struct tagRECT LevelCoordRect;

struct CWwdSpatialMgr;

class CWap;
class CVirtPage;

class CImageSet;

class CArchiver;

struct PlaneObjectRecord;
struct WwdPlaneHeader;

class CPlane : public CWapObj {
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

    i32 GetTilesWide() const {
        return m_tilesWide;
    }
    i32 GetTilesHigh() const {
        return m_tilesHigh;
    }

    CPlane(CWap* owner, i32 id, i32 flags);
    virtual ~CPlane() OVERRIDE;

    RVA(0x00163a90, 0x17)
    virtual b32 IsValid() OVERRIDE {
        if (m_tileHandles != NULL && m_tileRowOffsets != NULL) {
            return true;
        }
        return false;
    }

    virtual void Term() OVERRIDE;
    RVA(0x00163ab0, 0x6)
    virtual unsigned long GetType() OVERRIDE {
        return CLASSID_LEVEL_PLANE;
    }

    virtual i32 Init(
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
    void SetValue(i32 tileX, i32 tileY, unsigned long tileHandle) {
        i32 index = m_tileRowOffsets[tileY] + tileX;
        m_tileHandles[index] = tileHandle;
    }
    void UpdatePlaneViewRect();
    void SetScrollScalePercent(float xPercent, float yPercent) {
        m_scrollScaleX = xPercent * 0.01f;
        m_scrollScaleY = yPercent * 0.01f;
    }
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
    i32 ClearObjects();
    i32 ActivateVisibleObjects();
    i32 DeactivateDistantObjects();
    i32 ActivateKeepActiveObjects();
    i32 ActivateAllObjects();
    void UpdateActiveRegionSizes();
    i32 ValidateTiles(char* errOut);
    void ResolveFillColor();

    i32 Archive(CArchiver* ar, i32 mode, u32 typeId, long payload);
    i32 CanSave(CArchiver* s);
    i32 Save(CArchiver* s);
    i32 Load(CArchiver* s);
    i32 CanLoad(CArchiver* s);

    i32 LoadObjectRecords(const char* recordCursor, i32 objectCount);
    i32 ReadObjectRecord(const PlaneObjectRecord* record);

    void WorldToLocal(LONG* px, LONG* py);
    void WorldToLocal(RECT* rect) {
        WorldToLocal(&rect->left, &rect->top);
        WorldToLocal(&rect->right, &rect->bottom);
    }

    RVA(0x000311e0, 0x4c)
    POINT Align(i32 x, i32 y) {
        POINT result;
        i32 sx = m_shiftX;
        i32 sy = m_shiftY;
        result.x = x >> sx;
        result.y = y >> sy;
        result.x <<= sx;
        result.y <<= sy;
        result.x += m_tileWidthPx / 2;
        result.y += m_tileHeightPx / 2;
        return result;
    }
    RVA(0x000d53a0, 0x19)
    unsigned long GetValue(i32 tileX, i32 tileY) {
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
    unsigned long* m_tileHandles;
    i32* m_tileRowOffsets;
    i32 m_tilesWide;
    i32 m_tilesHigh;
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
    i32 m_xPercent;
    i32 m_yPercent;
    CObArray m_imageSets;

    CWwdSpatialMgr* m_spatialMgr;
    char m_name[0xf4 - 0xb4];

    DDBLTFX m_fillFx;
};

RVA(0x0000a000, 0xac)
inline void CPlane::WorldToLocal(LONG* px, LONG* py) {
    if (m_flags & IDX(WWD_PLANE_FLAG_X_WRAPPING)) {
        if (*px < 0) {
            *px += m_planePixelWidth;
        } else if (*px >= m_planePixelWidth) {
            *px -= m_planePixelWidth;
        }
        if (m_planeViewRect.right >= m_planePixelWidth && *px < m_planeViewRect.left
            && *px <= m_planeViewRect.right - m_planePixelWidth) {
            *px = m_planePixelWidth + *px;
        }
    }

    if (m_flags & IDX(WWD_PLANE_FLAG_Y_WRAPPING)) {
        if (*py < 0) {
            *py += m_planePixelHeight;
        } else if (*py >= m_planePixelHeight) {
            *py -= m_planePixelHeight;
        }
        if (m_planeViewRect.bottom >= m_planePixelHeight && *py < m_planeViewRect.top
            && *py <= m_planeViewRect.bottom - m_planePixelHeight) {
            *py = m_planePixelHeight + *py;
        }
    }

    *px = *px - m_planeViewRect.left;
    *py = *py - m_planeViewRect.top;
    *px = *px + m_viewportRect.left;
    *py = *py + m_viewportRect.top;
}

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
    CLAMP_TO_EXTENT(tileX, (plane)->GetTilesWide())                                                \
    CLAMP_TO_EXTENT(tileY, (plane)->GetTilesHigh())

#define CLAMP_PIXEL_TO_PLANE(pixelX, pixelY, plane)                                                \
    CLAMP_TO_EXTENT(pixelX, (plane)->GetPlanePixelWidth())                                         \
    CLAMP_TO_EXTENT(pixelY, (plane)->GetPlanePixelHeight())

#endif // GRUNTZ_WWD_PLANE_H
