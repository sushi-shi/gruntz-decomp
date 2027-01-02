#include <Wwd/StdAfx.h>

#include <rva.h>

#include <Wwd/WorldMgr.h>

#include <Wwd/DynamicMgr.h>
#include <Enums.h>
#include <Globals.h>
#include <Gruntz/ImageSets.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Logic/UserLogic.h>
#include <Wwd/WorldMgrInline.h>
#include <Wwd/Archiver.h>
#include <Pix16.h>
#include <RectMacros.h>
#include <RezMgr/rezmgr.h>
#include <Wap/Wap.h>
#include <Wap32/CoordUnset.h>
#include <Wap32/Object.h>
#include <Wap32/TileGeometry.h>
#include <Wwd/MoveFlags.h>
#include <Wwd/MoveMode.h>
#include <Wwd/Plane.h>
#include <Wwd/WwdFile.h>
#include <Wwd/WwdObjectType.h>

#include <stdlib.h>
#include <string.h>
#include <zlib.h>

RVA(0x0015ccd0, 0x118)
CWorldMgr::CWorldMgr(CWap* owner, i32 id, i32 flags) : CWapObj(owner, id, flags, CWapObj::NO_SEED) {
    m_viewportRect.left = COORD_UNSET;
    m_mainPlane = NULL;
    m_mainIndex = PLANE_INDEX_NONE;
    m_maxStepX = 64;
    m_maxStepY = 64;
    m_checksum = 0;
    SetSpatialDefaults();
}

RVA(0x0015cdf0, 0xb8)
b32 CWorldMgr::LoadFileWithViewport(const char* path, LevelCoordRect* viewport) {
    m_viewportRect = *viewport;
    SetSpatialDefaults();
    if (!LoadFromFile(path)) {
        Term();
        return false;
    }
    return true;
}

RVA(0x0015ceb0, 0xb8)
b32 CWorldMgr::LoadSourceWithViewport(CRezItm* source, LevelCoordRect* viewport) {
    m_viewportRect = *viewport;
    SetSpatialDefaults();
    if (!LoadFromSource(source)) {
        Term();
        return false;
    }
    return true;
}

RVA(0x0015cf70, 0xb8)
b32 CWorldMgr::LoadWwdWithViewport(WwdHeader* hdr, LevelCoordRect* viewport) {
    m_viewportRect = *viewport;
    SetSpatialDefaults();
    if (!LoadWwd(hdr)) {
        Term();
        return false;
    }
    return true;
}

RVA(0x0015d030, 0x92)
b32 CWorldMgr::SetViewportSize(i32 w, i32 h) {
    SetLevelViewport(&m_viewportRect, w, h);
    SetSpatialDefaults();
    return true;
}

RVA(0x0015d0d0, 0x99)
b32 CWorldMgr::SetViewportRect(LevelCoordRect* viewport) {
    m_viewportRect = *viewport;
    SetSpatialDefaults();
    return true;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0015d170, 0x73)
void CWorldMgr::SetSpatialDefaults() {
    m_defaultActiveGridCellSize.cx = 500;
    m_defaultActiveGridCellSize.cy = 250;
    m_largeActiveGridCellSize.cx = 1000;
    m_largeActiveGridCellSize.cy = 1000;
    m_smallActiveGridCellSize.cx = 250;
    m_smallActiveGridCellSize.cy = 125;
    m_defaultActiveRegionSize.cx = 1600;
    m_defaultActiveRegionSize.cy = 1200;
    m_largeActiveRegionSize.cx = 2560;
    m_largeActiveRegionSize.cy = 1920;
    m_smallActiveRegionSize.cx = 768;
    m_smallActiveRegionSize.cy = 576;
}

RVA(0x0015d1f0, 0x87)
void CWorldMgr::Term() {
    RELEASE_LEVEL_CHILDREN;
    m_viewportRect.left = COORD_UNSET;
    m_mainPlane = NULL;
    m_mainIndex = PLANE_INDEX_NONE;
    memset(&m_header, 0, sizeof(m_header));
}

RVA(0x0015d280, 0x279)
b32 CWorldMgr::LoadWwd(WwdHeader* hdr) {
    ReleaseChildren();

    WwdHeader* header = hdr;
    if (header->m_headerSize > sizeof(*header)) {
        return false;
    }

    m_header = *header;

    Bytef* inflated = NULL;
    if (header->m_flags & IDX(WWD_FLAG_COMPRESS)) {
        u32 size = header->m_mainBlockLength + header->m_headerSize + 32;
        Bytef* buffer = new Bytef[size + 32];
        if (buffer == NULL) {
            return false;
        }

        // Byte-forced view of packed WWD storage.
        hdr = reinterpret_cast<WwdHeader*>(InflateMainBlock(header, buffer, size));
        if (hdr == NULL) {
            delete[] buffer;
            return false;
        }
        inflated = buffer;
    }

    strcpy(m_levelName, header->m_name);
    SetFlags(header->m_flags);
    m_checksum = header->m_checksum;

    // Byte-forced view of packed WWD storage.
    char* block = reinterpret_cast<char*>(hdr);
    const WwdPlaneHeader* planes =
        reinterpret_cast<const WwdPlaneHeader*>(block + header->m_planesOffset);
    for (u32 i = 0; i < header->m_numPlanes; i++) {
        if (ReadPlane(&planes[i], block, &m_viewportRect) == NULL) {
            goto fail;
        }
    }

    if (header->m_tileDescriptionsOffset > 0) {
        // Byte-forced view of packed WWD storage.
        WwdTileDescTable* table =
            reinterpret_cast<WwdTileDescTable*>(block + header->m_tileDescriptionsOffset);
        if (ReadImageSets(table, table->m_descriptors) < 0) {
            goto fail;
        }
    }

    // Retail bug: a level in which no plane has the main flag leaves m_mainPlane NULL, and this goes
    // through it. The load should fail then.
    SetScrollPosition(header->m_startX, header->m_startY);

    if (inflated != NULL) {
        delete[] inflated;
    }
    return true;

fail:
    if (inflated != NULL) {
        delete[] inflated;
    }
    return false;
}

RVA(0x0015d500, 0x127)
b32 CWorldMgr::LoadFromFile(const char* path) {
    CFile file;
    if (!file.Open(path, CFile::modeRead)) {
        return false;
    }

    RecordBytes<WwdHeader> data;
    data.m_bytes = new u8[file.GetLength()];
    if (data.m_bytes == NULL) {
        return false;
    }

    file.Read(data.m_bytes, file.GetLength());
    if (!LoadWwd(data.m_rec)) {
        delete[] data.m_bytes;
        return false;
    }
    delete[] data.m_bytes;
    return true;
}

RVA(0x0015d630, 0x41)
b32 CWorldMgr::LoadFromSource(CRezItm* source) {
    void* data = source->Load();
    if (data == NULL) {
        return false;
    }

    if (!LoadWwd(static_cast<WwdHeader*>(data))) {
        source->UnLoad();
        return false;
    }
    source->UnLoad();
    return true;
}

RVA(0x0015d680, 0x71)
void CWorldMgr::ReleaseChildren() {
    RELEASE_LEVEL_CHILDREN;
    m_mainPlane = NULL;
    m_mainIndex = PLANE_INDEX_NONE;
}

RVA(0x0015d700, 0x81)
b32 CWorldMgr::SetViewportSizeAndUpdatePlanes(i32 w, i32 h) {
    if (w <= 0) {
        return false;
    }
    if (h <= 0) {
        return false;
    }
    i32 right = w - 1;
    i32 bottom = h - 1;
    LevelCoordRect viewport;
    SET_RECT_COMPONENTS(viewport, 0, 0, right, bottom);
    UpdatePlaneViewports(&viewport);
    return true;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0015d790, 0x8b)
i32 CWorldMgr::ReadImageSets(const WwdTileDescTable* table, char* cursor) {
    if (cursor == NULL) {
        return -1;
    }
    if (table == NULL) {
        return -1;
    }
    i32 count = 0;
    for (u32 i = 0; i < table->m_count; i++) {
        RecordBytes<WwdTileImageRecord> record;
        record.m_chars = cursor;
        CTileImageSet* set = ReadImageSet(record.m_rec);
        if (set == NULL) {
            return -1;
        }
        count++;
        cursor += set->GetRecordSize();
        m_imageSets.SetAtGrow(i, set);
    }
    return count;
}

RVA(0x0015d820, 0xa3)
CTileImageSet* CWorldMgr::ReadImageSet(WwdTileImageRecord* record) {
    if (record == NULL) {
        return NULL;
    }
    CTileImageSet* set;
    switch (record->m_kind) {
        case TILE_IMAGESET_SINGLE:
            set = new CUniformTileImageSet;
            break;
        case TILE_IMAGESET_DOUBLE:
            set = new CRectTileImageSet;
            break;
        case TILE_IMAGESET_MASK:
            set = new CPixelTileImageSet;
            break;
        default:
            return NULL;
    }

    if (!set->Parse(record)) {
        delete set;
        return NULL;
    }
    return set;
}

RVA(0x0015d8d0, 0xc3)
CPlane* CWorldMgr::ReadPlane(const WwdPlaneHeader* header, const char* block, RECT*) {
    CPlane* plane = new CPlane(GetWorld(), m_planes.GetSize(), 0);
    if (!plane->Read(header, block, &m_viewportRect)) {
        delete plane;
        return NULL;
    }

    m_planes.SetAtGrow(m_planes.GetSize(), plane);
    if (HAS(static_cast<WwdPlaneFlags>(plane->m_flags), WWD_PLANE_FLAG_MAIN_PLANE)) {
        m_mainPlane = plane;
        m_mainIndex = m_planes.GetUpperBound();
    }
    return plane;
}

RVA(0x0015d9a0, 0xdc)
CPlane* CWorldMgr::ReadObjectPlane(
    i32 tileColumns,
    i32 tileRows,
    i32 tileWidthPx,
    i32 tileHeightPx,
    i32 movementXPercent,
    i32 movementYPercent,
    const char* name
) {
    CPlane* plane = new CPlane(GetWorld(), m_planes.GetSize(), 0);
    if (!plane->Init(
            tileColumns,
            tileRows,
            tileWidthPx,
            tileHeightPx,
            movementXPercent,
            movementYPercent,
            &m_viewportRect,
            name
        )) {
        delete plane;
        return NULL;
    }

    m_planes.SetAtGrow(m_planes.GetSize(), plane);
    if (HAS(static_cast<WwdPlaneFlags>(plane->m_flags), WWD_PLANE_FLAG_MAIN_PLANE)) {
        m_mainPlane = plane;
        m_mainIndex = m_planes.GetUpperBound();
    }
    return plane;
}

RVA(0x0015da80, 0x47)
void CWorldMgr::UpdatePlaneViewports(LevelCoordRect* viewport) {
    m_viewportRect = *viewport;
    for (i32 i = 0; i < m_planes.GetSize(); i++) {
        static_cast<CPlane*>(m_planes[i])->SetViewportRect(viewport);
    }
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0015dad0, 0x2c)
void CWorldMgr::DrawThroughMainPlane(CVirtPage* target) {
    for (i32 i = 0; i <= m_mainIndex; i++) {
        static_cast<CPlane*>(m_planes[i])->Draw(target);
    }
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0015db00, 0x2e)
void CWorldMgr::DrawAfterMainPlane(CVirtPage* target) {
    for (i32 i = m_mainIndex + 1; i < m_planes.GetSize(); i++) {
        static_cast<CPlane*>(m_planes[i])->Draw(target);
    }
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0015db30, 0xae)
b32 CWorldMgr::RemovePlane(i32 index) {
    CPlane* plane = GetPlane(index);
    if (plane == NULL) {
        return false;
    }
    b32 wasMain = HAS(static_cast<WwdPlaneFlags>(plane->m_flags), WWD_PLANE_FLAG_MAIN_PLANE);
    delete plane;
    // Retail bug: the planes behind move down by one, but m_mainIndex stays when the main plane is
    // one of them.
    m_planes.RemoveAt(index);
    if (wasMain) {
        i32 last = m_planes.GetUpperBound();
        plane = GetPlane(last);
        if (plane != NULL) {
            ResetMainPlane();
            m_mainIndex = last;
            m_mainPlane = plane;
            plane->AddFlags(IDX(WWD_PLANE_FLAG_MAIN_PLANE));
        }
    }
    return true;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0015dbe0, 0x70)
b32 CWorldMgr::MovePlane(i32 from, i32 to) {
    if (from >= 0 && to < m_planes.GetSize()) {
        if (from == to) {
            return true;
        }
        CPlane* plane = GetPlane(from);
        if (plane != NULL) {
            m_planes.RemoveAt(from);
            m_planes.InsertAt(to, plane);
            // Retail bug: m_mainIndex is changed only when the main plane itself is moved, not when
            // another one is carried past it.
            if (plane == m_mainPlane) {
                m_mainIndex = to;
            }
            return true;
        }
    }
    return false;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0015dc50, 0x33)
void CWorldMgr::ResetMainPlane() {
    m_mainIndex = PLANE_INDEX_NONE;
    m_mainPlane = NULL;
    for (i32 i = 0; i < m_planes.GetSize(); i++) {
        static_cast<CPlane*>(m_planes[i])->ClearFlags(IDX(WWD_PLANE_FLAG_MAIN_PLANE));
    }
}

RVA(0x0015dc90, 0x141)
void CWorldMgr::Draw(CVirtPage* target, CDynamicMgr* objects) {
    CObList* list = objects->GetList();

    if ((m_flags & IDX(WWD_FLAG_USE_Z_COORDS)) && list != NULL && GetPlane(0) != NULL) {
        GetPlane(0)->Draw(target);
        POSITION pos = list->GetHeadPosition();

        for (i32 i = 1; i < m_planes.GetSize(); i++) {
            i32 planeZ = GetPlane(i)->m_zCoord;
            b32 reachedPlane = false;
            while (pos != NULL && !reachedPlane) {
                POSITION current = pos;
                CDynamic* object = objects->GetNextObject(pos);
                if (object->GetSortKey() < planeZ) {
                    object->Render(target);
                } else {
                    pos = current;
                    reachedPlane = true;
                }
            }
            GetPlane(i)->Draw(target);
        }

        while (pos != NULL) {
            objects->GetNextObject(pos)->Render(target);
        }
        return;
    }

    DrawThroughMainPlane(target);
    objects->RenderChildren(target);
    DrawAfterMainPlane(target);
}

RVA(0x0015dde0, 0x5c)
CPlane* CWorldMgr::FindPlaneByName(const char* name) {
    for (i32 i = 0; i < m_planes.GetSize(); i++) {
        CPlane* plane = GetPlane(i);
        if (stricmp(name, plane->m_name) == 0) {
            return plane;
        }
    }
    return NULL;
}

RVA(0x0015de40, 0x164)
i32 CWorldMgr::MoveToward(CDynamic* object, i32 destX, i32 destY, i32 moveFlags) {
    if (abs(object->GetScreenX() - destX) <= m_maxStepX
        && abs(object->GetScreenY() - destY) <= m_maxStepY) {
        return DispatchMove(object, destX, destY, moveFlags);
    }
    if (object->m_flags & IDX(WWD_GAME_OBJECT_FLAG_ON_CARRIER)) {
        return DispatchMove(object, destX, destY, moveFlags);
    }
    MoveMode mode = object->GetMoveMode();
    if (mode == MOVE_DIRECT) {
        return DispatchMove(object, destX, destY, moveFlags);
    }

    i32 result;
    b32 moving = true;
    i32 goalX = destX;
    i32 goalY = destY;
    i32 stepX = m_maxStepX;
    i32 stepY = m_maxStepY;
    if (object->GetScreenX() > goalX) {
        stepX = -stepX;
    }
    if (object->GetScreenY() > goalY) {
        stepY = -stepY;
    }
    do {
        destX = object->GetScreenX() + stepX;
        if (stepX > 0) {
            if (destX > goalX) {
                destX = goalX;
            }
        } else if (destX < goalX) {
            destX = goalX;
        }
        destY = object->GetScreenY() + stepY;
        if (stepY > 0) {
            if (destY > goalY) {
                destY = goalY;
            }
        } else if (destY < goalY) {
            destY = goalY;
        }
        result = DispatchMove(object, destX, destY, moveFlags);
        if (object->GetMoveMode() != mode) {
            moving = false;
        } else if (result & IDX(MOVE_RESULT_TILE_COLLISION)) {
            moving = false;
        } else if (object->GetScreenX() == goalX && object->GetScreenY() == goalY) {
            moving = false;
        } else if (result & IDX(MOVE_RESULT_NO_POSITION_CHANGE)) {
            moving = false;
        }
    } while (moving);
    return result;
}

RVA(0x0015dfb0, 0x180)
i32 CWorldMgr::DispatchMove(CDynamic* object, i32 destX, i32 destY, i32 moveFlags) {
    if (m_flags & IDX(WWD_FLAG_NO_GRAVITY)) {
        return ApplyMove(object, destX, destY, moveFlags);
    }

    i32 result = 0;
    MoveMode mode = object->GetMoveMode();
    i32 prevX = object->GetScreenX();
    i32 prevY = object->GetScreenY();

    switch (mode) {
        case MOVE_GROUNDED:
        case MOVE_GROUNDED_2:
        case MOVE_GROUNDED_5:
            result = MoveGrounded(object, destX, destY, moveFlags);
            break;
        case MOVE_RISING:
            result = MoveRising(object, destX, destY, moveFlags);
            if (object->GetMoveMode() == MOVE_FALLING) {
                result |= IDX(MOVE_RESULT_TILE_TOP);
            }
            break;
        case MOVE_FALLING:
            result = MoveFalling(object, destX, destY, moveFlags);
            if (object->GetMoveMode() == MOVE_GROUNDED) {
                result |= IDX(MOVE_RESULT_TILE_BOTTOM);
            }
            break;
        case MOVE_AUTO_VERTICAL:
            if (destY < prevY) {
                result = MoveRising(object, destX, destY, moveFlags);
                if (object->GetMoveMode() == MOVE_FALLING) {
                    result |= IDX(MOVE_RESULT_TILE_TOP);
                    object->SetMoveMode(MOVE_AUTO_VERTICAL);
                }
            } else {
                result = MoveFalling(object, destX, destY, moveFlags);
                if (object->GetMoveMode() == MOVE_GROUNDED) {
                    result |= IDX(MOVE_RESULT_TILE_BOTTOM);
                }
            }
            break;
        case MOVE_CLIMBING:
            result = MoveClimbing(object, destX, destY, moveFlags);
            break;
        case MOVE_DIRECT:
            object->SetScreenX(destX);
            object->SetScreenY(destY);
            break;
    }

    if (result & IDX(MOVE_RESULT_AXIS_BLOCKED | MOVE_RESULT_TILE_TOP | MOVE_RESULT_TILE_BOTTOM)) {
        result |= IDX(MOVE_RESULT_TILE_COLLISION);
    }
    u32 objectFlags = object->m_flags;
    if (objectFlags & IDX(WWD_GAME_OBJECT_FLAG_TOUCHED_DEATH_TILE)) {
        result |= IDX(MOVE_RESULT_DEATH_TILE);
    }
    if (objectFlags & IDX(WWD_GAME_OBJECT_FLAG_ON_CARRIER)) {
        result |= IDX(MOVE_RESULT_ON_CARRIER);
    }
    if (object->GetScreenX() == prevX && object->GetScreenY() == prevY) {
        result |= IDX(MOVE_RESULT_NO_POSITION_CHANGE);
    }
    return result;
}

RVA(0x0015e130, 0x1bb)
i32 CWorldMgr::MoveGrounded(CDynamic* object, i32 destX, i32 destY, i32 moveFlags) {
    i32 result = 0;

    if (destX > object->GetScreenX()) {
        result = ResolveRightCollision(object, destX, destY, &destX, moveFlags);
    } else if (destX < object->GetScreenX()) {
        result = ResolveLeftCollision(object, destX, destY, &destX, moveFlags);
    }

    if (destY < object->GetScreenY()) {
        destY = ResolveCeilingCollision(object, destX, destY, moveFlags);
    }

    if (moveFlags & IDX(MOVE_REQUEST_PROBE_TOP)) {
        i32 climbX;
        if (FindClimbAbove(object, destX, destY, &climbX, moveFlags)) {
            if (moveFlags & IDX(MOVE_REQUEST_CENTER_ON_CLIMB)) {
                destX = climbX;
            }
            object->SetMoveMode(MOVE_CLIMBING);
            goto done;
        }
    } else if (moveFlags & IDX(MOVE_REQUEST_PROBE_BOTTOM)) {
        i32 climbX;
        if (FindClimbBelow(object, destX, destY, &climbX, moveFlags)) {
            if (moveFlags & IDX(MOVE_REQUEST_CENTER_ON_CLIMB)) {
                destX = climbX;
            }
            object->SetMoveMode(MOVE_CLIMBING);
            goto done;
        }
    }

    if (object->m_flags & IDX(WWD_GAME_OBJECT_FLAG_ON_CARRIER)) {
        if (!IsOnPlatform(object, object->m_carrier, destX, destY, moveFlags)) {
            object->SetMoveMode(MOVE_FALLING);
        }
    } else {
        destY = CheckFooting(object, destX, destY, moveFlags);
    }
done:
    object->SetScreenX(destX);
    object->SetScreenY(destY);
    return result;
}

RVA(0x0015e2f0, 0x1b7)
i32 CWorldMgr::MoveFalling(CDynamic* object, i32 destX, i32 destY, i32 moveFlags) {
    i32 requestedX = destX;
    i32 result = 0;

    if (destX > object->GetScreenX()) {
        result = ResolveRightCollision(object, destX, destY, &destX, moveFlags);
    } else if (destX < object->GetScreenX()) {
        result = ResolveLeftCollision(object, destX, destY, &destX, moveFlags);
    }

    if (moveFlags & IDX(MOVE_REQUEST_LAND_ON_PLATFORM)) {
        i32 landingY;
        if (TryLandOnPlatform(object, destX, destY, &landingY, moveFlags)) {
            destY = landingY;
        }
    }

    if (object->GetMoveMode() != MOVE_GROUNDED) {
        destY = ResolveFloorCollision(object, destX, destY, moveFlags);
    }

    if (moveFlags & IDX(MOVE_REQUEST_PROBE_TOP)) {
        i32 climbX;
        if (FindClimbAbove(object, destX, destY, &climbX, moveFlags)) {
            if (moveFlags & IDX(MOVE_REQUEST_CENTER_ON_CLIMB)) {
                destX = climbX;
            }
            object->SetMoveMode(MOVE_CLIMBING);
        }
    }

    if (object->GetMoveMode() == MOVE_GROUNDED && destX != requestedX) {
        if (result & IDX(MOVE_RESULT_AXIS_BLOCKED)) {
            result &=
                ~IDX(MOVE_RESULT_AXIS_BLOCKED | MOVE_RESULT_TILE_RIGHT | MOVE_RESULT_TILE_LEFT);
            if (destX > object->GetScreenX()) {
                result |= ResolveRightCollision(object, destX, destY, &destX, moveFlags);
            } else if (destX < object->GetScreenX()) {
                result |= ResolveLeftCollision(object, destX, destY, &destX, moveFlags);
            }
        }
    }

    object->SetScreenX(destX);
    object->SetScreenY(destY);
    return result;
}

RVA(0x0015e4b0, 0xf7)
i32 CWorldMgr::MoveRising(CDynamic* object, i32 destX, i32 destY, i32 moveFlags) {
    i32 result = 0;

    if (destX > object->GetScreenX()) {
        result = ResolveRightCollision(object, destX, destY, &destX, moveFlags);
    } else if (destX < object->GetScreenX()) {
        result = ResolveLeftCollision(object, destX, destY, &destX, moveFlags);
    }

    destY = ResolveCeilingCollision(object, destX, destY, moveFlags);

    if (moveFlags & IDX(MOVE_REQUEST_PROBE_TOP)) {
        i32 climbX;
        if (FindClimbAbove(object, destX, destY, &climbX, moveFlags)) {
            if (moveFlags & IDX(MOVE_REQUEST_CENTER_ON_CLIMB)) {
                destX = climbX;
            }
            object->SetMoveMode(MOVE_CLIMBING);
        }
    }

    object->SetScreenX(destX);
    object->SetScreenY(destY);
    return result;
}

RVA(0x0015e5b0, 0x162)
i32 CWorldMgr::MoveClimbing(CDynamic* object, i32 destX, i32 destY, i32 moveFlags) {
    i32 result = 0;

    if (object->GetScreenY() < destY) {
        destY = ClimbDown(object, destX, destY, moveFlags);
    } else {
        destY = ClimbUp(object, destX, destY, moveFlags);
    }

    if (destX > object->GetScreenX()) {
        result = ResolveRightCollision(object, destX, destY, &destX, moveFlags);
    } else if (destX < object->GetScreenX()) {
        result = ResolveLeftCollision(object, destX, destY, &destX, moveFlags);
    }

    object->SetScreenX(destX);
    object->SetScreenY(destY);
    return result;
}

RVA(0x0015e720, 0x14c)
i32 CWorldMgr::ResolveRightCollision(
    CDynamic* object,
    i32 destX,
    i32 destY,
    i32* outX,
    i32 moveFlags
) {
    RECT bounds;
    object->MoveRectAt(destX, destY, bounds);
    i32 x = bounds.right;
    i32 bottom = bounds.bottom;
    i32 result = 0;

    for (i32 y = bounds.top; y <= bottom;) {
        if (GetTileAttribute(x, y) == TILEKIND_SOLID) {
            result |= IDX(MOVE_RESULT_AXIS_BLOCKED | MOVE_RESULT_TILE_RIGHT);
            *outX = object->GetScreenX();
            return result;
        }
        if (y == bottom) {
            y++;
        } else {
            y += object->m_moveResY;
            y = min(bottom, y);
        }
    }

    *outX = destX;
    return result;
}

RVA(0x0015e870, 0x14c)
i32 CWorldMgr::ResolveLeftCollision(
    CDynamic* object,
    i32 destX,
    i32 destY,
    i32* outX,
    i32 moveFlags
) {
    RECT bounds;
    object->MoveRectAt(destX, destY, bounds);
    i32 x = bounds.left;
    i32 bottom = bounds.bottom;
    i32 result = 0;

    for (i32 y = bounds.top; y <= bottom;) {
        if (GetTileAttribute(x, y) == TILEKIND_SOLID) {
            result |= IDX(MOVE_RESULT_AXIS_BLOCKED | MOVE_RESULT_TILE_LEFT);
            *outX = object->GetScreenX();
            return result;
        }
        if (y == bottom) {
            y++;
        } else {
            y += object->m_moveResY;
            y = min(bottom, y);
        }
    }

    *outX = destX;
    return result;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0015e9c0, 0x139)
i32 CWorldMgr::StopAtCeiling(CDynamic* object, i32 destX, i32 destY, i32 moveFlags) {
    RECT bounds;
    object->MoveRectAt(destX, destY, bounds);
    i32 right = bounds.right;
    i32 top = bounds.top;
    for (i32 x = bounds.left; x <= right;) {
        if (GetTileAttribute(x, top) == TILEKIND_SOLID) {
            return object->GetScreenY();
        }
        if (x == right) {
            x++;
        } else {
            // Retail bug: x is not held at the right edge as y is in ResolveRightCollision, so the
            // last pixels of the object are never tested.
            x += object->m_moveResX;
        }
    }
    return destY;
}

RVA(0x0015eb00, 0x2d2)
i32 CWorldMgr::CheckFooting(CDynamic* object, i32 destX, i32 destY, i32 moveFlags) {
    RECT bounds;
    object->MoveRectAt(destX, destY, bounds);
    i32 right = bounds.right;
    i32 y = bounds.bottom + 1;

    for (i32 x = bounds.left; x <= right;) {
        TileCollisionKind kind = GetTileAttribute(x, y);
        if (kind == TILEKIND_SOLID || kind == TILEKIND_GROUND) {
            if (GetTileAttribute(x, y - 1) != TILEKIND_SOLID
                && GetTileAttribute(x, y - 1) != TILEKIND_GROUND) {
                return destY;
            }
        } else if (object->GetMoveMode() != MOVE_CLIMBING && kind == TILEKIND_CLIMB) {
            if (GetTileAttribute(x, y) == TILEKIND_CLIMB
                && GetTileAttribute(x, y - 1) != TILEKIND_CLIMB) {
                return destY;
            }
        }
        if (x == right) {
            x++;
        } else {
            // Retail bug: x is not held at the right edge, so an object that has only its last
            // pixels on a ledge falls off it.
            x += object->m_moveResX;
        }
    }

    object->SetMoveMode(MOVE_FALLING);
    return destY;
}

RVA(0x0015ede0, 0x2a7)
i32 CWorldMgr::ResolveFloorCollision(CDynamic* object, i32 destX, i32 destY, i32 moveFlags) {
    RECT bounds;
    object->MoveRectAt(destX, destY, bounds);
    i32 left = bounds.left;
    i32 right = bounds.right;
    i32 y = bounds.bottom + 1;

    if (GetTileAttribute(destX, y) == TILEKIND_DEATH) {
        object->AddFlags(IDX(WWD_GAME_OBJECT_FLAG_TOUCHED_DEATH_TILE));
    }
    i32 deltaY = destY - object->GetScreenY();

    for (i32 x = left; x <= right;) {
        TileCollisionKind kind = GetTileAttribute(x, y);
        if (kind == TILEKIND_SOLID || kind == TILEKIND_GROUND) {
            i32 floorY;
            if (FindFloor(object, x, y, &floorY)) {
                object->SetMoveMode(MOVE_GROUNDED);
                return floorY;
            }
        } else if (object->GetMoveMode() != MOVE_CLIMBING && kind == TILEKIND_CLIMB) {
            i32 climbTop;
            if (FindClimbTop(x, y, y - deltaY, &climbTop)) {
                object->SetMoveMode(MOVE_GROUNDED);
                return climbTop - object->m_moveRect.bottom - 1;
            }
        }
        if (x == right) {
            x++;
        } else {
            // Retail bug: x is not held at the right edge, so the last pixels of the object are
            // never tested.
            x += object->m_moveResX;
        }
    }

    return destY;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0015f090, 0x127)
b32 CWorldMgr::FindFloor(CDynamic* object, i32 x, i32 y, i32* floorY) {
    i32 limit = object->GetScreenY() + object->m_moveRect.bottom;
    for (i32 row = y; row >= limit; row--) {
        TileCollisionKind kind = GetTileAttribute(x, row);
        if (kind != TILEKIND_SOLID && kind != TILEKIND_GROUND) {
            *floorY = row - object->m_moveRect.bottom;
            return true;
        }
    }
    return false;
}

RVA(0x0015f1c0, 0x171)
i32 CWorldMgr::ResolveCeilingCollision(CDynamic* object, i32 destX, i32 destY, i32 moveFlags) {
    RECT bounds;
    object->MoveRectAt(destX, destY, bounds);
    i32 left = bounds.left;
    i32 right = bounds.right;
    i32 y = bounds.top - 1;

    for (i32 x = left; x <= right;) {
        if (GetTileAttribute(x, y) == TILEKIND_SOLID) {
            i32 ceilingY;
            // Retail bug: the search goes up at the left edge and not at x, where the solid tile
            // was found. ResolveFloorCollision hands over x.
            if (FindCeiling(object, left, y, &ceilingY)) {
                object->SetMoveMode(MOVE_FALLING);
                return ceilingY;
            }
        }
        if (x == right) {
            x++;
        } else {
            // Retail bug: x is not held at the right edge, so the last pixels of the object are
            // never tested.
            x += object->m_moveResX;
        }
    }

    return destY;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0015f340, 0x124)
b32 CWorldMgr::FindCeiling(CDynamic* object, i32 x, i32 y, i32* ceilingY) {
    i32 limit = object->GetScreenY() + object->m_moveRect.top - 1;
    for (i32 row = y; row <= limit; row++) {
        TileCollisionKind kind = GetTileAttribute(x, row);
        if (kind != TILEKIND_SOLID) {
            *ceilingY = row - object->m_moveRect.top;
            return true;
        }
    }
    return false;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0015f470, 0x193)
b32 CWorldMgr::IsTouchingClimb(CDynamic* object, i32 x, i32 y) {
    i32 below = object->m_moveRect.bottom + y + 1;
    i32 above = object->m_moveRect.top + y - 1;
    if (GetTileAttribute(x, above) == TILEKIND_CLIMB) {
        return true;
    }
    if (GetTileAttribute(x, below) == TILEKIND_CLIMB) {
        return true;
    }
    return false;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0015f610, 0x191)
i32 CWorldMgr::ClimbUp(CDynamic* object, i32 destX, i32 destY, i32 moveFlags) {
    destY = ResolveCeilingCollision(object, destX, destY, moveFlags);
    if (!IsTouchingClimb(object, destX, destY)) {
        i32 below = object->m_moveRect.bottom + destY + 1;
        i32 climbTop;
        if (FindClimbTop(destX, below - destY + object->GetScreenY(), below, &climbTop)) {
            if (climbTop > destY) {
                destY = climbTop - object->m_moveRect.bottom - 1;
                object->SetMoveMode(MOVE_GROUNDED);
            }
        }
    }
    return destY;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0015f7b0, 0x11f)
i32 CWorldMgr::ClimbDown(CDynamic* object, i32 destX, i32 destY, i32 moveFlags) {
    destY = ResolveFloorCollision(object, destX, destY, moveFlags);
    if (object->GetMoveMode() == MOVE_GROUNDED) {
        return destY;
    }
    if (!IsTouchingClimb(object, destX, destY)) {
        object->SetMoveMode(MOVE_FALLING);
    }
    return destY;
}

RVA(0x0015f8d0, 0x113)
b32 CWorldMgr::FindClimbTop(i32 x, i32 endY, i32 startY, i32* topY) {
    if (endY <= startY) {
        return false;
    }
    for (i32 y = endY - 1; y >= startY; y--) {
        if (GetTileAttribute(x, y) != TILEKIND_CLIMB) {
            *topY = y + 1;
            return true;
        }
    }
    return false;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0015f9f0, 0x11a)
b32 CWorldMgr::FindClimbBelow(CDynamic* object, i32 x, i32 y, i32* climbX, i32 moveFlags) {
    i32 below = object->m_moveRect.bottom + y + 1;
    if (GetTileAttribute(x, below + 1) != TILEKIND_CLIMB) {
        return false;
    }
    if (moveFlags & IDX(MOVE_REQUEST_CENTER_ON_CLIMB)) {
        i32 left = x;
        i32 right = x;
        *climbX = x;
        if (GetTileSpan(x, below + 1, &left, &right)) {
            *climbX = (left + right) / 2;
        }
    }
    return true;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0015fb10, 0x119)
b32 CWorldMgr::FindClimbAbove(CDynamic* object, i32 x, i32 y, i32* climbX, i32 moveFlags) {
    i32 probeY = object->m_moveRect.top + y - 1;
    if (GetTileAttribute(x, probeY) != TILEKIND_CLIMB) {
        return false;
    }
    if (moveFlags & IDX(MOVE_REQUEST_CENTER_ON_CLIMB)) {
        i32 left = x;
        i32 right = x;
        *climbX = x;
        if (GetTileSpan(x, probeY, &left, &right)) {
            *climbX = (left + right) / 2;
        }
    }
    return true;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0015fc30, 0x17f)
b32 CWorldMgr::IsClimbTop(i32 x, i32 y) {
    if (GetTileAttribute(x, y) != TILEKIND_CLIMB) {
        return false;
    }
    return GetTileAttribute(x, y - 1) != TILEKIND_CLIMB;
}

RVA(0x0015fdb0, 0x8a)
b32 CWorldMgr::TryLandOnPlatform(
    CDynamic* object,
    i32 destX,
    i32 destY,
    i32* landingY,
    i32 moveFlags
) {
    if ((moveFlags & IDX(MOVE_REQUEST_LAND_ON_PLATFORM)) == 0) {
        return false;
    }

    CDynamicMgr* children = GetWorld()->GetDynamicMgr();
    POSITION pos = children->GetHeadPosition();
    while (pos != NULL) {
        CDynamic* platform = children->GetNextObject(pos);
        if (platform->m_objectType == WWD_OBJECT_TYPE_SPECIAL) {
            if (CanLandOnPlatform(object, platform, destX, destY, landingY, moveFlags) != false) {
                object->SetMoveMode(MOVE_GROUNDED);
                object->m_carrier = platform;
                object->AddFlags(IDX(WWD_GAME_OBJECT_FLAG_ON_CARRIER));
                return true;
            }
        }
    }
    return false;
}

// @early-stop
RVA(0x0015fe40, 0xd4)
b32 CWorldMgr::CanLandOnPlatform(
    CDynamic* object,
    CDynamic* platform,
    i32 destX,
    i32 destY,
    i32* landingY,
    i32 moveFlags
) {
    // Retail bug: a rectangle that is not set has COORD_UNSET on the left and not -1, so it is not
    // recognised, and one that begins at -1 is refused.
    if (platform->m_hitRect.left != -1 && object->m_moveRect.left != -1
        && object->GetScreenY() <= destY) {
        i32 platformLeft = platform->m_hitRect.left + platform->GetScreenX();
        i32 platformRight = platform->m_hitRect.right + platform->GetScreenX();
        i32 platformTop = platform->m_hitRect.top + platform->GetScreenY();
        RECT bounds;
        object->MoveRectAt(destX, destY, bounds);
        i32 left = bounds.left;
        i32 right = bounds.right;
        i32 bottom = bounds.bottom;
        i32 previousBottom = bottom - destY + object->GetScreenY();
        i32 deltaY = platform->m_deltaY;
        if (deltaY > 0) {
            deltaY = 0;
        }
        if (previousBottom <= platformTop - deltaY && right >= platformLeft
            && left <= platformRight) {
            if (previousBottom == bottom) {
                if (bottom == platformTop - 1) {
                    *landingY = platformTop - object->m_moveRect.bottom - 1;
                    return true;
                }
            } else if (bottom >= platformTop - 1) {
                *landingY = platformTop - object->m_moveRect.bottom - 1;
                return true;
            }
        }
    }
    return false;
}

RVA(0x0015ff20, 0xc0)
b32 CWorldMgr::IsOnPlatform(
    CDynamic* object,
    CDynamic* platform,
    i32 destX,
    i32 destY,
    i32 moveFlags
) {
    if (platform == NULL) {
        return false;
    }
    if ((moveFlags & IDX(MOVE_REQUEST_LAND_ON_PLATFORM)) == 0) {
        return false;
    }
    if (platform->m_objectType != WWD_OBJECT_TYPE_SPECIAL) {
        return false;
    }
    // Retail bug: here and below a rectangle that is not set has COORD_UNSET on the left and not
    // -1.
    if (platform->m_hitRect.left == -1) {
        return false;
    }
    if (object->m_moveRect.left == -1) {
        return false;
    }

    i32 platformLeft = platform->m_hitRect.left + platform->GetScreenX();
    i32 platformRight = platform->m_hitRect.right + platform->GetScreenX();
    i32 platformTop = platform->m_hitRect.top + platform->GetScreenY();
    i32 right = object->m_moveRect.right + destX;
    i32 left = object->m_moveRect.left + destX;
    i32 bottom = object->m_moveRect.bottom + destY;
    if (right < platformLeft) {
        return false;
    }
    if (left > platformRight) {
        return false;
    }
    return bottom == platformTop - 1;
}

RVA(0x0015ffe0, 0x99)
b32 CWorldMgr::GetTileSpan(i32 x, i32 y, i32* left, i32* right) {
    CLAMP_PIXEL_TO_PLANE(x, y, m_mainPlane);
    CPlane* plane = m_mainPlane;
    i32 tileX = x >> plane->m_shiftX;
    i32 tileY = y >> plane->m_shiftY;
    i32 tileLeft = tileX << plane->m_shiftX;
    i32 tile = plane->GetValue(tileX, tileY);
    if (tile == WWD_TILE_FILLED || tile == s_tileInvisible) {
        return false;
    }
    CTileImageSet* image = TileImageAt(tile);
    *left = tileLeft;
    *right = tileLeft + image->m_width - 1;
    return true;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00160080, 0x187)
b32 CWorldMgr::IsOnGround(CDynamic* object, i32 deltaX) {
    i32 y = object->GetScreenY() + object->m_moveRect.bottom + 1;
    return GetTileAttribute(object->GetScreenX() + deltaX, y) == TILEKIND_SOLID
           || GetTileAttribute(object->GetScreenX() + deltaX, y) == TILEKIND_GROUND;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00160210, 0x234)
b32 CWorldMgr::IsOnFloor(CDynamic* object, i32 deltaX) {
    i32 y = object->GetScreenY() + object->m_moveRect.bottom + 1;
    return GetTileAttribute(object->GetScreenX() + deltaX, y) == TILEKIND_SOLID
           || GetTileAttribute(object->GetScreenX() + deltaX, y) == TILEKIND_GROUND
           || GetTileAttribute(object->GetScreenX() + deltaX, y) == TILEKIND_CLIMB;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00160450, 0xd6)
b32 CWorldMgr::IsSolidAbove(CDynamic* object, i32 deltaY) {
    return GetTileAttribute(
               object->GetScreenX(),
               object->GetScreenY() + object->m_moveRect.top + deltaY
           )
           == TILEKIND_SOLID;
}

RVA(0x00160530, 0x125)
b32 CWorldMgr::IsValidWwd(const char* path, WwdHeader* header) {
    if (path == NULL) {
        return false;
    }
    if (header == NULL) {
        return false;
    }

    CFile file;
    if (!file.Open(path, CFile::modeRead)) {
        return false;
    }
    if (file.Read(header, sizeof(*header)) != sizeof(*header)) {
        return false;
    }
    if (header->m_headerSize > sizeof(*header)) {
        return false;
    }
    return true;
}

RVA(0x00160660, 0x12b)
b32 CWorldMgr::ReadWwdHeaderName(const char* path, char* name) {
    WwdHeader header;
    if (path == NULL) {
        return false;
    }
    if (name == NULL) {
        return false;
    }

    CFile file;
    if (!file.Open(path, CFile::modeRead)) {
        return false;
    }
    if (file.Read(&header, sizeof(header)) != sizeof(header)) {
        return false;
    }
    if (header.m_headerSize > sizeof(header)) {
        return false;
    }

    strcpy(name, header.m_name);
    return true;
}

RVA(0x00160790, 0xd2)
Bytef* CWorldMgr::InflateMainBlock(WwdHeader* src, Bytef* dest, u32 destLen) {
    if (src == NULL) {
        return NULL;
    }
    if (dest == NULL) {
        return NULL;
    }
    if (src->m_headerSize > sizeof(*src)) {
        return NULL;
    }
    if (!(src->m_flags & IDX(WWD_FLAG_COMPRESS))) {
        return NULL;
    }
    if (src->m_mainBlockLength == 0) {
        return NULL;
    }
    if (src->m_mainBlockLength > destLen + src->m_headerSize) {
        return NULL;
    }

    Bytef* result = dest;
    memcpy(dest, src, src->m_headerSize);
    dest += src->m_headerSize;
    destLen -= src->m_headerSize;
    // Not recovered text: retail shows that a test ended the block here, not which one.
    if (destLen < src->m_mainBlockLength) {
        TRACE("the buffer is too small for the main block\n");
    }

    // Byte-forced view of packed WWD storage.
    const Bytef* compressed = reinterpret_cast<const Bytef*>(src) + src->m_headerSize;
    uLongf outLen = destLen;
    if (uncompress(dest, &outLen, compressed, src->m_mainBlockLength) != Z_OK) {
        return NULL;
    }
    return outLen == src->m_mainBlockLength ? result : NULL;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00160870, 0x43)
u32 CWorldMgr::DeflateMainBlock(const Bytef* src, u32 srcLen, Bytef* dest, u32 destLen) {
    if (src == NULL) {
        return 0;
    }
    if (dest == NULL) {
        return 0;
    }
    uLongf outLen = destLen;
    if (compress(dest, &outLen, src, srcLen) != Z_OK) {
        return 0;
    }
    return outLen;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x001608c0, 0xc0)
TileCollisionKind CWorldMgr::GetTileAtFeet(CDynamic* object, i32 deltaX) {
    return GetTileAttribute(
        object->GetScreenX() + deltaX,
        object->m_moveRect.bottom + object->GetScreenY()
    );
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00160980, 0xc0)
TileCollisionKind CWorldMgr::GetTileAtHead(CDynamic* object, i32 deltaX) {
    return GetTileAttribute(
        object->GetScreenX() + deltaX,
        object->m_moveRect.top + object->GetScreenY()
    );
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00160a40, 0x201)
b32 CWorldMgr::DropToFloor(CDynamic* object, i32 unused) {
    if (!object->HasMoveRect()) {
        return false;
    }
    if (m_mainPlane == NULL) {
        return false;
    }

    i32 x = object->GetScreenX();
    i32 y = object->m_moveRect.bottom + object->GetScreenY();
    TileCollisionKind kind = GetTileAttribute(x, y);

    i32 startY = y;
    i32 planeHeight = m_mainPlane->GetPlanePixelHeight();
    while (kind != TILEKIND_SOLID && kind != TILEKIND_GROUND && kind != TILEKIND_CLIMB) {
        y++;
        if (y >= planeHeight) {
            return false;
        }
        kind = GetTileAttribute(x, y);
    }

    object->SetScreenY(object->GetScreenY() + y - startY - 1);
    return true;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00160c50, 0x289)
b32 CWorldMgr::IsRowClear(i32 startX, i32 y, i32 endX, i32 step) {
    i32 x = startX;
    if (endX > startX) {
        for (; x <= endX; x += step) {
            if (GetTileAttribute(x, y) == TILEKIND_SOLID) {
                return false;
            }
        }
    } else {
        for (; x >= endX; x -= step) {
            if (GetTileAttribute(x, y) == TILEKIND_SOLID) {
                return false;
            }
        }
    }
    return GetTileAttribute(endX, y) != TILEKIND_SOLID;
}

RVA(0x00160ee0, 0xd)
void CWorldMgr::UpdateActiveRegionSizes() {
    if (m_mainPlane != NULL) {
        m_mainPlane->UpdateActiveRegionSizes();
    }
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00160ef0, 0x42)
b32 CWorldMgr::ValidateAllPlanes(char* errorText) {
    b32 valid = true;
    if (errorText != NULL) {
        *errorText = '\0';
    }
    for (i32 i = 0; i < m_planes.GetSize(); i++) {
        if (!static_cast<CPlane*>(m_planes[i])->ValidateTiles(errorText)) {
            valid = false;
        }
    }
    return valid;
}

RVA(0x00160f40, 0x23)
void CWorldMgr::ResolveFillColors() {
    for (i32 i = 0; i < m_planes.GetSize(); i++) {
        static_cast<CPlane*>(m_planes[i])->ResolveFillColor();
    }
}

RVA(0x00160f70, 0x120)
b32 CWorldMgr::Archive(CArchiver* ar, i32 mode, u32 typeId, long payload) {
    if (ar == NULL) {
        return false;
    }

    switch (mode) {
        case SERIAL_PRESAVE:
            if (!CanSave(ar)) {
                return false;
            }
            break;
        case SERIAL_SAVE:
            if (!Save(ar)) {
                return false;
            }
            break;
        case SERIAL_LOAD:
            if (!Load(ar)) {
                return false;
            }
            break;
        case SERIAL_POSTLOAD:
            if (!CanLoad(ar)) {
                return false;
            }
            break;
    }

    if (m_mainPlane == NULL) {
        return false;
    }
    return m_mainPlane->Archive(ar, mode, typeId, payload) != false;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00161090, 0xe)
b32 CWorldMgr::CanSave(CArchiver* ar) {
    return ar != NULL;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x001610a0, 0x70)
b32 CWorldMgr::Save(CArchiver* ar) {
    if (ar == NULL) {
        return false;
    }

    char name[SERIAL_NAME_LEN];
    memset(name, 0, sizeof(name));
    strcpy(name, m_levelName);
    ar->Write(name, sizeof(name));
    return true;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00161110, 0x64)
b32 CWorldMgr::Load(CArchiver* ar) {
    if (ar == NULL) {
        return false;
    }

    char name[SERIAL_NAME_LEN];
    ar->Read(name, sizeof(name));
    strcpy(m_levelName, name);
    return true;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00161180, 0xe)
b32 CWorldMgr::CanLoad(CArchiver* ar) {
    return ar != NULL;
}

RVA_COMPGEN(0x001611c0, 0x1e, ??_GCWorldMgr@@UAEPAXI@Z)

RVA_COMPGEN(0x00161350, 0x1e, ??_GCUniformTileImageSet@@UAEPAXI@Z)
RVA_COMPGEN(0x00161370, 0x7, ??1CUniformTileImageSet@@UAE@XZ)
RVA_COMPGEN(0x00161440, 0x1e, ??_GCRectTileImageSet@@UAEPAXI@Z)
RVA_COMPGEN(0x00161460, 0x7, ??1CRectTileImageSet@@UAE@XZ)
RVA_COMPGEN(0x001614e0, 0x1e, ??_GCPixelTileImageSet@@UAEPAXI@Z)
RVA_COMPGEN(0x00161560, 0x7, ??1CTileImageSet@@UAE@XZ)
