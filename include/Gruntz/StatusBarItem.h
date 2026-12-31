#ifndef STATUSBARITEM_H
#define STATUSBARITEM_H

#include <rva.h>

#include <Globals.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SbiCommandId.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/StatusBarItemKind.h>
#include <Gruntz/StatusBarTab.h>
#include <Ints.h>
#include <MakeRect.h>

#include <stddef.h>

class CStatusBarMgr;
class CGameWorld;

class CStatusBarItem {
public:
    CStatusBarItem();
    virtual ~CStatusBarItem();

    virtual i32 SerializeFields(CFileMemBase* ar, SerialMode mode, LogicTypeId typeId, i32 payload);

    virtual i32 Setup(
        CStatusBarMgr* owner,
        CGameWorld* host,
        SbiCommandId cmd,
        StatusBarTab tab,
        RECT rc,
        const char* key,
        i32 unusedFrame
    );
    virtual void Reset();

    RVA(0x00100600, 0x8)
    virtual i32 Refresh(i32) {
        return 1;
    }

    RVA(0x00100510, 0x6)
    virtual i32 Render() {
        return 1;
    }

    RVA(0x00100530, 0x5)
    virtual i32 OnClick(i32, i32, i32) {
        return 0;
    }

    RVA(0x00100550, 0x5)
    virtual i32 OnDoubleClick(i32, i32, i32) {
        return 0;
    }

    RVA(0x00100570, 0x5)
    virtual i32 UnusedPointerAction(i32, i32, i32) {
        return 0;
    }

    RVA(0x00100590, 0x5)
    virtual i32 OnPointerDrag(i32, i32, i32) {
        return 0;
    }

    RVA(0x001005b0, 0x8)
    virtual void RequestRedraw() {
        m_redrawFrames = 2;
    }

    SbiCommandId GetCommandId() const {
        return m_cmd;
    }

    StatusBarTab GetTab() const {
        return m_tab;
    }

    StatusBarItemKind GetKind() const {
        return m_kind;
    }

    b32 IsEnabled() const {
        return m_enabled;
    }

    const RECT& GetBounds() const {
        return m_rect;
    }

    void SetBounds(const RECT& rect) {
        m_rect = rect;
    }

    b32 ContainsPoint(i32 x, i32 y) const {
        return ::PtInRect(&m_rect, x, y);
    }

    void SetEnabled(i32 on) {
        m_enabled = on;
    }

    void Initialize(CStatusBarMgr* owner, StatusBarTab tab, CGameWorld* host, b32 enabled = true) {
        m_owner = owner;
        m_tab = tab;
        m_host = host;
        m_redrawFrames = 0;
        SetEnabled(enabled);
    }

    b32 m_enabled;
    StatusBarItemKind m_kind;
    SbiCommandId m_cmd;
    StatusBarTab m_tab;

    RECT m_rect;
    class CGameWorld* m_host;
    i32 m_redrawFrames;
    class CStatusBarMgr* m_owner;
};

RVA(0x001005d0, 0x17)
inline CStatusBarItem::CStatusBarItem() {
    SetEnabled(false);
    m_kind = SBI_KIND_BASE;
    m_host = NULL;
    m_redrawFrames = 0;
}

RVA(0x00100780, 0xb)
inline CStatusBarItem::~CStatusBarItem() {
    Reset();
}

RVA(0x00100660, 0x50)
inline i32 CStatusBarItem::Setup(
    CStatusBarMgr* owner,
    CGameWorld* host,
    SbiCommandId cmd,
    StatusBarTab tab,
    RECT rc,
    const char* key,
    i32 unusedFrame
) {
    if (host == NULL || owner == NULL) {
        return 0;
    }
    m_owner = owner;
    m_host = host;
    m_tab = tab;
    m_rect = rc;
    m_cmd = cmd;
    return 1;
}

#endif // STATUSBARITEM_H
