#ifndef GRUNTZ_SBI_SIDETAB_H
#define GRUNTZ_SBI_SIDETAB_H

#include <rva.h>

#include <DDrawMgr/DDrawSurfaceMgr.h>
#include <Gruntz/CoordNode.h>
#include <Gruntz/HealthGlyph.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SbiConfig.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/StatusBarItem.h>
#include <Gruntz/StatusSampleMode.h>
#include <Image/CImage.h>
#include <Ints.h>

#include <stddef.h>

class CStatusBarMgr;

class CSBI_SideTab : public CStatusBarItem {
public:
    CSBI_SideTab() {
        m_backgroundImage = NULL;
        m_iconImage = NULL;
        m_iconIndex = SMALLICON_NONE;
        m_sampleMode = STATUS_SAMPLE_UNINITIALIZED;
    }
    RVA(0x00105200, 0x55)
    virtual ~CSBI_SideTab() OVERRIDE {
        Reset();
    }

    virtual b32 SerializeFields(CFileMemBase* ar, SerialMode mode, LogicTypeId typeId, i32 payload)
        OVERRIDE;
    virtual void Reset() OVERRIDE;
    virtual b32 Refresh(i32 deltaMs) OVERRIDE;
    virtual b32 Render() OVERRIDE;

    b32 Initialize(
        CStatusBarMgr* owner,
        CGameWorld* world,
        SbiCommandId cmd,
        StatusBarTab tab,
        RECT rc,
        const char* key,
        i32 playerIndex,
        i32 unitIndex,
        StatusSampleMode sampleMode,
        b32 onLeft
    );

    b32 UpdateSampleIcon();

    CImage* m_backgroundImage;
    CImage* m_iconImage;
    i32 m_iconIndex;
    i32 m_playerIndex;
    i32 m_unitIndex;
    StatusSampleMode m_sampleMode;
    Coord m_drawPosition;
    i32 m_iconOffsetX;
    b32 m_onLeft;
    b32 m_hasSample;
};

#endif // GRUNTZ_SBI_SIDETAB_H
