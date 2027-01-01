#include <StdAfx.h>

#include <rva.h>

#include <DinMgr2/DinInputConstants.h>
#include <DinMgr2/DirectInputMgr.h>
#include <SafeDelete.h>

#include <string.h>

RVA(0x00134630, 0x98)
b32 CJoystickDevice::CreateDevice(IDirectInputA* di, const GUID* guid, HWND owner, u32 flags) {
    if (di == NULL) {
        return false;
    }
    if (owner == NULL) {
        return false;
    }
    if (!CGameDevice::Create(di, guid, owner)) {
        return false;
    }
    m_createFlags = flags;
    if (!SetDataFormat(&c_dfDIJoystick2)) {
        return false;
    }
    u8* state = new u8[sizeof(DIJOYSTATE2)];
    if (state == NULL) {
        return false;
    }
    m_stateBuffer = state;
    m_stateBufferSize = sizeof(DIJOYSTATE2);
    if (!SetCooperativeLevel(DISCL_NONEXCLUSIVE | DISCL_FOREGROUND)) {
        return false;
    }
    if (!ConfigureAxes()) {
        return false;
    }
    return true;
}
RVA(0x001346d0, 0x33)
void CJoystickDevice::ReleaseDevices() {
    if (m_stateBuffer != NULL) {
        delete[] static_cast<u8*>(m_stateBuffer);
        m_stateBuffer = NULL;
        m_stateBufferSize = 0;
    }
    CGameDevice::ReleaseDevices();
}

RVA(0x00134710, 0xb2)
b32 CJoystickDevice::ConfigureAxes() {
    if (m_device2 == NULL) {
        return false;
    }
    DIPROPRANGE range;
    range.diph.dwSize = sizeof(range);
    range.diph.dwHeaderSize = sizeof(range.diph);
    range.diph.dwObj = DIJOFS_X;
    range.diph.dwHow = DIPH_BYOFFSET;
    range.lMin = JOYSTICK_AXIS_MIN;
    range.lMax = JOYSTICK_AXIS_MAX;
    if (!SetProperty(DIPROP_RANGE, &range.diph)) {
        return false;
    }
    range.diph.dwObj = DIJOFS_Y;
    if (!SetProperty(DIPROP_RANGE, &range.diph)) {
        return false;
    }
    if (SetPropertyDword(DIPROP_DEADZONE, DIJOFS_X, DIPH_BYOFFSET, JOYSTICK_DEADZONE_50_PERCENT)
        == 0) {
        return false;
    }
    return SetPropertyDword(DIPROP_DEADZONE, DIJOFS_Y, DIPH_BYOFFSET, JOYSTICK_DEADZONE_50_PERCENT)
           != 0;
}

RVA(0x001347d0, 0x40a)
b32 CJoystickDevice::Poll() {
    m_pressedButtons = 0;
    m_heldButtons = 0;
    if (!PollDevice()) {
        return false;
    }
    if (ReadState() == NULL) {
        return false;
    }
    DIJOYSTATE2* js = static_cast<DIJOYSTATE2*>(m_stateBuffer);
    if (js == NULL) {
        return false;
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
    UpdateButtonEdge(IDX(INPUT_BUTTON0));
    UpdateButtonEdge(IDX(INPUT_BUTTON1));
    UpdateButtonEdge(IDX(INPUT_BUTTON2));
    UpdateButtonEdge(IDX(INPUT_BUTTON3));
    UpdateButtonEdge(IDX(INPUT_BUTTON4));
    UpdateButtonEdge(IDX(INPUT_BUTTON5));
    UpdateButtonEdge(IDX(INPUT_BUTTON6));
    UpdateButtonEdge(IDX(INPUT_BUTTON7));
    UpdateButtonEdge(IDX(INPUT_BUTTON8));
    UpdateButtonEdge(IDX(INPUT_BUTTON9));
    UpdateButtonEdge(IDX(INPUT_LEFT));
    UpdateButtonEdge(IDX(INPUT_RIGHT));
    UpdateButtonEdge(IDX(INPUT_UP));
    UpdateButtonEdge(IDX(INPUT_DOWN));
    return true;
}
