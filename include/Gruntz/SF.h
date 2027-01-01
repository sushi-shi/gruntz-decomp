#ifndef GRUNTZ_GRUNTZ_SF_H
#define GRUNTZ_GRUNTZ_SF_H

#include <Enums.h>
#include <Ints.h>

GZ_ENUM_CONST_BEGIN(SoundFontDevices)
    SF_MAX_DEVICES = 16
GZ_ENUM_CONST_END(SoundFontDevices)

GZ_ENUM_CONST_BEGIN(SoundFontDeviceRating)
    SF_DEVICE_RATING_UNUSABLE = 0x40
GZ_ENUM_CONST_END(SoundFontDeviceRating)

i32 SF_Init();
void SF_Term();
i32 SF_Exist();
i32 SF_Clear();
i32 SF_Load(char drive);
b32 SF_ExistFile(const char* szPath);

#endif // GRUNTZ_GRUNTZ_SF_H
