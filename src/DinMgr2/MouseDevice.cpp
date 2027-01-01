#include <StdAfx.h>

#include <rva.h>

#include <DinMgr2/DinInputConstants.h>
#include <DinMgr2/DirectInputMgr.h>
#include <SafeDelete.h>

#include <string.h>

RVA(0x001342c0, 0x95)
b32 CMouseDevice::CreateDevice(IDirectInputA* di, const GUID* guid, HWND owner, u32 flags) {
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
    if (!SetDataFormat(&c_dfDIMouse)) {
        return false;
    }
    u8* state = new u8[sizeof(DIMOUSESTATE)];
    if (state == NULL) {
        return false;
    }
    m_stateBuffer = state;
    m_stateBufferSize = sizeof(DIMOUSESTATE);
    if (!SetCooperativeLevel(DISCL_NONEXCLUSIVE | DISCL_FOREGROUND)) {
        return false;
    }
    if (!IsReady()) {
        return false;
    }
    return true;
}
RVA(0x00134360, 0x33)
void CMouseDevice::ReleaseDevices() {
    if (m_stateBuffer != NULL) {
        delete[] static_cast<u8*>(m_stateBuffer);
        m_stateBuffer = NULL;
        m_stateBufferSize = 0;
    }
    CGameDevice::ReleaseDevices();
}

RVA(0x001343a0, 0xb)
b32 CMouseDevice::IsReady() {
    return m_device2 != NULL;
}

RVA(0x001343b0, 0x27e)
b32 CMouseDevice::Poll() {
    m_pressedButtons = 0;
    m_heldButtons = 0;
    if (ReadState() == NULL) {
        return false;
    }
    DIMOUSESTATE* ms = static_cast<DIMOUSESTATE*>(m_stateBuffer);
    if (ms == NULL) {
        return false;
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
    UpdateButtonEdge(IDX(INPUT_BUTTON0));
    UpdateButtonEdge(IDX(INPUT_BUTTON1));
    UpdateButtonEdge(IDX(INPUT_BUTTON2));
    UpdateButtonEdge(IDX(INPUT_BUTTON3));
    UpdateButtonEdge(IDX(INPUT_LEFT));
    UpdateButtonEdge(IDX(INPUT_RIGHT));
    UpdateButtonEdge(IDX(INPUT_UP));
    UpdateButtonEdge(IDX(INPUT_DOWN));
    return true;
}
