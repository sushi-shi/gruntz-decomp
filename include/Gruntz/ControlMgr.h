#ifndef GRUNTZ_CONTROLMGR_H
#define GRUNTZ_CONTROLMGR_H

#include <rva.h>

#include <Enums.h>
#include <Gruntz/InputDeviceGroup.h>
#include <Ints.h>

#include <stddef.h>

GZ_ENUM_FORWARD(InputDeviceSel);

GZ_ENUM_FLAGS_BEGIN(InputDirectionBits, u8)
    INPUT_DIRECTION_LEFT = 0x1,
    INPUT_DIRECTION_RIGHT = 0x2,
    INPUT_DIRECTION_UP = 0x4,
    INPUT_DIRECTION_DOWN = 0x8
GZ_ENUM_FLAGS_END(InputDirectionBits, u8)
GZ_ENUM_FLAGS_OPS(InputDirectionBits)

class CDirectInputMgr;
class CGameDevice;
class CJoystickDevice;
class CKeyboardDevice;
class CMouseDevice;

class CControlMgr {
public:
    CControlMgr();
    ~CControlMgr();

    i32 Init(CDirectInputMgr* manager, i32 selection);

    i32 SelectDevices(CDirectInputMgr* manager, InputDeviceSel selection);

    void SetDefaultKeys();

    i32 Update();

    i32 Reset();

    void ClearButtonState() {
        m_pressedButtons = 0;
        m_heldButtons = 0;
        m_heldButtonsSnapshot = 0;
    }

    u32 GetHeldButtons() const {
        return m_heldButtons;
    }

    u8 GetDirectionBits();
    i32 SetDirectionBits(i32 flags);

    CString GetDeviceString(b32 uppercase);
    static b32 FillInputListBox(HWND hDlg, u32 nID, i32 curSel);

    CGameDevice* m_primaryDevice;
    CKeyboardDevice* m_keyboard;
    CJoystickDevice* m_joystick;
    CMouseDevice* m_mouse;
    CInputDeviceGroup* m_deviceGroup;
    InputDeviceSel m_deviceSelection;
    u32 m_heldButtons;
    u32 m_pressedButtons;
    u32 m_heldButtonsSnapshot;
    b32 m_suppressed;
};

inline CControlMgr::CControlMgr() {
    m_primaryDevice = NULL;
    m_keyboard = NULL;
    m_joystick = NULL;
    m_mouse = NULL;
    m_deviceGroup = NULL;
    m_deviceSelection = static_cast<InputDeviceSel>(0);
}

inline CControlMgr::~CControlMgr() {
    m_primaryDevice = NULL;
    m_keyboard = NULL;
    m_joystick = NULL;
    m_deviceGroup = NULL;
    m_deviceSelection = static_cast<InputDeviceSel>(0);
}

extern CControlMgr* g_gameplayInput;

#endif // GRUNTZ_CONTROLMGR_H
