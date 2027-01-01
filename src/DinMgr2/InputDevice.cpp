#include <StdAfx.h>

#include <rva.h>

#include <ComOutRef.h>
#include <DinMgr2/DirectInputMgr.h>

#include <stddef.h>

// Retail value of __FILE__ here; the line arguments are its __LINE__ values.
#define INPUTDEVICE_FILE "C:\\Proj\\DinMgr2\\InputDevice.cpp"

RVA(0x00134cb0, 0x94)
b32 CInputDevice::Create(IDirectInputA* di, const GUID* deviceGuid, HWND hwnd) {
    if (di == NULL) {
        return false;
    }
    if (hwnd == NULL) {
        return false;
    }
    m_hwnd = hwnd;
    HRESULT hr = di->CreateDevice(*deviceGuid, &m_device, NULL);
    if (hr != DI_OK) {
        CDirectInputMgr::ReportError(INPUTDEVICE_FILE, 50, hr);
        return false;
    }
    if (m_device == NULL) {
        return false;
    }
    hr = m_device->QueryInterface(IID_IDirectInputDevice2A, PtrOut(&m_device2));
    if (hr != DI_OK) {
        CDirectInputMgr::ReportError(INPUTDEVICE_FILE, 62, hr);
        return false;
    }
    return m_device2 != NULL;
}

RVA(0x00134d50, 0x3b)
void CInputDevice::ReleaseDevices() {
    if (m_device2 != NULL) {
        Unacquire();
        m_device2->Release();
    }
    if (m_device != NULL) {
        m_device->Release();
    }
    m_device = NULL;
    m_device2 = NULL;
    m_hwnd = NULL;
    m_stateBuffer = NULL;
}

RVA(0x00134d90, 0x60)
void* CInputDevice::ReadState() {
    if (m_stateBuffer == NULL) {
        return NULL;
    }
    HRESULT hr = m_device2->GetDeviceState(m_stateBufferSize, m_stateBuffer);
    if (hr != DI_OK) {
        if (hr != DIERR_INPUTLOST && hr != DIERR_NOTACQUIRED) {
            CDirectInputMgr::ReportError(INPUTDEVICE_FILE, 132, hr);
            return NULL;
        }
        // Retail bug: once the device is taken back its state is not read again, so the caller gets
        // what the buffer held before. PollDevice does it right and polls a second time.
        if (!Acquire()) {
            return NULL;
        }
    }
    return m_stateBuffer;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00134df0, 0x33)
DIDEVICEINSTANCEA* CInputDevice::GetDeviceInfo() {
    m_deviceInfo.dwSize = sizeof(m_deviceInfo);
    HRESULT hr = m_device2->GetDeviceInfo(&m_deviceInfo);
    if (hr != DI_OK) {
        CDirectInputMgr::ReportError(INPUTDEVICE_FILE, 166, hr);
        return NULL;
    }
    return &m_deviceInfo;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00134e30, 0x36)
DIDEVCAPS* CInputDevice::GetCapabilities() {
    // Retail bug: this is the size of the device information, not of the
    // capabilities, and DirectInput refuses the query.
    m_caps.dwSize = sizeof(m_deviceInfo);
    HRESULT hr = m_device2->GetCapabilities(&m_caps);
    if (hr != DI_OK) {
        CDirectInputMgr::ReportError(INPUTDEVICE_FILE, 199, hr);
        return NULL;
    }
    return &m_caps;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00134e70, 0x3f)
DIPROPHEADER* CInputDevice::GetProperty(REFGUID rguid) {
    // Retail bug: this is the size of the device information, not of the
    // property, and DirectInput refuses the query.
    m_prop.dwSize = sizeof(m_deviceInfo);
    HRESULT hr = m_device2->GetProperty(rguid, &m_prop);
    if (hr != DI_OK) {
        CDirectInputMgr::ReportError(INPUTDEVICE_FILE, 232, hr);
        return NULL;
    }
    return &m_prop;
}

RVA(0x00134eb0, 0x3b)
b32 CInputDevice::SetDataFormat(LPCDIDATAFORMAT fmt) {
    if (fmt == NULL) {
        return false;
    }
    HRESULT hr = m_device2->SetDataFormat(fmt);
    if (hr != DI_OK) {
        CDirectInputMgr::ReportError(INPUTDEVICE_FILE, 264, hr);
        return false;
    }
    return true;
}

RVA(0x00134ef0, 0x3c)
b32 CInputDevice::SetCooperativeLevel(u32 flags) {
    HRESULT hr = m_device2->SetCooperativeLevel(m_hwnd, flags);
    if (hr != DI_OK) {
        CDirectInputMgr::ReportError(INPUTDEVICE_FILE, 296, hr);
        return false;
    }
    return true;
}

RVA(0x00134f30, 0x40)
b32 CInputDevice::SetProperty(REFGUID rguid, LPCDIPROPHEADER prop) {
    if (prop == NULL) {
        return false;
    }
    HRESULT hr = m_device2->SetProperty(rguid, prop);
    if (hr != DI_OK) {
        CDirectInputMgr::ReportError(INPUTDEVICE_FILE, 328, hr);
        return false;
    }
    return true;
}

RVA(0x00134f70, 0x40)
b32 CInputDevice::SetPropertyDword(REFGUID rguid, u32 dwObj, u32 dwHow, u32 dwData) {
    DIPROPDWORD prop;
    prop.diph.dwObj = dwObj;
    prop.diph.dwHow = dwHow;
    prop.dwData = dwData;
    prop.diph.dwSize = sizeof(prop);
    prop.diph.dwHeaderSize = sizeof(prop.diph);
    return SetProperty(rguid, &prop.diph);
}

RVA(0x00134fb0, 0x29)
b32 CInputDevice::Acquire() {
    HRESULT hr = m_device2->Acquire();
    if (hr != DI_OK) {
        CDirectInputMgr::ReportError(INPUTDEVICE_FILE, 378, hr);
        return false;
    }
    return true;
}

RVA(0x00134fe0, 0x13)
b32 CInputDevice::Unacquire() {
    HRESULT hr = m_device2->Unacquire();
    return hr == DI_OK;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00135000, 0x3b)
b32 CInputDevice::Escape(LPDIEFFESCAPE data) {
    if (data == NULL) {
        return false;
    }
    HRESULT hr = m_device2->Escape(data);
    if (hr != DI_OK) {
        CDirectInputMgr::ReportError(INPUTDEVICE_FILE, 440, hr);
        return false;
    }
    return true;
}

RVA(0x00135040, 0x65)
b32 CInputDevice::PollDevice() {
    HRESULT hr = m_device2->Poll();
    if (hr == DI_OK) {
        return true;
    }
    if (hr == DIERR_INPUTLOST || hr == DIERR_NOTACQUIRED) {
        if (!Acquire()) {
            return false;
        }
        hr = m_device2->Poll();
    }
    // Retail bug: a device that needs no polling answers DI_NOEFFECT, which is a success. The
    // library takes it for an error, and the state of such a joystick is never read.
    if (hr != DI_OK) {
        CDirectInputMgr::ReportError(INPUTDEVICE_FILE, 485, hr);
    }
    return hr == DI_OK;
}
