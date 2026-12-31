#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/SBI_ImageSetAni.h>
#include <Gruntz/SbiConfig.h>
#include <Ints.h>

RVA(0x000ea0f0, 0x5c)
void CSBI_StatzTabArrow::SetUnsampledDirection(StatusBarDock position, b32 animate) {
    if (position == STATUSBAR_DOCK_RIGHT) {
        if (animate == false) {
            SetRange(4, -1, 0, 0, -1);
        } else {
            SetRange(-1, -1, 1, 0, -1);
        }
    } else {
        if (animate == false) {
            SetRange(1, -1, 0, 0, -1);
        } else {
            SetRange(-1, -1, -1, 0, -1);
        }
    }
}

RVA(0x000ea170, 0x5c)
void CSBI_StatzTabArrow::SetSampledDirection(StatusBarDock position, b32 animate) {
    if (position == STATUSBAR_DOCK_RIGHT) {
        if (animate == false) {
            SetRange(1, -1, 0, 0, -1);
        } else {
            SetRange(-1, -1, -1, 0, -1);
        }
    } else {
        if (animate == false) {
            SetRange(4, -1, 0, 0, -1);
        } else {
            SetRange(-1, -1, 1, 0, -1);
        }
    }
}
