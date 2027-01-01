#include <StdAfx.h>

#include <rva.h>

#include <DinMgr2/DirectInputMgr.h>

RVA(0x00134260, 0x43)
b32 CGameDevice::Create(IDirectInputA* di, const GUID* guid, HWND hwnd) {
    if (di == NULL) {
        return false;
    }
    if (hwnd == NULL) {
        return false;
    }
    if (!CInputDevice::Create(di, guid, hwnd)) {
        return false;
    }
    ResetState();
    return true;
}

RVA(0x001342b0, 0x5)
void CGameDevice::ReleaseDevices() {
    CInputDevice::ReleaseDevices();
}
