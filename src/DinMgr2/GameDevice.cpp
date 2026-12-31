#include <StdAfx.h>

#include <rva.h>

#include <DinMgr2/DirectInputMgr2.h>

RVA(0x00134260, 0x43)
i32 CGameDevice::Create(IDirectInputA* di, const GUID* guid, HWND hwnd) {
    if (di == NULL) {
        return 0;
    }
    if (hwnd == NULL) {
        return 0;
    }
    if (CInputDevice::Create(di, guid, hwnd) == 0) {
        return 0;
    }
    ResetState();
    return 1;
}

RVA(0x001342b0, 0x5)
void CGameDevice::ReleaseDevices() {
    CInputDevice::ReleaseDevices();
}
