#include <StdAfx.h>

#include <rva.h>

#include <DinMgr2/DinInputConstants.h>
#include <DinMgr2/DirectInputMgr2.h>
#include <SafeDelete.h>

#include <string.h>

RVA(0x00134630, 0x98)
i32 CJoystickDevice::CreateDevice(IDirectInputA* di, const GUID* guid, HWND owner, u32 flags) {
    if (di == NULL) {
        return 0;
    }
    if (owner == NULL) {
        return 0;
    }
    if (CGameDevice::Create(di, guid, owner) == 0) {
        return 0;
    }
    m_createFlags = flags;
    if (SetDataFormat(&c_dfDIJoystick2) == 0) {
        return 0;
    }
    u8* state = new u8[sizeof(DIJOYSTATE2)];
    if (state == NULL) {
        return 0;
    }
    m_stateBuffer = state;
    m_stateBufferSize = sizeof(DIJOYSTATE2);
    if (SetCooperativeLevel(DISCL_NONEXCLUSIVE | DISCL_FOREGROUND) == 0) {
        return 0;
    }
    return ConfigureAxes() != 0;
}
RVA(0x001346d0, 0x33)
void CJoystickDevice::ReleaseDevices() {
    if (m_stateBuffer) {
        delete[] static_cast<u8*>(m_stateBuffer);
        m_stateBuffer = NULL;
        m_stateBufferSize = 0;
    }
    CGameDevice::ReleaseDevices();
}

RVA(0x00134710, 0xb2)
i32 CJoystickDevice::ConfigureAxes() {
    if (m_device2 == NULL) {
        return 0;
    }
    DIPROPRANGE range;
    range.diph.dwSize = sizeof(range);
    range.diph.dwHeaderSize = sizeof(range.diph);
    range.diph.dwObj = DIJOFS_X;
    range.diph.dwHow = DIPH_BYOFFSET;
    range.lMin = JOYSTICK_AXIS_MIN;
    range.lMax = JOYSTICK_AXIS_MAX;
    if (SetProperty(DIPROP_RANGE, &range.diph) == 0) {
        return 0;
    }
    range.diph.dwObj = DIJOFS_Y;
    if (SetProperty(DIPROP_RANGE, &range.diph) == 0) {
        return 0;
    }
    if (SetPropertyDword(DIPROP_DEADZONE, DIJOFS_X, DIPH_BYOFFSET, JOYSTICK_DEADZONE_50_PERCENT)
        == 0) {
        return 0;
    }
    return SetPropertyDword(DIPROP_DEADZONE, DIJOFS_Y, DIPH_BYOFFSET, JOYSTICK_DEADZONE_50_PERCENT)
           != 0;
}

RVA(0x001347d0, 0x40a)
i32 CJoystickDevice::Poll() {
    m_pressedButtons = 0;
    m_heldButtons = 0;
    if (PollDevice() == 0) {
        return 0;
    }
    if (ReadState() == NULL) {
        return 0;
    }
    DIJOYSTATE2* js = static_cast<DIJOYSTATE2*>(m_stateBuffer);
    if (js == NULL) {
        return 0;
    }
    if (js->lX < 0) {
        m_pressedButtons |= IDX(INPUT_LEFT);
    }
    if (js->lX > 0) {
        m_pressedButtons |= IDX(INPUT_RIGHT);
    }
    if (js->lY < 0) {
        m_pressedButtons |= IDX(INPUT_UP);
    }
    if (js->lY > 0) {
        m_pressedButtons |= IDX(INPUT_DOWN);
    }
    if (js->rgbButtons[0] & DINPUT_STATE_PRESSED) {
        m_pressedButtons |= IDX(INPUT_BUTTON0);
    }
    if (js->rgbButtons[1] & DINPUT_STATE_PRESSED) {
        m_pressedButtons |= IDX(INPUT_BUTTON1);
    }
    if (js->rgbButtons[2] & DINPUT_STATE_PRESSED) {
        m_pressedButtons |= IDX(INPUT_BUTTON2);
    }
    if (js->rgbButtons[3] & DINPUT_STATE_PRESSED) {
        m_pressedButtons |= IDX(INPUT_BUTTON3);
    }
    if (js->rgbButtons[4] & DINPUT_STATE_PRESSED) {
        m_pressedButtons |= IDX(INPUT_BUTTON4);
    }
    if (js->rgbButtons[5] & DINPUT_STATE_PRESSED) {
        m_pressedButtons |= IDX(INPUT_BUTTON5);
    }
    if (js->rgbButtons[6] & DINPUT_STATE_PRESSED) {
        m_pressedButtons |= IDX(INPUT_BUTTON6);
    }
    if (js->rgbButtons[7] & DINPUT_STATE_PRESSED) {
        m_pressedButtons |= IDX(INPUT_BUTTON7);
    }
    if (js->rgbButtons[8] & DINPUT_STATE_PRESSED) {
        m_pressedButtons |= IDX(INPUT_BUTTON8);
    }
    if (js->rgbButtons[9] & DINPUT_STATE_PRESSED) {
        m_pressedButtons |= IDX(INPUT_BUTTON9);
    }
    m_heldButtons = m_pressedButtons;
    UPDATE_BUTTON_EDGE(INPUT_BUTTON0);
    UPDATE_BUTTON_EDGE(INPUT_BUTTON1);
    UPDATE_BUTTON_EDGE(INPUT_BUTTON2);
    UPDATE_BUTTON_EDGE(INPUT_BUTTON3);
    UPDATE_BUTTON_EDGE(INPUT_BUTTON4);
    UPDATE_BUTTON_EDGE(INPUT_BUTTON5);
    UPDATE_BUTTON_EDGE(INPUT_BUTTON6);
    UPDATE_BUTTON_EDGE(INPUT_BUTTON7);
    UPDATE_BUTTON_EDGE(INPUT_BUTTON8);
    UPDATE_BUTTON_EDGE(INPUT_BUTTON9);
    UPDATE_BUTTON_EDGE(INPUT_LEFT);
    UPDATE_BUTTON_EDGE(INPUT_RIGHT);
    UPDATE_BUTTON_EDGE(INPUT_UP);
    UPDATE_BUTTON_EDGE(INPUT_DOWN);
    return 1;
}
