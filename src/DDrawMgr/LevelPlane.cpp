#include <StdAfx.h>

#include <rva.h>

#include <DDrawMgr/DDrawPaletteRegistry.h>
#include <DDrawMgr/DDrawSubMgrPages.h>
#include <DDrawMgr/DDrawSurfaceMgr.h>
#include <DDrawMgr/DDrawSurfacePair.h>
#include <DDrawMgr/DDrawWorkerHost.h>
#include <DDrawMgr/DDrawWorkerHostBuildInline.h>
#include <DDrawMgr/DDrawWorkerHostDrawMacros.h>
#include <DDrawMgr/DDrawWorkerRegistry.h>
#include <DDrawMgr/DDSurface.h>
#include <DDrawMgr/DirectDrawMgr.h>
#include <DDrawMgr/DynamicMgr.h>
#include <DDrawMgr/LevelPlaneInline.h>
#include <DDrawMgr/LogicMgr.h>
#include <DDrawMgr/LogicMgrFindInline.h>
#include <DDrawMgr/PixelShift.h>
#include <DDrawMgr/WorkerLookup.h>
#include <Enums.h>
#include <Globals.h>
#include <Gruntz/GameLevel.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/WwdGameObject.h>
#include <Image/CImage.h>
#include <Image/ImageSet.h>
#include <Io/FileMem.h>
#include <MakeRect.h>
#include <RectMacros.h>
#include <Wap32/CoordUnset.h>
#include <Wap32/WapObj.h>
#include <Wwd/WwdGameObjectFamilyInline.h>
#include <Wwd/WwdSpatialMgr.h>

#include <new>
#include <stdio.h>
#include <string.h>

RVA(0x001615a0, 0x9a)
CLevelPlane::CLevelPlane(CWap* owner, i32 id, i32 flags)
    : CWapObj(owner, id, flags, CWapObj::NO_SEED) {

    m_tileHandles = NULL;
    m_tileRowOffsets = NULL;
    m_spatialMgr = NULL;
    m_scrollScaleX = 1.0f;
    m_scrollScaleY = 1.0f;
    m_viewportRect.left = -1;
    memset(&m_fillFx, 0, sizeof(m_fillFx));
    m_fillFx.dwSize = sizeof(DDBLTFX);
}

// @early-stop
RVA(0x00161640, 0x3a2)
i32 CLevelPlane::Read(const WwdPlaneHeader* pd, const char* blockBase, LevelCoordRect* bounds) {
    if (pd->m_headerSize != WWD_PLANE_HEADER_SIZE) {
        return 0;
    }

    char nameBuf[0x80];
    i32 pos = 0;
    const char* names = blockBase + pd->m_imageSetsOffset;
    for (u32 n = 0; n < pd->m_imageSetsCount; n++) {
        i32 len = 0;
        while ((names[pos] < '0' || names[pos] > 0x80) && names[pos] != 0) {
            pos++;
        }
        while (names[pos] >= '0' && names[pos] < 0x80 && names[pos] != 0) {
            nameBuf[len] = names[pos];
            len++;
            pos++;
        }
        nameBuf[len] = 0;
        if (len > 0) {

            m_imageSets.SetAtGrow(static_cast<char>(n), (GetWorld())->FindImageSet(nameBuf));
        }
    }

    m_flags = IDX(pd->m_flags);
    m_movementXPercent = pd->m_movementXPercent;
    m_movementYPercent = pd->m_movementYPercent;
    m_scrollCenterX = 0;
    m_scrollCenterY = 0;
    m_zCoord = -999999;
    m_tileColumns = pd->m_tilesWide;
    m_tileRows = pd->m_tilesHigh;
    m_tileWidthPx = pd->m_tilePixelWidth;
    m_tileHeightPx = pd->m_tilePixelHeight;
    m_zCoord = pd->m_zCoord;
    SET_RECT_COMPONENTS(m_viewportRect, bounds->left, bounds->top, bounds->right, bounds->bottom);
    SET_RECT_COMPONENTS(m_tileRect, 0, 0, m_tileWidthPx, m_tileHeightPx);
    m_planePixelWidth = m_tileWidthPx * m_tileColumns;
    m_planePixelHeight = m_tileHeightPx * m_tileRows;

    if (m_flags & IDX(WWD_PLANE_FLAG_AUTO_TILE_SIZE)) {

        CImageSet* set = (m_imageSets.GetSize() > 0) ? ImageSetAt(0) : NULL;
        for (i32 f = 0; f < set->m_frames.GetSize(); f++) {
            if (set->GetAt(f) != NULL) {
                CImage* first = set->GetAt(f);
                SET_TILE_SIZE_FROM_IMAGE(first);
                break;
            }
        }
    } else {
        SetTileSize(pd->m_tilePixelWidth, pd->m_tilePixelHeight);
    }

    strcpy(m_planeName, pd->m_name);
    m_fillFx.dwFillColor = pd->m_fillColor;
    m_flags = IDX(pd->m_flags);

    APPLY_LEVEL_PLANE_VIEWPORT(bounds);

    m_scrollScaleX = static_cast<float>(m_movementXPercent) * 0.01f;
    m_scrollScaleY = static_cast<float>(m_movementYPercent) * 0.01f;

    m_tileHandles = new i32[m_tileRows * m_tileColumns];
    // Byte-forced view of packed WWD storage.

    const i32* cell = reinterpret_cast<const i32*>(blockBase + pd->m_tilesOffset);
    for (u32 t = 0; t < static_cast<u32>(m_tileRows * m_tileColumns); t++) {
        m_tileHandles[t] = *cell;
        cell++;
    }

    m_tileRowOffsets = new i32[m_tileRows];
    for (i32 c = 0; c < m_tileRows; c++) {
        m_tileRowOffsets[c] = c * m_tileColumns;
    }

    i32 originY = pd->m_scrollY;
    i32 originX = pd->m_scrollX;
    float sy = static_cast<float>(originY);
    float sx = static_cast<float>(originX);
    if ((m_flags & IDX(WWD_PLANE_FLAG_MAIN_PLANE)) == 0) {
        sx *= m_scrollScaleX;
        sy *= m_scrollScaleY;
    }
    m_scrollCenterX = sx;
    m_scrollCenterY = sy;
    UpdatePlaneViewRect();

    if (pd->m_objectsOffset != 0) {
        if (LoadObjectRecords(blockBase + pd->m_objectsOffset, pd->m_objectsCount) == 0) {
            return 0;
        }
    }
    return 1;
}

// @early-stop
RVA(0x001619f0, 0x1f7)
i32 CLevelPlane::InitGeometry(
    i32 tileColumns,
    i32 tileRows,
    i32 tileWidthPx,
    i32 tileHeightPx,
    i32 movementXPercent,
    i32 movementYPercent,
    LevelCoordRect* viewportRect,
    const char* planeName
) {
    m_tileColumns = tileColumns;
    m_tileRows = tileRows;
    m_tileWidthPx = tileWidthPx;
    m_tileHeightPx = tileHeightPx;
    SET_RECT_COMPONENTS(
        m_viewportRect,
        viewportRect->left,
        viewportRect->top,
        viewportRect->right,
        viewportRect->bottom
    );
    m_movementXPercent = movementXPercent;
    m_movementYPercent = movementYPercent;
    m_tileRect.left = 0;
    m_tileRect.top = 0;
    m_tileRect.bottom = tileHeightPx;
    m_planePixelWidth = tileWidthPx * tileColumns;
    m_planePixelHeight = tileHeightPx * tileRows;
    m_tileRect.right = tileWidthPx;
    m_viewportWidth = m_viewportRect.right - m_viewportRect.left + 1;
    m_viewportHeight = m_viewportRect.bottom - m_viewportRect.top + 1;
    m_viewHalfWidth = m_viewportWidth / 2;
    m_viewHalfHeight = m_viewportHeight / 2;
    i32 v;
    TILE_SHIFT_INTO(m_shiftX, v, tileWidthPx);
    TILE_SHIFT_INTO(m_shiftY, v, tileWidthPx);
    if (planeName != NULL) {
        strcpy(m_planeName, planeName);
    }
    APPLY_LEVEL_PLANE_VIEWPORT(viewportRect);
    m_scrollScaleX = static_cast<float>(m_movementXPercent) * 0.01f;
    m_scrollScaleY = static_cast<float>(m_movementYPercent) * 0.01f;
    m_tileHandles = new i32[m_tileColumns * m_tileRows];
    m_tileRowOffsets = new i32[m_tileRows];
    for (i32 i = 0; i < m_tileRows; i++) {
        m_tileRowOffsets[i] = i * m_tileColumns;
    }
    SetScrollPosition(0, 0);
    return 1;
}

RVA(0x00161bf0, 0x5e)
void CLevelPlane::Unload() {
    if (m_spatialMgr != NULL) {
        m_spatialMgr->PruneCount();
    }
    CWwdSpatialMgr* g = m_spatialMgr;
    delete g;
    if (m_tileHandles != NULL) {
        delete[] m_tileHandles;
        m_tileHandles = NULL;
    }
    if (m_tileRowOffsets != NULL) {
        delete[] m_tileRowOffsets;
        m_tileRowOffsets = NULL;
    }
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00161c50, 0x3f)
void CLevelPlane::SetImageSetByName(char index, const char* key) {
    m_imageSets.SetAtGrow(index, GetWorld()->FindImageSet(key));
}

// @early-stop
RVA(0x00161c90, 0x1e4)
void CLevelPlane::UpdatePlaneViewRect() {
    WwdPlaneFlags flags = static_cast<WwdPlaneFlags>(m_flags);
    i32 wrapX, wrapY;
    wrapX = HAS(flags, WWD_PLANE_FLAG_X_WRAPPING);

    if (wrapX) {
        if (m_scrollCenterX < 0.0f) {
            do {
                m_scrollCenterX += static_cast<float>(m_planePixelWidth);
            } while (m_scrollCenterX < 0.0f);
        }
        if (m_scrollCenterX >= static_cast<float>(m_planePixelWidth)) {
            float t = m_scrollCenterX;
            do {
                t -= static_cast<float>(m_planePixelWidth);
            } while (t >= static_cast<float>(m_planePixelWidth));
            m_scrollCenterX = t;
        }
    } else {
        if (m_scrollCenterX < 0.0f) {
            m_scrollCenterX = 0;
        } else if (static_cast<float>(m_planePixelWidth) <= m_scrollCenterX) {
            m_scrollCenterX = static_cast<float>((m_planePixelWidth - 1));
        }
    }

    wrapY = HAS(flags, WWD_PLANE_FLAG_Y_WRAPPING);
    if (wrapY) {
        if (m_scrollCenterY < 0.0f) {
            do {
                m_scrollCenterY += static_cast<float>(m_planePixelHeight);
            } while (m_scrollCenterY < 0.0f);
        }
        if (m_scrollCenterY >= static_cast<float>(m_planePixelHeight)) {
            float t = m_scrollCenterY;
            do {
                t -= static_cast<float>(m_planePixelHeight);
            } while (t >= static_cast<float>(m_planePixelHeight));
            m_scrollCenterY = t;
        }
    } else {
        if (m_scrollCenterY < 0.0f) {
            m_scrollCenterY = 0;
        } else if (static_cast<float>(m_planePixelHeight) <= m_scrollCenterY) {
            m_scrollCenterY = static_cast<float>((m_planePixelHeight - 1));
        }
    }

    m_scrollPixelX = static_cast<i32>(m_scrollCenterX);
    i32 iy = static_cast<i32>(m_scrollCenterY);
    m_scrollPixelY = iy;

    m_planeViewRect.left = m_scrollPixelX - m_viewHalfWidth;
    if (m_planeViewRect.left < 0) {
        if (wrapX) {
            m_planeViewRect.left = m_planePixelWidth + m_planeViewRect.left;
        } else {
            m_planeViewRect.left = 0;
        }
    }

    i32 oy = iy - m_viewHalfHeight;
    m_planeViewRect.top = oy;
    if (oy < 0) {
        if (wrapY) {
            m_planeViewRect.top = m_planePixelHeight + oy;
        } else {
            m_planeViewRect.top = 0;
        }
    }

    i32 ex = m_viewportWidth + m_planeViewRect.left - 1;
    i32 ey = m_viewportHeight + m_planeViewRect.top - 1;
    m_planeViewRect.right = ex;
    m_planeViewRect.bottom = ey;
    if (ex >= m_planePixelWidth && wrapX == 0) {
        i32 over = ex - m_planePixelWidth + 1;
        m_planeViewRect.right = ex - over;
        m_planeViewRect.left = m_planeViewRect.left - over;
    }
    if (ey >= m_planePixelHeight && wrapY == 0) {
        i32 over = ey - m_planePixelHeight + 1;
        m_planeViewRect.bottom = ey - over;
        m_planeViewRect.top = m_planeViewRect.top - over;
    }
}

RVA(0x00161e80, 0x79)
void CLevelPlane::SetViewportRect(LevelCoordRect* coords) {
    APPLY_LEVEL_PLANE_VIEWPORT(coords);
}

RVA(0x00161f00, 0x75)
void CLevelPlane::SetTileSize(i32 tileWidthPx, i32 tileHeightPx) {
    m_tileWidthPx = tileWidthPx;
    m_tileHeightPx = tileHeightPx;
    SET_RECT_COMPONENTS(m_tileRect, 0, 0, tileWidthPx, tileHeightPx);
    m_planePixelWidth = m_tileColumns * tileWidthPx;
    m_planePixelHeight = m_tileRows * tileHeightPx;
    i32 v;
    TILE_SHIFT_INTO(m_shiftX, v, tileWidthPx);
    TILE_SHIFT_INTO(m_shiftY, v, tileWidthPx);
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00161f80, 0x14)
void CLevelPlane::SetTileSizeFromImage(CImage* image) {
    SET_TILE_SIZE_FROM_IMAGE(image);
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00161fa0, 0x6c)
void CLevelPlane::SetTileSizeFromImageSet(CImageSet* set) {
    for (i32 i = 0; i < set->m_frames.GetSize(); i++) {
        if (set->GetAt(i) != NULL) {
            CImage* f = set->GetAt(i);
            SET_TILE_SIZE_FROM_IMAGE(f);
            break;
        }
    }
}

// @early-stop
RVA(0x00162010, 0x8bd)
void CLevelPlane::Draw(CVirtPage* ctx) {
    if ((m_flags & IDX(WWD_PLANE_FLAG_NO_DRAW)) != 0) {
        return;
    }
    i32 colL = m_planeViewRect.left >> m_shiftX;
    i32 leftW = ((colL + 1) << m_shiftX) - m_planeViewRect.left;
    i32 rowT = m_planeViewRect.top >> m_shiftY;
    i32 topH = ((rowT + 1) << m_shiftY) - m_planeViewRect.top;
    i32 colR = m_planeViewRect.right >> m_shiftX;
    i32 rightW = m_planeViewRect.right - (colR << m_shiftX) + 1;
    i32 rowB = m_planeViewRect.bottom >> m_shiftY;
    i32 botH = m_planeViewRect.bottom - (rowB << m_shiftY) + 1;
    RECT topSrc = CRect(0, m_tileHeightPx - topH, m_tileWidthPx, m_tileHeightPx);
    RECT leftSrc = CRect(m_tileWidthPx - leftW, 0, m_tileWidthPx, m_tileHeightPx);
    RECT rightSrc = {0, 0, rightW, m_tileHeightPx};
    RECT corner;
    RECT dr;
    CDDSurface* surf = ctx->GetSurface();
    i32 nCols = colR - colL - 1;
    i32 nRows = rowB - rowT - 1;

    i32 x, y, col, row, i;
    i32 rowBase;

    rowBase = m_tileRowOffsets[rowT];
    y = m_viewportRect.top;
    x = m_viewportRect.left;
    corner.left = m_tileWidthPx - leftW;
    corner.top = m_tileHeightPx - topH;
    corner.right = m_tileWidthPx;
    corner.bottom = m_tileHeightPx;
    DRAW_CELL(m_tileHandles[rowBase + colL], x, y, &corner);
    x += leftW;
    col = colL + 1;
    if (col >= m_tileColumns) {
        col = 0;
    }
    for (i = nCols; i > 0; i--) {
        DRAW_CELL(m_tileHandles[rowBase + col], x, y, &topSrc);
        x += m_tileWidthPx;
        if (++col >= m_tileColumns) {
            col = 0;
        }
    }
    corner.left = 0;
    corner.top = m_tileHeightPx - topH;
    corner.right = rightW;
    corner.bottom = m_tileHeightPx;
    DRAW_CELL(m_tileHandles[rowBase + col], x, y, &corner);

    y += topH;
    row = rowT + 1;
    if (row >= m_tileRows) {
        row = 0;
    }
    for (i32 r = nRows; r > 0; r--) {
        rowBase = m_tileRowOffsets[row];
        x = m_viewportRect.left;
        DRAW_CELL(m_tileHandles[rowBase + colL], x, y, &leftSrc);
        x += leftW;
        col = colL + 1;
        if (col >= m_tileColumns) {
            col = 0;
        }
        for (i = nCols; i > 0; i--) {
            DRAW_CELL(m_tileHandles[rowBase + col], x, y, &m_tileRect);
            x += m_tileWidthPx;
            if (++col >= m_tileColumns) {
                col = 0;
            }
        }
        DRAW_CELL(m_tileHandles[rowBase + col], x, y, &rightSrc);
        y += m_tileHeightPx;
        if (++row >= m_tileRows) {
            row = 0;
        }
    }

    RECT botSrc = {0, 0, m_tileWidthPx, botH};
    x = m_viewportRect.left;
    rowBase = m_tileRowOffsets[row];
    corner.left = m_tileWidthPx - leftW;
    corner.top = 0;
    corner.right = m_tileWidthPx;
    corner.bottom = botH;
    DRAW_CELL(m_tileHandles[rowBase + colL], x, y, &corner);
    x += leftW;
    col = colL + 1;
    if (col >= m_tileColumns) {
        col = 0;
    }
    for (i = nCols; i > 0; i--) {
        DRAW_CELL(m_tileHandles[rowBase + col], x, y, &botSrc);
        x += m_tileWidthPx;
        if (++col >= m_tileColumns) {
            col = 0;
        }
    }
    corner.left = 0;
    corner.top = 0;
    corner.right = rightW;
    corner.bottom = botH;
    DRAW_CELL(m_tileHandles[rowBase + col], x, y, &corner);
}
#undef DRAW_CELL

RVA(0x001628d0, 0x12)
i32 CLevelPlane::Prune() {
    if (m_spatialMgr == NULL) {
        return 0;
    }
    return m_spatialMgr->PruneCount();
}

// @early-stop
RVA(0x001628f0, 0x1fc)
i32 CLevelPlane::LoadObjectRecords(const char* recordCursor, i32 objectCount) {
    if (recordCursor == NULL) {
        return 0;
    }

    if (m_spatialMgr) {
        delete m_spatialMgr;
        m_spatialMgr = NULL;
    }

    RECT planeBounds;
    SET_RECT_COMPONENTS(planeBounds, 0, 0, m_planePixelWidth - 1, m_planePixelHeight - 1);

    CWap* world = GetWorld();
    CDynamicMgr* activeGroup = world->ChildGroup();
    if (activeGroup == NULL) {
        return 0;
    }
    CGameLevel* level = world->GetLevel();
    if (level == NULL) {
        return 0;
    }

    i32 defaultCellSize[2] = {
        level->m_defaultActiveGridCellSize[0],
        level->m_defaultActiveGridCellSize[1]
    };
    i32 largeCellSize[2] = {
        level->m_largeActiveGridCellSize[0],
        level->m_largeActiveGridCellSize[1]
    };
    i32 smallCellSize[2] = {
        level->m_smallActiveGridCellSize[0],
        level->m_smallActiveGridCellSize[1]
    };
    i32 defaultRegionSize[2] = {
        level->m_defaultActiveRegionSize.m_w,
        level->m_defaultActiveRegionSize.m_h
    };
    i32 largeRegionSize[2] = {
        level->m_largeActiveRegionSize.m_w,
        level->m_largeActiveRegionSize.m_h
    };
    i32 smallRegionSize[2] = {
        level->m_smallActiveRegionSize.m_w,
        level->m_smallActiveRegionSize.m_h
    };

    CWwdSpatialMgr* newSpatialMgr = new CWwdSpatialMgr;
    m_spatialMgr = newSpatialMgr;
    if (newSpatialMgr->Init(
            activeGroup,
            &planeBounds,
            defaultCellSize,
            largeCellSize,
            smallCellSize,
            defaultRegionSize,
            largeRegionSize,
            smallRegionSize
        )
        == 0) {
        delete m_spatialMgr;
        m_spatialMgr = NULL;
        return 0;
    }

    for (i32 objectIndex = 0; objectIndex < objectCount; objectIndex++) {
        // Byte-forced view of packed WWD storage.

        i32 bytesRead = ReadObjectRecord(reinterpret_cast<const PlaneObjectRecord*>(recordCursor));
        if (bytesRead == 0) {
            return 0;
        }
        recordCursor += bytesRead;
    }
    return 1;
}

static inline void ReadPlaneString(char* buf, const char*& cursor, i32 len) {
    i32 n = 0;
    if (len > 0) {
        memcpy(buf, cursor, len);
        cursor += len;
        n = len;
    }
    buf[n] = 0;
}

// @early-stop
RVA(0x00162af0, 0x806)

i32 CLevelPlane::ReadObjectRecord(const PlaneObjectRecord* record) {
    if (record == NULL) {
        return 0;
    }

    const i32* fields = record->m_fields;
    i32 nameLen = *fields++;
    i32 logicLen = *fields++;
    i32 imageSetLen = *fields++;
    i32 animationAndSoundNameLength = *fields++;
    i32 x = *fields++;
    i32 y = *fields++;
    i32 z = *fields++;
    i32 frameIndex = *fields++;
    i32 objectId = record->m_id;

    CSprite* obj = new CSprite(GetWorld(), objectId, 0);
    if (obj == NULL) {
        return 0;
    }

    const char* strCursor = record->m_strings;
    char stringBuffer[0x400];

    ReadPlaneString(stringBuffer, strCursor, nameLen);
    CString name(stringBuffer);

    ReadPlaneString(stringBuffer, strCursor, logicLen);
    CString logicTypeName(stringBuffer);

    ReadPlaneString(stringBuffer, strCursor, imageSetLen);
    CString imageSetName(stringBuffer);

    ReadPlaneString(stringBuffer, strCursor, animationAndSoundNameLength);
    CString animationAndSoundName(stringBuffer);

    if (x < 0 || x >= m_planePixelWidth || y < 0 || y >= m_planePixelHeight) {
        i32 bytesRead = static_cast<i32>((strCursor - record->m_strings)) + 0x11c;
        delete obj;
        return bytesRead;
    }

    if (logicTypeName.IsEmpty()) {
        i32 bytesRead = static_cast<i32>((strCursor - record->m_strings)) + 0x11c;
        delete obj;
        return bytesRead;
    }

    CLogic* logicTemplate =
        GetWorld()->GetLogicRegistry()->FindTemplate(static_cast<const char*>(logicTypeName));
    if (logicTemplate == NULL) {
        i32 bytesRead = static_cast<i32>((strCursor - record->m_strings)) + 0x11c;
        delete obj;
        return bytesRead;
    }

    if (obj->Setup(x, y, z, logicTemplate) == 0) {
        delete obj;
        return 0;
    }

    obj->AddFlags(IDX(WWD_GAME_OBJECT_FLAG_WORLD_SPACE));

    CLogic* logicRecord = obj->GetLogicRecord();
    if (logicRecord == NULL) {
        delete obj;
        return 0;
    }

    if (!imageSetName.IsEmpty()) {
        if (frameIndex != -1) {
            obj->SetImageFrameByName(static_cast<const char*>(imageSetName), frameIndex);
        } else {
            obj->SetImageSetByName(static_cast<const char*>(imageSetName));
        }
    }

    if (!animationAndSoundName.IsEmpty()) {
        obj->SetAnimationByName(static_cast<const char*>(animationAndSoundName), 0);
        obj->SetSoundCueByName(static_cast<const char*>(animationAndSoundName));
    }

    if (!name.IsEmpty()) {
        obj->m_name = static_cast<const char*>(name);
    }

    fields++;

    obj->AddFlags(static_cast<u32>(*fields++));
    obj->m_stateFlags = static_cast<SpriteStateFlags>(*fields++);
    logicRecord->m_userFlags = *fields++;

    obj->m_score = *fields++;
    obj->m_points = *fields++;
    obj->m_powerup = *fields++;
    obj->m_damage = *fields++;
    obj->m_smarts = *fields++;
    obj->m_health = *fields++;
    SET_RECT_COMPONENTS(obj->m_extent, *fields++, *fields++, *fields++, *fields++);
    SET_RECT_COMPONENTS(obj->m_area, *fields++, *fields++, *fields++, *fields++);
    SET_RECT_COMPONENTS(obj->m_switchRect, *fields++, *fields++, *fields++, *fields++);
    SET_RECT_COMPONENTS(obj->m_clip, *fields++, *fields++, *fields++, *fields++);

    if (obj->m_area.left == 0 && obj->m_area.right == 0) {
        obj->m_area.left = COORD_UNSET;
    }
    if (obj->m_extent.left == 0 && obj->m_extent.right == 0) {
        obj->m_extent.left = COORD_UNSET;
    }
    if (obj->m_clip.left == 0 && obj->m_clip.right == 0) {
        obj->m_clip.left = COORD_UNSET;
    }
    if (obj->m_switchRect.left == 0 && obj->m_switchRect.right == 0) {
        obj->m_switchRect.left = COORD_UNSET;
    }

    SET_RECT_COMPONENTS(logicRecord->m_userRect1, *fields++, *fields++, *fields++, *fields++);
    SET_RECT_COMPONENTS(logicRecord->m_userRect2, *fields++, *fields++, *fields++, *fields++);
    logicRecord->m_user1 = *fields++;
    logicRecord->m_user2 = *fields++;
    logicRecord->m_user3 = *fields++;
    logicRecord->m_user4 = *fields++;
    logicRecord->m_user5 = *fields++;
    logicRecord->m_user6 = *fields++;
    logicRecord->m_user7 = *fields++;
    logicRecord->m_user8 = *fields++;
    logicRecord->m_minX = *fields++;
    logicRecord->m_minY = *fields++;
    logicRecord->m_maxX = *fields++;
    logicRecord->m_maxY = *fields++;
    obj->m_speedX = *fields++;
    obj->m_speedY = *fields++;
    logicRecord->m_tweakX = *fields++;
    logicRecord->m_tweakY = *fields++;
    logicRecord->m_counter = *fields++;
    logicRecord->SetSpeed(*fields++);
    logicRecord->m_width = *fields++;
    logicRecord->m_height = *fields++;
    obj->m_direction = *fields++;
    obj->m_faceDirection = *fields++;
    logicRecord->m_timeDelay = *fields++;
    logicRecord->m_frameDelay = *fields++;
    obj->m_objectType = static_cast<WwdObjectType>(*fields++);
    obj->m_hitTypeFlags = static_cast<WwdObjectType>(*fields++);

    u32 w = static_cast<u32>(*fields++);
    if (w > 0) {
        obj->m_strideX = static_cast<i32>(w);
    }
    u32 h = static_cast<u32>(*fields++);
    if (h > 0) {
        obj->m_strideY = static_cast<i32>(h);
    }

    m_spatialMgr->ParkObject(static_cast<CWwdGameObject*>(obj));

    return static_cast<i32>((strCursor - record->m_strings)) + 0x11c;
}

RVA(0x00163300, 0x70)
i32 CLevelPlane::ActivateVisibleObjects() {
    CWwdSpatialMgr* scroll = m_spatialMgr;
    if (scroll == NULL) {
        return 0;
    }

    u32 flags = m_flags;

    i32 x, y;
    if (flags & IDX(WWD_PLANE_FLAG_X_WRAPPING)) {
        x = static_cast<i32>(m_scrollCenterX);
    } else {
        i32 right = m_planeViewRect.right;
        x = (right + m_planeViewRect.left) / 2 + 1;
    }
    if (flags & IDX(WWD_PLANE_FLAG_Y_WRAPPING)) {
        y = static_cast<i32>(m_scrollCenterY);
    } else {
        i32 bottom = m_planeViewRect.bottom;
        y = (bottom + m_planeViewRect.top) / 2 + 1;
    }
    return scroll->ActivateAt(x, y);
}

RVA(0x00163370, 0x70)
i32 CLevelPlane::DeactivateDistantObjects() {
    CWwdSpatialMgr* scroll = m_spatialMgr;
    if (scroll == NULL) {
        return 0;
    }

    u32 flags = m_flags;

    i32 x, y;
    if (flags & IDX(WWD_PLANE_FLAG_X_WRAPPING)) {
        x = static_cast<i32>(m_scrollCenterX);
    } else {
        i32 right = m_planeViewRect.right;
        x = (right + m_planeViewRect.left) / 2 + 1;
    }
    if (flags & IDX(WWD_PLANE_FLAG_Y_WRAPPING)) {
        y = static_cast<i32>(m_scrollCenterY);
    } else {
        i32 bottom = m_planeViewRect.bottom;
        y = (bottom + m_planeViewRect.top) / 2 + 1;
    }
    return scroll->DeactivateOutside(x, y);
}

RVA(0x001633e0, 0x12)
i32 CLevelPlane::ActivateKeepActiveObjects() {
    if (m_spatialMgr == NULL) {
        return 0;
    }
    return m_spatialMgr->ActivateKeepActiveObjects();
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00163400, 0x12)
i32 CLevelPlane::ActivateAllObjects() {
    if (m_spatialMgr == NULL) {
        return 0;
    }
    return m_spatialMgr->ActivateAllObjects();
}

RVA(0x00163420, 0xf0)
void CLevelPlane::UpdateActiveRegionSizes() {
    if (m_spatialMgr == NULL) {
        return;
    }
    CGameLevel* level = GetWorld()->GetLevel();
    if (level == NULL) {
        return;
    }

    i32 defaultWidth = level->m_defaultActiveRegionSize.m_w;
    i32 defaultHeight = level->m_defaultActiveRegionSize.m_h;

    LevelDims largeSize;
    largeSize.m_w = level->m_largeActiveRegionSize.m_w;
    largeSize.m_h = level->m_largeActiveRegionSize.m_h;
    LevelDims smallSize;
    smallSize.m_w = level->m_smallActiveRegionSize.m_w;
    smallSize.m_h = level->m_smallActiveRegionSize.m_h;

    CWwdSpatialMgr* spatialMgr = m_spatialMgr;
    SET_RECT_COMPONENTS(spatialMgr->m_defaultRegionRect, 0, 0, defaultWidth - 1, defaultHeight - 1);
    spatialMgr->m_defaultRegionHalfWidth = defaultWidth / 2;
    spatialMgr->m_defaultRegionHalfHeight = defaultHeight / 2;

    spatialMgr = m_spatialMgr;
    SET_RECT_COMPONENTS(spatialMgr->m_largeRegionRect, 0, 0, largeSize.m_w - 1, largeSize.m_h - 1);
    spatialMgr->m_largeRegionHalfWidth = largeSize.m_w / 2;
    spatialMgr->m_largeRegionHalfHeight = largeSize.m_h / 2;

    spatialMgr = m_spatialMgr;
    SET_RECT_COMPONENTS(spatialMgr->m_smallRegionRect, 0, 0, smallSize.m_w - 1, smallSize.m_h - 1);
    spatialMgr->m_smallRegionHalfWidth = smallSize.m_w / 2;
    spatialMgr->m_smallRegionHalfHeight = smallSize.m_h / 2;

    spatialMgr = m_spatialMgr;
    spatialMgr->m_activeCenter.m_x = -22222;
    spatialMgr->m_activeCenter.m_y = -22222;
}

// @early-stop
RVA(0x00163510, 0x156)
i32 CLevelPlane::ValidateTiles(char* errOut) {
    if (IsValid() == 0) {
        return 0;
    }

    char msg[0x80];
    i32 result = 1;
    for (i32 row = 0; row < m_tileRows; row++) {
        for (i32 col = 0; col < m_tileColumns; col++) {
            i32 handle = m_tileHandles[m_tileRowOffsets[row] + col];
            if (handle == s_tileInvisible || static_cast<u32>(handle) == WWD_TILE_FILLED) {
                continue;
            }
            u32 setIdx = static_cast<u32>(handle) >> 16;
            CImageSet* frame = ImageSetAt(setIdx);
            if (frame == NULL) {
                result = 0;
                if (errOut != NULL) {
                    sprintf(
                        msg,
                        "Plane %s: Bad map image set value (%i) at %i,%i\n",
                        m_planeName,
                        setIdx,
                        col,
                        row
                    );
                    strcat(errOut, msg);
                }
                continue;
            }
            i32 tile = handle & WWD_TILE_IMAGE_SET_INDEX_MASK;
            CImage* resolved = frame->GetAt(tile);
            if (resolved == NULL) {
                result = 0;
                if (errOut != NULL) {
                    sprintf(
                        msg,
                        "Plane %s: Bad map tile value (%i) at %i,%i\n",
                        m_planeName,
                        tile,
                        col,
                        row
                    );
                    strcat(errOut, msg);
                }
            }
        }
    }
    return result;
}

RVA(0x00163670, 0x95)
void CLevelPlane::ResolveColorKey() {
    ColorDepth format = GetWorld()->GetDisplayBuffers()->GetFrontSurface()->m_bpp;
    if (format == BPP_PALETTED_8) {
        return;
    }
    if (format != BPP_RGB_16) {
        return;
    }

    i32 idx = m_fillFx.dwFillColor;
    if (idx < 0) {
        return;
    }
    if (idx > 0xff) {
        return;
    }

    CDDrawPaletteResource* owner = GetWorld()->m_paletteRegistry->m_activePalette;
    if (owner == NULL) {
        return;
    }
    PALETTEENTRY* pal = owner->m_palette->m_entries;
    if (pal == NULL) {
        return;
    }

    u16 packed = PackPalEntry16(pal[idx].peRed, pal[idx].peGreen, pal[idx].peBlue);
    m_fillFx.dwFillColor = packed;
}

RVA(0x00163710, 0x60)
i32 CLevelPlane::Archive(CArchiver* ar, i32 mode, u32, long) {
    if (!ar) {
        return 0;
    }
    switch (mode) {
        case SERIAL_PRESAVE:
            return 1;
        case SERIAL_SAVE:
            if (!Save(ar)) {
                return 0;
            }
            break;
        case SERIAL_POSTSAVE:
            return 1;
        case SERIAL_PRELOAD:
            return 1;
        case SERIAL_LOAD:
            if (!Load(ar)) {
                return 0;
            }
            break;
        case SERIAL_POSTLOAD:
            return 1;
    }
    return 1;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00163770, 0xe)
i32 CLevelPlane::CanSave(CArchiver* s) {
    return s != NULL;
}

RVA(0x00163780, 0x134)
i32 CLevelPlane::Save(CArchiver* s) {
    if (s == NULL) {
        return 0;
    }

    s->Write(&m_scrollCenterX, sizeof(m_scrollCenterX));
    s->Write(&m_scrollCenterY, sizeof(m_scrollCenterY));
    s->Write(&m_scrollScaleX, sizeof(m_scrollScaleX));
    s->Write(&m_scrollScaleY, sizeof(m_scrollScaleY));
    s->Write(&m_planeViewRect.left, sizeof(m_planeViewRect));
    s->Write(&m_zCoord, sizeof(m_zCoord));
    s->Write(&m_scrollPixelX, sizeof(m_scrollPixelX));
    s->Write(&m_scrollPixelY, sizeof(m_scrollPixelY));
    s->Write(&m_movementXPercent, sizeof(m_movementXPercent));
    s->Write(&m_movementYPercent, sizeof(m_movementYPercent));

    i32 gridSize = m_tileColumns * m_tileRows * 4;
    s->Write(&gridSize, sizeof(gridSize));
    s->Write(m_tileHandles, gridSize);

    char buf[SERIAL_NAME_LEN];
    memset(buf, 0, sizeof(buf));
    strcpy(buf, m_planeName);
    s->Write(buf, SERIAL_NAME_LEN);
    return 1;
}

RVA(0x001638c0, 0x140)
i32 CLevelPlane::Load(CArchiver* s) {
    if (s == NULL) {
        return 0;
    }

    s->Read(&m_scrollCenterX, sizeof(m_scrollCenterX));
    s->Read(&m_scrollCenterY, sizeof(m_scrollCenterY));
    s->Read(&m_scrollScaleX, sizeof(m_scrollScaleX));
    s->Read(&m_scrollScaleY, sizeof(m_scrollScaleY));
    s->Read(&m_planeViewRect.left, sizeof(m_planeViewRect));
    s->Read(&m_zCoord, sizeof(m_zCoord));
    s->Read(&m_scrollPixelX, sizeof(m_scrollPixelX));
    s->Read(&m_scrollPixelY, sizeof(m_scrollPixelY));
    s->Read(&m_movementXPercent, sizeof(m_movementXPercent));
    s->Read(&m_movementYPercent, sizeof(m_movementYPercent));

    i32 gridSize = 0;
    s->Read(&gridSize, sizeof(gridSize));
    if (gridSize != m_tileRows * m_tileColumns * 4) {
        return 0;
    }
    s->Read(m_tileHandles, gridSize);

    char buf[SERIAL_NAME_LEN];
    s->Read(buf, SERIAL_NAME_LEN);
    strcpy(m_planeName, buf);
    return 1;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00163a00, 0xe)
i32 CLevelPlane::CanLoad(CArchiver* s) {
    return s != NULL;
}

RVA_COMPGEN(0x00163a10, 0x7, ??1CWwdGridIter@@UAE@XZ)
RVA_COMPGEN(0x00163a20, 0x1e, ??_GCWwdGridIter@@UAEPAXI@Z)
RVA_COMPGEN(0x00163a40, 0x41, ??1CWwdSpatialMgr@@QAE@XZ)
RVA_COMPGEN(0x00163ad0, 0x1e, ??_GCLevelPlane@@UAEPAXI@Z)
