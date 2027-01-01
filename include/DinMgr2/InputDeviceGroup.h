#ifndef DINMGR2_INPUTDEVICEGROUP_H
#define DINMGR2_INPUTDEVICEGROUP_H

#include <Enums.h>

class CGameDevice;

GZ_ENUM_CONST_BEGIN(InputDeviceGroupSize)
    INPUT_GROUP_MAX_DEVICES = 32
GZ_ENUM_CONST_END(InputDeviceGroupSize)

class CInputDeviceGroup {
public:
    CInputDeviceGroup() : m_unused(0), m_count(0) {}

    void Clear();
    b32 FillFrom(CGameDevice** src, i32 n, i32 unused);
    b32 Add(CGameDevice* item);

    void Poll();
    b32 IsPressed(u32 buttons) const;
    void ResetState();
    i32 GetCount() const {
        return m_count;
    }
    CGameDevice* GetAt(i32 index) const {
        return m_items[index];
    }
    CGameDevice** GetData() {
        return m_items;
    }

    i32 m_unused;
    i32 m_count;
    CGameDevice* m_items[INPUT_GROUP_MAX_DEVICES];
};

#endif // DINMGR2_INPUTDEVICEGROUP_H
