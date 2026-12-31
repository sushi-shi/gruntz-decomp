// The library's DirectInput GUIDs are defined by this file: <dinput.h> under
// INITGUID, ahead of the first include of <objbase.h>.
#define INITGUID

#include <StdAfx.h>

#include <rva.h>

#include <DinMgr2/DirectInputMgr2.h>
#include <DinMgr2/InputDeviceGroup.h>
#include <SafeDelete.h>

#include <stdio.h>
#include <string.h>

// Retail value of __FILE__ here; the line arguments are its __LINE__ values.
#define DINMGR2_FILE "C:\\Proj\\DinMgr2\\DinMgr2.cpp"

RVA(0x00132ce0, 0xae)
i32 DirectInputMgr2::Create(HWND owner, HINSTANCE hinst, u32 flags) {
    if (owner == NULL) {
        return 0;
    }
    if (hinst == NULL) {
        return 0;
    }
    i32 hr = DirectInputCreateA(hinst, DIRECTINPUT_VERSION, &m_directInput, NULL);
    if (hr != 0) {
        GetErrorString(DINMGR2_FILE, 50, hr);
        return 0;
    }
    m_owner = owner;
    m_hinst = hinst;
    m_flags = flags;
    if (!HAS(static_cast<DirectInputCreateFlags>(flags), DIN_CREATE_NO_KEYBOARD)) {
        if (InitializeKeyboard(flags) == 0) {
            return 0;
        }
    }
    if (!HAS(static_cast<DirectInputCreateFlags>(m_flags), DIN_CREATE_NO_MOUSE)) {
        if (InitializeMouse(flags) == 0) {
            return 0;
        }
    }
    if (!HAS(static_cast<DirectInputCreateFlags>(m_flags), DIN_CREATE_NO_JOYSTICKS)) {
        if (EnumerateJoysticks(flags) == 0) {
            return 0;
        }
    }
    return 1;
}

RVA(0x00132d90, 0x82)
void DirectInputMgr2::Shutdown() {
    if (m_directInput == NULL) {
        return;
    }
    SAFE_DELETE(m_mouse);
    SAFE_DELETE(m_keyboard);
    i32 n = m_joysticks.GetSize();
    for (i32 i = 0; i < n; i++) {
        CJoystickDevice* d = GetJoystick(i);
        if (d != NULL) {
            delete d;
        }
    }
    m_joysticks.RemoveAll();
    FreeDeviceGroups();
    m_directInput->Release();
    m_directInput = NULL;
}

RVA(0x00132e20, 0xb1)
i32 DirectInputMgr2::InitializeKeyboard(u32 flags) {
    IDirectInputA* di = m_directInput;
    if (di == NULL) {
        return 0;
    }
    CKeyboardDevice* keyboard = new CKeyboardDevice;
    m_keyboard = keyboard;
    if (keyboard->CreateDevice(m_directInput, &GUID_SysKeyboard, m_owner, flags) == 0) {
        if (m_keyboard != NULL) {
            delete m_keyboard;
        }
        m_keyboard = NULL;
        return 0;
    }
    return 1;
}

RVA(0x00132ee0, 0x9a)
i32 DirectInputMgr2::InitializeMouse(u32 flags) {
    IDirectInputA* di = m_directInput;
    if (di == NULL) {
        return 0;
    }
    CMouseDevice* mouse = new CMouseDevice;
    m_mouse = mouse;
    if (mouse->CreateDevice(m_directInput, &GUID_SysMouse, m_owner, flags) == 0) {
        if (m_mouse != NULL) {
            delete m_mouse;
        }
        m_mouse = NULL;
        return 0;
    }
    return 1;
}

RVA(0x00132f80, 0x3d)
i32 DirectInputMgr2::EnumerateJoysticks(u32) {
    IDirectInputA* di = m_directInput;
    if (di == NULL) {
        return 0;
    }
    DinJoystickEnumFn cb;
    cb.m_body = DinEnumJoystickCallback;
    i32 hr = di->EnumDevices(DIDEVTYPE_JOYSTICK, cb.m_sdk, this, DIEDFL_ATTACHEDONLY);
    if (hr != 0) {
        GetErrorString(DINMGR2_FILE, 251, hr);
        return 0;
    }
    return 1;
}

RVA(0x00132fc0, 0xb8)
i32 __stdcall DinEnumJoystickCallback(LPCDIDEVICEINSTANCEA instance, void* ref) {
    if (instance == NULL) {
        return DIENUM_CONTINUE;
    }
    DirectInputMgr2* mgr = static_cast<DirectInputMgr2*>(ref);
    if (mgr == NULL) {
        return DIENUM_CONTINUE;
    }
    CJoystickDevice* joystick = new CJoystickDevice;
    if (joystick
            ->CreateDevice(mgr->m_directInput, &instance->guidInstance, mgr->m_owner, mgr->m_flags)
        == 0) {
        if (joystick != NULL) {
            delete joystick;
        }
        return DIENUM_CONTINUE;
    }
    if (joystick != NULL) {
        mgr->m_joysticks.Add(joystick);
    }
    return DIENUM_CONTINUE;
}

RVA(0x00133080, 0x4a)
i32 DirectInputMgr2::PollAll() {
    b32 failed = false;
    if (m_keyboard != NULL && m_keyboard->Poll() == 0) {
        failed = true;
    }
    if (m_mouse != NULL && m_mouse->Poll() == 0) {
        failed = true;
    }
    if (PollJoysticks() == 0) {
        failed = true;
    }
    return failed == false;
}

RVA(0x001330d0, 0x3a)
i32 DirectInputMgr2::PollJoysticks() {
    b32 failed = false;
    i32 n = m_joysticks.GetSize();
    for (i32 i = 0; i < n; i++) {
        CGameDevice* d = static_cast<CGameDevice*>(m_joysticks.GetAt(i));
        if (d != NULL && d->Poll() == 0) {
            failed = true;
        }
    }
    return failed == false;
}

RVA(0x00133110, 0x4a)
i32 DirectInputMgr2::ReadAll() {
    b32 failed = false;
    if (m_keyboard != NULL && m_keyboard->Poll() == 0) {
        failed = true;
    }
    if (m_mouse != NULL && m_mouse->Poll() == 0) {
        failed = true;
    }
    if (ResetJoystickStates() == 0) {
        failed = true;
    }
    return failed == false;
}

RVA(0x00133160, 0x3a)
i32 DirectInputMgr2::ResetJoystickStates() {
    b32 failed = false;
    i32 n = m_joysticks.GetSize();
    for (i32 i = 0; i < n; i++) {
        CGameDevice* d = static_cast<CGameDevice*>(m_joysticks.GetAt(i));
        if (d != NULL && d->ResetState() == 0) {
            failed = true;
        }
    }
    return failed == false;
}

RVA(0x001331a0, 0x37)
void DirectInputMgr2::FreeDeviceGroups() {
    POSITION pos = m_deviceGroups.GetHeadPosition();
    while (pos != NULL) {
        CInputDeviceGroup* group = static_cast<CInputDeviceGroup*>(m_deviceGroups.GetNext(pos));
        if (group != NULL) {
            group->Clear();
            delete group;
        }
    }
    m_deviceGroups.RemoveAll();
}

RVA(0x001331e0, 0x7c)
CInputDeviceGroup* DirectInputMgr2::CreateDeviceGroup(CGameDevice** devices, i32 n, i32 unused) {
    if (devices == NULL) {
        return NULL;
    }
    CInputDeviceGroup* group = new CInputDeviceGroup;
    if (group->FillFrom(devices, n, unused) == 0) {
        if (group != NULL) {
            group->Clear();
            delete group;
        }
        return NULL;
    }
    m_deviceGroups.AddTail(group);
    return group;
}

RVA(0x00133260, 0x4a)
CInputDeviceGroup* DirectInputMgr2::CreateDeviceGroup(
    CGameDevice* dev0,
    CGameDevice* dev1,
    CGameDevice* dev2,
    CGameDevice* dev3,
    CGameDevice* dev4,
    CGameDevice* dev5,
    i32 unused
) {
    CGameDevice* buf[6];
    buf[0] = dev0;
    buf[1] = dev1;
    buf[2] = dev2;
    buf[3] = dev3;
    buf[4] = dev4;
    buf[5] = dev5;
    return CreateDeviceGroup(buf, 6, unused);
}

RVA(0x001332c0, 0x1e)
i32 CGameDevice::ResetState() {
    m_buttonLatch = -1;
    m_pressedButtons = 0;
    m_heldButtons = 0;
    return 1;
}

RVA_COMPGEN(0x001332e0, 0x1e, ??_GCKeyboardDevice@@UAEPAXI@Z)

RVA(0x00133300, 0x6a)
CKeyboardDevice::~CKeyboardDevice() {
    ReleaseDevices();
}

RVA_COMPGEN(0x00133370, 0xb, ??1CInputDevice@@UAE@XZ)
RVA_COMPGEN(0x00133380, 0x24, ??_GCInputDevice@@UAEPAXI@Z)

RVA_COMPGEN(0x001333b0, 0x55, ??1CGameDevice@@UAE@XZ)
RVA_COMPGEN(0x00133420, 0x1e, ??_GCGameDevice@@UAEPAXI@Z)
RVA_COMPGEN(0x00133440, 0x1e, ??_GCJoystickDevice@@UAEPAXI@Z)

RVA(0x00133460, 0x6a)
CJoystickDevice::~CJoystickDevice() {
    ReleaseDevices();
}
RVA_COMPGEN(0x001334d0, 0x1e, ??_GCMouseDevice@@UAEPAXI@Z)

RVA(0x001334f0, 0x6a)
CMouseDevice::~CMouseDevice() {
    ReleaseDevices();
}
