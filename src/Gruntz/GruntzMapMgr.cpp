#include <Gruntz/StdAfx.h>

#include <Gruntz/GruntzMapMgr.h>

#include <DDrawMgr/DDrawWorkerHost.h>
#include <Gruntz/CoordPool.h>
#include <Gruntz/GameLevel.h>
#include <Gruntz/GameLevelInline.h>
#include <Gruntz/ImageSets.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/TileCollisionKind.h>
#include <Io/FileMem.h>
#include <Wap32/CoordUnset.h>

#include <stddef.h>

RVA(0x00082430, 0x161)
b32 CGruntzMapMgr::Archive(CArchiver* ar, i32 mode, u32 typeId, long payload) {
    if (ar == NULL) {
        return false;
    }
    switch (mode) {
        case SERIAL_LOAD: {
            ar->Read(&m_reserved90, sizeof(m_reserved90));
            u32 count;
            ar->Read(&count, sizeof(count));
            RecycleCells();
            m_arr.SetSize(count, -1);
            for (u32 i = 0; i < count; i++) {
                Coord* elem = g_coordPool.Pop();
                ar->Read(elem, sizeof(Coord));
                m_arr.SetAt(i, elem);
            }
            break;
        }
        case SERIAL_SAVE: {
            ar->Write(&m_reserved90, sizeof(m_reserved90));
            u32 count = m_arr.GetSize();
            ar->Write(&count, sizeof(count));
            for (u32 i = 0; i < count; i++) {
                Coord* elem = static_cast<Coord*>(m_arr.GetAt(i));
                if (elem == NULL) {
                    return false;
                }
                ar->Write(elem, sizeof(Coord));
            }
            break;
        }
    }

    return CMapMgr::Archive(ar, mode, typeId, payload) != 0;
}

RVA(0x00082600, 0x73)
TileCollisionKind CGameLevel::LookupTile(i32 x, i32 y) {
    CLAMP_TILE_TO_PLANE(x, y, m_mainPlane);
    return CollisionAtHandle(m_mainPlane->GetTileHandle(x, y), 0, 0);
}
