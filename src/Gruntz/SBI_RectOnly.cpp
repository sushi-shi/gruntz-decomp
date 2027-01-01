#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/SBI_Image.h>
#include <Ints.h>

RVA(0x000e86e0, 0x53)
b32 CSBI_RectOnly::Init(
    CGruntzStatusBar* owner,
    CWap* world,
    i32 cmd,
    i32 tab,
    CRect rc,
    const char* key,
    i32 frameIndex
) {
    if (!CStatusBarItem::Init(owner, world, cmd, tab, rc, key, frameIndex)) {
        return false;
    }
    SetEnabled(true);
    return true;
}

RVA(0x000e8760, 0x1)
void CSBI_RectOnly::Term() {}

RVA(0x000e8780, 0x8)
b32 CSBI_RectOnly::Update(unsigned long) {
    return true;
}
