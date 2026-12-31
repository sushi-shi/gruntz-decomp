#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <ButeMgr/ButeMgr.h>
#include <DDrawMgr/DDrawChildGroup.h>
#include <DDrawMgr/DDrawSurfaceMgr.h>
#include <DinMgr2/DirectInputMgr2.h>
#include <Gruntz/Demo.h>
#include <Gruntz/DemoMoverState.h>
#include <Gruntz/GameLevel.h>
#include <Gruntz/Grunt.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntzCommandId.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/InputDeviceGroup.h>
#include <Gruntz/LogicEventDispatch.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/SerialRecords.h>
#include <Gruntz/UserLogic.h>
#include <Ints.h>
#include <Io/FileMem.h>
#include <RezMgr/rezmgr.h>
#include <RezMgr/RezTypeTag.h>

#include <fstream.h>
#include <stdlib.h>
#include <string.h>

GZ_ENUM_CONST_BEGIN(EditTextDialogControl)
    IDC_EDIT_TEXT = 1077
GZ_ENUM_CONST_END(EditTextDialogControl)

DATA(0x0020d008)
CGruntDirectionRecord g_directionClockwiseTable[DIR_COUNT] = {
    {0, 1, DIR_NORTH},
    {0, 2, DIR_NORTHEAST},
    {1, 2, DIR_EAST},
    {0, 0, DIR_NORTHWEST},
    {1, 1, DIR_CENTER},
    {2, 2, DIR_SOUTHEAST},
    {1, 0, DIR_WEST},
    {2, 0, DIR_SOUTHWEST},
    {2, 1, DIR_SOUTH},
};
DATA(0x0020d078)
CGruntDirectionRecord g_directionCounterclockwiseTable[DIR_COUNT] = {
    {1, 0, DIR_WEST},
    {0, 0, DIR_NORTHWEST},
    {0, 1, DIR_NORTH},
    {2, 0, DIR_SOUTHWEST},
    {1, 1, DIR_CENTER},
    {0, 2, DIR_NORTHEAST},
    {2, 1, DIR_SOUTH},
    {2, 2, DIR_SOUTHEAST},
    {1, 2, DIR_EAST},
};

DATA(0x0022c450)
i32 g_attribsLength;
DATA(0x0022c458)
char g_attribsText[0x10000];

DATA(0x0023f790)
char g_dwRectsText[0x4000];
DATA(0x00243790)
i32 g_dwRectsLength;

RVA(0x0003c7f0, 0x18)
bool SameGruntDirection(const GruntDirectionCell* a, const GruntDirectionCell* b) {
    return a->m_direction == b->m_direction;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0003c820, 0x18)
bool DifferentGruntDirection(const GruntDirectionCell* a, const GruntDirectionCell* b) {
    return a->m_direction != b->m_direction;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0003c850, 0x38)
void GruntDirectionCell::RotateClockwise(i32 steps) {
    if (steps > 0) {
        do {
            CGruntDirectionRecord next =
                g_directionClockwiseTable[m_row * GRUNT_DIRECTION_GRID_WIDTH + m_column];
            m_row = next.m_row;
            m_column = next.m_column;
            m_direction = next.m_direction;
        } while (--steps);
    }
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0003c8a0, 0x38)
void GruntDirectionCell::RotateCounterclockwise(i32 steps) {
    if (steps > 0) {
        do {
            CGruntDirectionRecord next =
                g_directionCounterclockwiseTable[m_row * GRUNT_DIRECTION_GRID_WIDTH + m_column];
            m_row = next.m_row;
            m_column = next.m_column;
            m_direction = next.m_direction;
        } while (--steps);
    }
}

RVA(0x0003c8f0, 0x76)
b32 CGruntDirectionRecord::Serialize(
    CFileMemBase* ar,
    SerialMode mode,
    LogicTypeId typeId,
    CGameObject* object
) {
    switch (mode) {
        case SERIAL_SAVE:
            ar->Write(&m_row, sizeof(m_row));
            ar->Write(&m_column, sizeof(m_column));
            ar->Write(&m_direction, sizeof(m_direction));
            break;
        case SERIAL_LOAD:
            ar->Read(&m_row, sizeof(m_row));
            ar->Read(&m_column, sizeof(m_column));
            ar->Read(&m_direction, sizeof(m_direction));
            break;
    }
    return true;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0003c990, 0x1bc)
BOOL CALLBACK EditAttribsDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam) {
    static_cast<void>(lParam);

    switch (msg) {
        case WM_INITDIALOG: {
            ifstream in("attributez.txt", ios::nocreate | ios::binary);
            if (in.fail()) {
                EndDialog(hDlg, 1);
            } else {
                in.read(g_attribsText, sizeof(g_attribsText) - 1);
                g_attribsLength = in.gcount();
                g_attribsText[g_attribsLength] = 0;
                SetDlgItemTextA(hDlg, IDC_EDIT_TEXT, g_attribsText);
                in.close();
            }
            return true;
        }
        case WM_COMMAND:
            switch (wParam) {
                case IDOK: {
                    GetDlgItemTextA(hDlg, IDC_EDIT_TEXT, g_attribsText, sizeof(g_attribsText) - 1);
                    ofstream out("Attributez.txt", ios::binary);
                    g_attribsLength = strlen(g_attribsText);
                    out.write(g_attribsText, g_attribsLength);
                    out.close();
                    g_buteMgr.Parse("Attributez.txt");
                    EndDialog(hDlg, 1);
                    return true;
                }
                case IDCANCEL:
                    EndDialog(hDlg, 0);
                    return true;
            }
            break;
    }
    return false;
}

RVA_COMPGEN(0x0003cbc0, 0x14, ??_Difstream@@QAEXXZ)
RVA_COMPGEN(0x0003cbf0, 0x14, ??_Dofstream@@QAEXXZ)

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0003cdd0, 0x19f)
BOOL CALLBACK EditRectsDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam) {
    static_cast<void>(lParam);
    switch (msg) {
        case WM_INITDIALOG: {
            ifstream in("dwrects.txt", ios::nocreate | ios::binary);
            if (in.fail()) {
                EndDialog(hDlg, 1);
            } else {
                in.read(g_dwRectsText, sizeof(g_dwRectsText));
                g_dwRectsLength = in.gcount();
                g_dwRectsText[g_dwRectsLength] = 0;
                SetDlgItemTextA(hDlg, IDC_EDIT_TEXT, g_dwRectsText);
                in.close();
            }
            return true;
        }
        case WM_COMMAND:
            switch (wParam) {
                case IDOK: {
                    GetDlgItemTextA(hDlg, IDC_EDIT_TEXT, g_dwRectsText, sizeof(g_dwRectsText));
                    ofstream out("dwrects.txt", ios::binary);
                    g_dwRectsLength = strlen(g_dwRectsText);
                    out.write(g_dwRectsText, g_dwRectsLength);
                    out.close();
                    EndDialog(hDlg, 1);
                    return true;
                }
                case IDCANCEL:
                    EndDialog(hDlg, 0);
                    return true;
            }
            break;
    }
    return false;
}
