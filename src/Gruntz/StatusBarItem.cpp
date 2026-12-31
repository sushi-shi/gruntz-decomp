#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/StatusBarItem.h>

#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Io/FileMem.h>

RVA(0x0010bfa0, 0x1)
void CStatusBarItem::Reset() {}

RVA(0x0010bfc0, 0xe8)
i32 CStatusBarItem::SerializeFields(
    CFileMemBase* ar,
    SerialMode mode,
    LogicTypeId typeId,
    i32 payload
) {
    if (ar == NULL) {
        return 0;
    }
    CGameWorld* mgr = g_gameReg->World();
    if (mgr == NULL) {
        return 0;
    }
    switch (mode) {
        case SERIAL_LOAD:
            ar->Read(&m_enabled, sizeof(m_enabled));
            ar->Read(&m_kind, sizeof(m_kind));
            ar->Read(&m_cmd, sizeof(m_cmd));
            ar->Read(&m_tab, sizeof(m_tab));
            ar->Read(&m_rect, sizeof(m_rect));
            ar->Read(&m_redrawFrames, sizeof(m_redrawFrames));
            break;
        case SERIAL_SAVE:
            ar->Write(&m_enabled, sizeof(m_enabled));
            ar->Write(&m_kind, sizeof(m_kind));
            ar->Write(&m_cmd, sizeof(m_cmd));
            ar->Write(&m_tab, sizeof(m_tab));
            ar->Write(&m_rect, sizeof(m_rect));
            ar->Write(&m_redrawFrames, sizeof(m_redrawFrames));
            break;
    }
    return 1;
}
