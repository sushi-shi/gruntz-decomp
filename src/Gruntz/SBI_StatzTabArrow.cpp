#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Enums.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/SBI_ImageSetAni.h>
#include <Ints.h>
#include <Wap/CImage.h>
#include <Wap/ImageSet.h>

GZ_ENUM_CONST_BEGIN(StatzTabArrowFrame)
    STATZ_ARROW_LEFT = 1,
    STATZ_ARROW_RIGHT = 4
GZ_ENUM_CONST_END(StatzTabArrowFrame)

RVA(0x000ea0f0, 0x5c)
void CSBI_StatzTabArrow::SetIn(GZ_ENUM_PARAM(StatusBarDock, i32) position, b32 animate) {
    if (position == STATUSBAR_DOCK_RIGHT) {
        if (!animate) {
            SetRange(STATZ_ARROW_RIGHT, SBI_DEFAULT, 0, false, SBI_DEFAULT);
        } else {
            SetRange(SBI_DEFAULT, SBI_DEFAULT, 1, false, SBI_DEFAULT);
        }
    } else {
        if (!animate) {
            SetRange(STATZ_ARROW_LEFT, SBI_DEFAULT, 0, false, SBI_DEFAULT);
        } else {
            SetRange(SBI_DEFAULT, SBI_DEFAULT, -1, false, SBI_DEFAULT);
        }
    }
}

RVA(0x000ea170, 0x5c)
void CSBI_StatzTabArrow::SetOut(GZ_ENUM_PARAM(StatusBarDock, i32) position, b32 animate) {
    if (position == STATUSBAR_DOCK_RIGHT) {
        if (!animate) {
            SetRange(STATZ_ARROW_LEFT, SBI_DEFAULT, 0, false, SBI_DEFAULT);
        } else {
            SetRange(SBI_DEFAULT, SBI_DEFAULT, -1, false, SBI_DEFAULT);
        }
    } else {
        if (!animate) {
            SetRange(STATZ_ARROW_RIGHT, SBI_DEFAULT, 0, false, SBI_DEFAULT);
        } else {
            SetRange(SBI_DEFAULT, SBI_DEFAULT, 1, false, SBI_DEFAULT);
        }
    }
}
