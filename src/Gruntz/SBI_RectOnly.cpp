#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/SBI_Image.h>
#include <Ints.h>

RVA(0x000e86e0, 0x53)
b32 CSBI_RectOnly::Setup(
    CStatusBarMgr* owner,
    CGameWorld* world,
    SbiCommandId cmd,
    StatusBarTab tab,
    RECT rc,
    const char* key,
    i32 frameIndex
) {
    if (!CStatusBarItem::Setup(owner, world, cmd, tab, rc, key, frameIndex)) {
        return false;
    }
    SetEnabled(true);
    return true;
}

RVA(0x000e8760, 0x1)
void CSBI_RectOnly::Reset() {}

RVA(0x000e8780, 0x8)
b32 CSBI_RectOnly::Refresh(i32) {
    return true;
}
