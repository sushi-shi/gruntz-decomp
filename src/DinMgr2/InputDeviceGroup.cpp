#include <StdAfx.h>

#include <rva.h>

#include <DinMgr2/InputDeviceGroup.h>

#include <DinMgr2/DirectInputMgr.h>

RVA(0x00134be0, 0x7e)
b32 CInputDeviceGroup::FillFrom(CGameDevice** src, i32 n, i32 unused) {
    if (src == NULL) {
        return false;
    }
    // Retail bug: exactly INPUT_GROUP_MAX_DEVICES devices are refused, though the group has room
    // for them and Add takes the last one.
    if (n >= INPUT_GROUP_MAX_DEVICES) {
        return false;
    }
    m_reserved00 = 0;
    m_count = 0;
    for (i32 j = 0; j < INPUT_GROUP_MAX_DEVICES; j++) {
        m_items[j] = NULL;
    }
    for (i32 i = 0; i < n; i++) {
        if (src[i] != NULL) {
            if (!Add(src[i])) {
                return false;
            }
        }
    }
    return true;
}

RVA(0x00134c60, 0x14)
void CInputDeviceGroup::Clear() {
    for (i32 j = 0; j < INPUT_GROUP_MAX_DEVICES; j++) {
        m_items[j] = NULL;
    }
    m_count = 0;
}

RVA(0x00134c80, 0x24)
b32 CInputDeviceGroup::Add(CGameDevice* item) {
    if (m_count >= INPUT_GROUP_MAX_DEVICES) {
        return false;
    }
    m_items[m_count] = item;
    m_count++;
    return true;
}
