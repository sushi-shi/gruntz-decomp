#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/ControlMgr.h>

#include <DinMgr2/DirectInputMgr.h>
#include <DinMgr2/InputMgrPtr.h>
#include <Gruntz/InputDeviceSel.h>
#include <MsgParam.h>

#include <stddef.h>
#include <windowsx.h>

RVA(0x000382c0, 0x52)
b32 CControlMgr::Init(CDirectInputMgr* manager, i32 selection) {
    if (manager == NULL) {
        return false;
    }
    ClearButtonState();
    m_suppressed = false;
    if (!SelectDevices(manager, static_cast<InputDeviceSel>(selection))) {
        return false;
    }
    SetDefaultKeys();
    Reset();
    Update();
    return true;
}

RVA(0x00038340, 0x46)
void CControlMgr::SetDefaultKeys() {
    if (m_keyboard) {
        m_keyboard->SetKeyBinding(INPUT_BINDING_BUTTON0, VK_SHIFT);
        m_keyboard->SetKeyBinding(INPUT_BINDING_BUTTON1, VK_RETURN);
        m_keyboard->SetKeyBinding(INPUT_BINDING_BUTTON2, VK_SPACE);
        m_keyboard->SetKeyBinding(INPUT_BINDING_BUTTON4, VK_MENU);
        m_keyboard->SetKeyBinding(INPUT_BINDING_BUTTON5, VK_CONTROL);
    }
}

RVA(0x000383b0, 0x1c0)
b32 CControlMgr::SelectDevices(CDirectInputMgr* manager, InputDeviceSel selection) {
    if (manager == NULL) {
        return false;
    }
    m_keyboard = NULL;
    m_joystick = NULL;
    m_deviceGroup = NULL;
    m_primaryDevice = NULL;
    m_deviceSelection = INPUTDEV_NONE;
    switch (selection) {
        case INPUTDEV_KEYBOARD: {
            CKeyboardDevice* d = manager->GetKeyboard();
            m_keyboard = d;
            m_primaryDevice = d;
            break;
        }
        case INPUTDEV_JOYSTICK1: {
            CJoystickDevice* d = manager->GetJoystick(0);
            m_joystick = d;
            m_primaryDevice = d;
            break;
        }
        case INPUTDEV_JOYSTICK2: {
            CJoystickDevice* d = manager->GetJoystick(1);
            m_joystick = d;
            m_primaryDevice = d;
            break;
        }
        case INPUTDEV_JOYSTICK3: {
            CJoystickDevice* d = manager->GetJoystick(2);
            m_joystick = d;
            m_primaryDevice = d;
            break;
        }
        case INPUTDEV_JOYSTICK4: {
            CJoystickDevice* d = manager->GetJoystick(3);
            m_joystick = d;
            m_primaryDevice = d;
            break;
        }
        case INPUTDEV_KEYBOARD_JOYSTICK1: {
            m_keyboard = manager->GetKeyboard();
            CJoystickDevice* d = manager->GetJoystick(0);
            m_joystick = d;
            m_deviceGroup = manager->CreateDeviceGroup(m_keyboard, d, NULL, NULL, NULL, NULL, 0);
            break;
        }
        case INPUTDEV_KEYBOARD_JOYSTICK1_MOUSE: {
            m_keyboard = manager->GetKeyboard();
            CJoystickDevice* d = manager->GetJoystick(0);
            m_joystick = d;
            m_mouse = manager->GetMouse();
            m_deviceGroup = manager->CreateDeviceGroup(m_keyboard, d, m_mouse, NULL, NULL, NULL, 0);
            break;
        }
        case INPUTDEV_KEYBOARD_MOUSE:
            m_keyboard = manager->GetKeyboard();
            m_mouse = manager->GetMouse();
            m_deviceGroup =
                manager->CreateDeviceGroup(m_keyboard, m_mouse, NULL, NULL, NULL, NULL, 0);
            break;
        case INPUTDEV_NONE:
            m_keyboard = NULL;
            m_joystick = NULL;
            m_deviceGroup = NULL;
            m_mouse = NULL;
            m_primaryDevice = NULL;
            break;
    }
    m_deviceSelection = selection;
    return true;
}

RVA(0x000385e0, 0x9f)
b32 CControlMgr::Update() {
    if (m_primaryDevice != NULL) {
        m_heldButtons = m_primaryDevice->GetHeldButtons();
        m_pressedButtons = m_primaryDevice->GetPressedButtons();
    } else if (m_deviceGroup != NULL) {
        m_heldButtons = m_keyboard->GetHeldButtons();
        m_pressedButtons = m_keyboard->GetPressedButtons();
        CJoystickDevice* joy = m_joystick;
        if (joy) {
            m_heldButtons |= joy->GetHeldButtons();
            m_pressedButtons |= joy->GetPressedButtons();
        }
        CMouseDevice* mouse = m_mouse;
        if (mouse) {
            m_heldButtons |= mouse->GetHeldButtons();
            m_pressedButtons |= mouse->GetPressedButtons();
        }
    }
    b32 suppress = m_suppressed;
    if (suppress != false) {
        m_heldButtons = 0;
        m_pressedButtons = 0;
    }
    m_heldButtonsSnapshot = m_heldButtons;
    return true;
}

RVA(0x000386b0, 0x5d)
b32 CControlMgr::Reset() {
    CGameDevice* d = m_primaryDevice;
    if (d) {
        d->ResetState();
    } else {
        CInputDeviceGroup* group = m_deviceGroup;
        if (group && group->GetCount() > 0) {
            CGameDevice** p = group->GetData();
            i32 i = 0;
            do {
                (*p)->ResetState();
                ++i;
                ++p;
            } while (i < group->GetCount());
        }
    }
    ClearButtonState();
    return true;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00038730, 0x2e)
u8 CControlMgr::GetDirectionBits() {
    u32 k = m_heldButtons;
    u8 r = 0;
    if (k & IDX(INPUT_LEFT)) {
        r = IDX(INPUT_DIRECTION_LEFT);
    }
    if (k & IDX(INPUT_RIGHT)) {
        r |= IDX(INPUT_DIRECTION_RIGHT);
    }
    if (k & IDX(INPUT_UP)) {
        r |= IDX(INPUT_DIRECTION_UP);
    }
    if (k & IDX(INPUT_DOWN)) {
        r |= IDX(INPUT_DIRECTION_DOWN);
    }
    return r;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00038770, 0x40)
b32 CControlMgr::SetDirectionBits(i32 flags) {
    m_heldButtons = 0;
    m_pressedButtons = 0;
    if (flags & IDX(INPUT_DIRECTION_LEFT)) {
        m_heldButtons = IDX(INPUT_LEFT);
    }
    if (flags & IDX(INPUT_DIRECTION_RIGHT)) {
        m_heldButtons |= IDX(INPUT_RIGHT);
    }
    if (flags & IDX(INPUT_DIRECTION_UP)) {
        m_heldButtons |= IDX(INPUT_UP);
    }
    if (flags & IDX(INPUT_DIRECTION_DOWN)) {
        m_heldButtons |= IDX(INPUT_DOWN);
    }
    return true;
}

RVA(0x000387c0, 0xd4)
CString CControlMgr::GetDeviceString(b32 uppercase) {
    CString name("None");
    switch (m_deviceSelection) {
        case INPUTDEV_KEYBOARD:
            name = "Keyboard";
            break;
        case INPUTDEV_JOYSTICK1:
            name = "Joystick 1";
            break;
        case INPUTDEV_JOYSTICK2:
            name = "Joystick 2";
            break;
        case INPUTDEV_JOYSTICK3:
            name = "Joystick 3";
            break;
        case INPUTDEV_JOYSTICK4:
            name = "Joystick 4";
            break;
    }
    if (uppercase) {
        name.MakeUpper();
    }
    return name;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x000388e0, 0x112)
b32 CControlMgr::FillInputListBox(HWND hDlg, u32 nID, i32 curSel) {
    if (!hDlg) {
        return false;
    }
    HWND ctrl = GetDlgItem(hDlg, nID);
    if (!ctrl) {
        return false;
    }
    ComboBox_ResetContent(ctrl);
    MsgParam item;
    item.m_str = "None";
    ComboBox_AddString(ctrl, item.m_lparam);
    item.m_str = "Keyboard";
    ComboBox_AddString(ctrl, item.m_lparam);
    i32 i = 0;
    while (i < g_inputMgr->m_joysticks.GetSize()) {
        CString s;
        i++;
        s.Format("Joystick %i", i);
        ComboBox_AddString(ctrl, (item.m_str = static_cast<LPCTSTR>(s), item.m_lparam));
    }
    if (curSel >= 0) {
        ComboBox_SetCurSel(ctrl, curSel);
    }
    return true;
}
