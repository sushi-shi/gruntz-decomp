#include <StdAfx.h>

#include <rva.h>

#include <DinMgr2/DinInputConstants.h>
#include <DinMgr2/DirectInputMgr2.h>
#include <SafeDelete.h>

#include <string.h>

RVA(0x00133b50, 0x97)
i32 CKeyboardDevice::CreateDevice(IDirectInputA* di, const GUID* guid, HWND owner, u32 flags) {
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
    ConfigureDefaultBindings();
    if (SetDataFormat(&c_dfDIKeyboard) == 0) {
        return 0;
    }
    if (SetCooperativeLevel(DISCL_NONEXCLUSIVE | DISCL_FOREGROUND) == 0) {
        return 0;
    }
    u8* state = new u8[KEYBOARD_STATE_BUFFER_SIZE];
    if (state == NULL) {
        return 0;
    }
    m_stateBuffer = state;
    m_stateBufferSize = KEYBOARD_STATE_BUFFER_SIZE;
    return 1;
}

RVA(0x00133bf0, 0x33)
void CKeyboardDevice::ReleaseDevices() {
    if (m_stateBuffer != NULL) {
        delete[] static_cast<u8*>(m_stateBuffer);
        m_stateBuffer = NULL;
        m_stateBufferSize = 0;
    }
    CGameDevice::ReleaseDevices();
}

RVA(0x00133c30, 0xc9)
void CKeyboardDevice::ConfigureDefaultBindings() {
    m_keyBindings.Clear();
    if (HAS(static_cast<DirectInputCreateFlags>(m_createFlags), DIN_CREATE_ASYNC_KEYBOARD)) {
        m_keyBindings[IDX(INPUT_BINDING_BUTTON0)] = VK_SPACE;
        m_keyBindings[IDX(INPUT_BINDING_BUTTON1)] = VK_CONTROL;
        m_keyBindings[IDX(INPUT_BINDING_BUTTON2)] = VK_MENU;
        m_keyBindings[IDX(INPUT_BINDING_BUTTON3)] = VK_SHIFT;
    } else {
        m_keyBindings[IDX(INPUT_BINDING_BUTTON0)] = DIK_SPACE;
        m_keyBindings[IDX(INPUT_BINDING_BUTTON1)] = DIK_LCONTROL;
        m_keyBindings[IDX(INPUT_BINDING_BUTTON2)] = DIK_LMENU;
        m_keyBindings[IDX(INPUT_BINDING_BUTTON3)] = DIK_LSHIFT;
    }
    if (HAS(static_cast<DirectInputCreateFlags>(m_createFlags), DIN_CREATE_ASYNC_KEYBOARD)) {
        m_keyBindings[IDX(INPUT_BINDING_LEFT)] = VK_LEFT;
        m_keyBindings[IDX(INPUT_BINDING_RIGHT)] = VK_RIGHT;
        m_keyBindings[IDX(INPUT_BINDING_UP)] = VK_UP;
        m_keyBindings[IDX(INPUT_BINDING_DOWN)] = VK_DOWN;
    } else {
        m_keyBindings[IDX(INPUT_BINDING_LEFT)] = DIK_LEFT;
        m_keyBindings[IDX(INPUT_BINDING_RIGHT)] = DIK_RIGHT;
        m_keyBindings[IDX(INPUT_BINDING_UP)] = DIK_UP;
        m_keyBindings[IDX(INPUT_BINDING_DOWN)] = DIK_DOWN;
    }
}

RVA(0x00133d00, 0x55e)
i32 CKeyboardDevice::Poll() {
    m_pressedButtons = 0;
    m_heldButtons = 0;
    if (!HAS(static_cast<DirectInputCreateFlags>(m_createFlags), DIN_CREATE_ASYNC_KEYBOARD)) {
        if (ReadState() == NULL) {
            return 0;
        }
    }
    if (HAS(static_cast<DirectInputCreateFlags>(m_createFlags), DIN_CREATE_ASYNC_KEYBOARD)) {
        if (GetAsyncKeyState(m_keyBindings[IDX(INPUT_BINDING_BUTTON0)]) & ASYNC_KEYSTATE_DOWN) {
            m_pressedButtons |= IDX(INPUT_BUTTON0);
        }
        if (GetAsyncKeyState(m_keyBindings[IDX(INPUT_BINDING_BUTTON1)]) & ASYNC_KEYSTATE_DOWN) {
            m_pressedButtons |= IDX(INPUT_BUTTON1);
        }
        if (GetAsyncKeyState(m_keyBindings[IDX(INPUT_BINDING_BUTTON2)]) & ASYNC_KEYSTATE_DOWN) {
            m_pressedButtons |= IDX(INPUT_BUTTON2);
        }
        if (GetAsyncKeyState(m_keyBindings[IDX(INPUT_BINDING_BUTTON3)]) & ASYNC_KEYSTATE_DOWN) {
            m_pressedButtons |= IDX(INPUT_BUTTON3);
        }
        if (GetAsyncKeyState(m_keyBindings[IDX(INPUT_BINDING_BUTTON4)]) & ASYNC_KEYSTATE_DOWN) {
            m_pressedButtons |= IDX(INPUT_BUTTON4);
        }
        if (GetAsyncKeyState(m_keyBindings[IDX(INPUT_BINDING_BUTTON5)]) & ASYNC_KEYSTATE_DOWN) {
            m_pressedButtons |= IDX(INPUT_BUTTON5);
        }
        if (GetAsyncKeyState(m_keyBindings[IDX(INPUT_BINDING_BUTTON6)]) & ASYNC_KEYSTATE_DOWN) {
            m_pressedButtons |= IDX(INPUT_BUTTON6);
        }
        if (GetAsyncKeyState(m_keyBindings[IDX(INPUT_BINDING_BUTTON7)]) & ASYNC_KEYSTATE_DOWN) {
            m_pressedButtons |= IDX(INPUT_BUTTON7);
        }
        if (GetAsyncKeyState(m_keyBindings[IDX(INPUT_BINDING_LEFT)]) & ASYNC_KEYSTATE_DOWN) {
            m_pressedButtons |= IDX(INPUT_LEFT);
        }
        if (GetAsyncKeyState(m_keyBindings[IDX(INPUT_BINDING_RIGHT)]) & ASYNC_KEYSTATE_DOWN) {
            m_pressedButtons |= IDX(INPUT_RIGHT);
        }
        if (GetAsyncKeyState(m_keyBindings[IDX(INPUT_BINDING_UP)]) & ASYNC_KEYSTATE_DOWN) {
            m_pressedButtons |= IDX(INPUT_UP);
        }
        if (GetAsyncKeyState(m_keyBindings[IDX(INPUT_BINDING_DOWN)]) & ASYNC_KEYSTATE_DOWN) {
            m_pressedButtons |= IDX(INPUT_DOWN);
        }
    } else {
        u8* buf = static_cast<u8*>(m_stateBuffer);
        if (buf[m_keyBindings[IDX(INPUT_BINDING_BUTTON0)]] & DINPUT_STATE_PRESSED) {
            m_pressedButtons |= IDX(INPUT_BUTTON0);
        }
        if (buf[m_keyBindings[IDX(INPUT_BINDING_BUTTON1)]] & DINPUT_STATE_PRESSED) {
            m_pressedButtons |= IDX(INPUT_BUTTON1);
        }
        if (buf[m_keyBindings[IDX(INPUT_BINDING_BUTTON2)]] & DINPUT_STATE_PRESSED) {
            m_pressedButtons |= IDX(INPUT_BUTTON2);
        }
        if (buf[m_keyBindings[IDX(INPUT_BINDING_BUTTON3)]] & DINPUT_STATE_PRESSED) {
            m_pressedButtons |= IDX(INPUT_BUTTON3);
        }
        if (buf[m_keyBindings[IDX(INPUT_BINDING_BUTTON4)]] & DINPUT_STATE_PRESSED) {
            m_pressedButtons |= IDX(INPUT_BUTTON4);
        }
        if (buf[m_keyBindings[IDX(INPUT_BINDING_BUTTON5)]] & DINPUT_STATE_PRESSED) {
            m_pressedButtons |= IDX(INPUT_BUTTON5);
        }
        if (buf[m_keyBindings[IDX(INPUT_BINDING_BUTTON6)]] & DINPUT_STATE_PRESSED) {
            m_pressedButtons |= IDX(INPUT_BUTTON6);
        }
        if (buf[m_keyBindings[IDX(INPUT_BINDING_BUTTON7)]] & DINPUT_STATE_PRESSED) {
            m_pressedButtons |= IDX(INPUT_BUTTON7);
        }
        if (buf[DIK_LEFT] & DINPUT_STATE_PRESSED) {
            m_pressedButtons |= IDX(INPUT_LEFT);
        }
        if (buf[DIK_RIGHT] & DINPUT_STATE_PRESSED) {
            m_pressedButtons |= IDX(INPUT_RIGHT);
        }
        if (buf[DIK_UP] & DINPUT_STATE_PRESSED) {
            m_pressedButtons |= IDX(INPUT_UP);
        }
        if (buf[DIK_DOWN] & DINPUT_STATE_PRESSED) {
            m_pressedButtons |= IDX(INPUT_DOWN);
        }
        if (buf[DIK_NUMPAD4] & DINPUT_STATE_PRESSED) {
            m_pressedButtons |= IDX(INPUT_LEFT);
        }
        if (buf[DIK_NUMPAD6] & DINPUT_STATE_PRESSED) {
            m_pressedButtons |= IDX(INPUT_RIGHT);
        }
        if (buf[DIK_NUMPAD8] & DINPUT_STATE_PRESSED) {
            m_pressedButtons |= IDX(INPUT_UP);
        }
        if (buf[DIK_NUMPAD2] & DINPUT_STATE_PRESSED) {
            m_pressedButtons |= IDX(INPUT_DOWN);
        }
    }

    m_heldButtons = m_pressedButtons;
    if (m_heldButtons & IDX(INPUT_BUTTON0)) {
        if (m_buttonLatch & IDX(INPUT_BUTTON0)) {
            m_pressedButtons &= ~IDX(INPUT_BUTTON0);
        } else {
            m_buttonLatch |= IDX(INPUT_BUTTON0);
        }
    } else {
        m_buttonLatch &= ~IDX(INPUT_BUTTON0);
    }
    if (m_heldButtons & IDX(INPUT_BUTTON1)) {
        if (m_buttonLatch & IDX(INPUT_BUTTON1)) {
            m_pressedButtons &= ~IDX(INPUT_BUTTON1);
        } else {
            m_buttonLatch |= IDX(INPUT_BUTTON1);
        }
    } else {
        m_buttonLatch &= ~IDX(INPUT_BUTTON1);
    }
    if (m_heldButtons & IDX(INPUT_BUTTON2)) {
        if (m_buttonLatch & IDX(INPUT_BUTTON2)) {
            m_pressedButtons &= ~IDX(INPUT_BUTTON2);
        } else {
            m_buttonLatch |= IDX(INPUT_BUTTON2);
        }
    } else {
        m_buttonLatch &= ~IDX(INPUT_BUTTON2);
    }
    if (m_heldButtons & IDX(INPUT_BUTTON3)) {
        if (m_buttonLatch & IDX(INPUT_BUTTON3)) {
            m_pressedButtons &= ~IDX(INPUT_BUTTON3);
        } else {
            m_buttonLatch |= IDX(INPUT_BUTTON3);
        }
    } else {
        m_buttonLatch &= ~IDX(INPUT_BUTTON3);
    }
    if (m_heldButtons & IDX(INPUT_BUTTON4)) {
        if (m_buttonLatch & IDX(INPUT_BUTTON4)) {
            m_pressedButtons &= ~IDX(INPUT_BUTTON4);
        } else {
            m_buttonLatch |= IDX(INPUT_BUTTON4);
        }
    } else {
        m_buttonLatch &= ~IDX(INPUT_BUTTON4);
    }
    if (m_heldButtons & IDX(INPUT_BUTTON5)) {
        if (m_buttonLatch & IDX(INPUT_BUTTON5)) {
            m_pressedButtons &= ~IDX(INPUT_BUTTON5);
        } else {
            m_buttonLatch |= IDX(INPUT_BUTTON5);
        }
    } else {
        m_buttonLatch &= ~IDX(INPUT_BUTTON5);
    }
    if (m_heldButtons & IDX(INPUT_BUTTON6)) {
        if (m_buttonLatch & IDX(INPUT_BUTTON6)) {
            m_pressedButtons &= ~IDX(INPUT_BUTTON6);
        } else {
            m_buttonLatch |= IDX(INPUT_BUTTON6);
        }
    } else {
        m_buttonLatch &= ~IDX(INPUT_BUTTON6);
    }
    {

        u32 bit = IDX(INPUT_BUTTON7);
        if (m_heldButtons & bit) {
            if (m_buttonLatch & bit) {
                m_pressedButtons &= ~bit;
            } else {
                m_buttonLatch |= bit;
            }
        } else {
            m_buttonLatch &= ~bit;
        }
    }
    if (m_heldButtons & IDX(INPUT_LEFT)) {
        if (m_buttonLatch & IDX(INPUT_LEFT)) {
            m_pressedButtons &= ~IDX(INPUT_LEFT);
        } else {
            m_buttonLatch |= IDX(INPUT_LEFT);
        }
    } else {
        m_buttonLatch &= ~IDX(INPUT_LEFT);
    }
    if (m_heldButtons & IDX(INPUT_RIGHT)) {
        if (m_buttonLatch & IDX(INPUT_RIGHT)) {
            m_pressedButtons &= ~IDX(INPUT_RIGHT);
        } else {
            m_buttonLatch |= IDX(INPUT_RIGHT);
        }
    } else {
        m_buttonLatch &= ~IDX(INPUT_RIGHT);
    }
    if (m_heldButtons & IDX(INPUT_UP)) {
        if (m_buttonLatch & IDX(INPUT_UP)) {
            m_pressedButtons &= ~IDX(INPUT_UP);
        } else {
            m_buttonLatch |= IDX(INPUT_UP);
        }
    } else {
        m_buttonLatch &= ~IDX(INPUT_UP);
    }
    if (m_heldButtons & IDX(INPUT_DOWN)) {
        if (m_buttonLatch & IDX(INPUT_DOWN)) {
            m_pressedButtons &= ~IDX(INPUT_DOWN);
        } else {
            m_buttonLatch |= IDX(INPUT_DOWN);
        }
    } else {
        m_buttonLatch &= ~IDX(INPUT_DOWN);
    }
    return 1;
}
