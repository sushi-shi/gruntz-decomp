#include <StdAfx.h>

#include <rva.h>

#include <DinMgr2/DinInputConstants.h>
#include <DinMgr2/DirectInputMgr2.h>
#include <SafeDelete.h>

#include <string.h>

RVA(0x001342c0, 0x95)
i32 CMouseDevice::CreateDevice(IDirectInputA* di, const GUID* guid, HWND owner, u32 flags) {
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
    if (SetDataFormat(&c_dfDIMouse) == 0) {
        return 0;
    }
    u8* state = new u8[sizeof(DIMOUSESTATE)];
    if (state == NULL) {
        return 0;
    }
    m_stateBuffer = state;
    m_stateBufferSize = sizeof(DIMOUSESTATE);
    if (SetCooperativeLevel(DISCL_NONEXCLUSIVE | DISCL_FOREGROUND) == 0) {
        return 0;
    }
    return IsReady() != 0;
}
RVA(0x00134360, 0x33)
void CMouseDevice::ReleaseDevices() {
    if (m_stateBuffer) {
        delete[] static_cast<u8*>(m_stateBuffer);
        m_stateBuffer = NULL;
        m_stateBufferSize = 0;
    }
    CGameDevice::ReleaseDevices();
}

RVA(0x001343a0, 0xb)
i32 CMouseDevice::IsReady() {
    return m_device2 != NULL;
}

RVA(0x001343b0, 0x27e)
i32 CMouseDevice::Poll() {
    m_pressedButtons = 0;
    m_heldButtons = 0;
    if (ReadState() == NULL) {
        return 0;
    }
    DIMOUSESTATE* ms = static_cast<DIMOUSESTATE*>(m_stateBuffer);
    if (ms == NULL) {
        return 0;
    }
    if (ms->lX < 0) {
        m_pressedButtons |= IDX(INPUT_LEFT);
    }
    if (ms->lX > 0) {
        m_pressedButtons |= IDX(INPUT_RIGHT);
    }
    if (ms->lY < 0) {
        m_pressedButtons |= IDX(INPUT_UP);
    }
    if (ms->lY > 0) {
        m_pressedButtons |= IDX(INPUT_DOWN);
    }
    if (ms->rgbButtons[0] & DINPUT_STATE_PRESSED) {
        m_pressedButtons |= IDX(INPUT_BUTTON0);
    }
    if (ms->rgbButtons[1] & DINPUT_STATE_PRESSED) {
        m_pressedButtons |= IDX(INPUT_BUTTON1);
    }
    if (ms->rgbButtons[2] & DINPUT_STATE_PRESSED) {
        m_pressedButtons |= IDX(INPUT_BUTTON2);
    }
    if (ms->rgbButtons[3] & DINPUT_STATE_PRESSED) {
        m_pressedButtons |= IDX(INPUT_BUTTON3);
    }
    m_heldButtons = m_pressedButtons;
    UPDATE_BUTTON_EDGE(INPUT_BUTTON0);
    UPDATE_BUTTON_EDGE(INPUT_BUTTON1);
    UPDATE_BUTTON_EDGE(INPUT_BUTTON2);
    UPDATE_BUTTON_EDGE(INPUT_BUTTON3);
    UPDATE_BUTTON_EDGE(INPUT_LEFT);
    UPDATE_BUTTON_EDGE(INPUT_RIGHT);
    UPDATE_BUTTON_EDGE(INPUT_UP);
    UPDATE_BUTTON_EDGE(INPUT_DOWN);
    return 1;
}
