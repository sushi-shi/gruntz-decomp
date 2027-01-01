#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/SoundFont.h>

#include <Dsndmgr/SfManager.h>
#include <Gruntz/PathBuffer.h>

#include <stdio.h>
#include <string.h>

GZ_ENUM_CONST_BEGIN(SoundFontDevices)
    SF_MAX_DEVICES = 16
GZ_ENUM_CONST_END(SoundFontDevices)

GZ_ENUM_CONST_BEGIN(SoundFontDeviceRating)
    SF_DEVICE_RATING_UNUSABLE = 0x40
GZ_ENUM_CONST_END(SoundFontDeviceRating)

i32 SfDeviceInitKeys();
b32 SfFileExists(const char* szPath);

DATA(0x00213df8)
static unsigned char g_routerSysEx[12] = {
    0xf0,
    0x00,
    0x20,
    0x21,
    0x5f,
    0x00,
    0x00,
    0x00,
    0x00,
    0x00,
    0x00,
    0xf7,
};

DATA(0x0024da80)
static u16 g_sfDeviceIndex;
DATA(0x0024da84)
static DWORD g_sfCandidateSampleBytes;
DATA(0x0024da88)
static i32 g_sfManagerResult;
DATA(0x0024da90)
static char g_sfTraceBuffer[0x3c];
DATA(0x0024dacc)
static CSFMIDILocation g_sfMidiLocation;
DATA(0x0024dad0)
static CSFBufferObject g_sfBufferObject;
DATA(0x0024dae0)
static char g_sfMusic4[GRUNTZ_PATH_BUFFER_SIZE];
DATA(0x0024dbe0)
static DWORD g_staticSampleBytes;
DATA(0x0024dc28)
static char g_sfLocal4[GRUNTZ_PATH_BUFFER_SIZE];
DATA(0x0024dd28)
static u16 g_sfDeviceId;
DATA(0x0024dd30)
static char g_sfMusic[GRUNTZ_PATH_BUFFER_SIZE];
DATA(0x0024de30)
static char g_sfLocal[GRUNTZ_PATH_BUFFER_SIZE];
DATA(0x0024df30)
static CSFCapsObject g_sfCaps;
DATA(0x0024df98)
static u16 g_sfOpenAttemptsRemaining;
DATA(0x0024df9c)
static DWORD g_sfRouterId;
DATA(0x0024dfa0)
static char g_sfDir[GRUNTZ_PATH_BUFFER_SIZE];
DATA(0x0024e0a0)
static DWORD g_sfVer = 0;
DATA(0x0024e0a4)
static u16 g_sfDeviceCount = 0;
DATA(0x0024e0a8)
static HMODULE g_sfDll = NULL;
DATA(0x0024e0ac)
static SFMANAGER* g_sfManagerFactory = NULL;
DATA(0x0024e0b0)
static SFMANL100API* g_sfDevice = NULL;
DATA(0x0024e0b8)
static b32 g_sfReady = false;
DATA(0x0024e0c0)
static u8 g_sfDeviceRatings[SF_MAX_DEVICES] = {0};

RVA(0x000f8970, 0x3b4)
i32 SFManager_SelectBestDevice() {
    g_sfDll = LoadLibraryA("SFMAN32.DLL");
    if (g_sfDll == NULL) {
        return 0;
    }

    // API-forced: SFManager is an exported data table, not an exported function.
    SFMANAGER* manager = reinterpret_cast<SFMANAGER*>(GetProcAddress(g_sfDll, "SFManager"));
    g_sfManagerFactory = manager;
    if (manager == NULL) {
        FreeLibrary(g_sfDll);
        return 0;
    }
    // byte-evidenced: retail supplies its global pointer slot as the SDK DWORD output.
    // This preserves the Win32 storage alias, not portable C++ typed access.
    g_sfManagerResult =
        manager->SF_QueryInterface(ID_SFMANL100API, reinterpret_cast<PDWORD>(&g_sfDevice));
    if (g_sfManagerResult != 0) {
        FreeLibrary(g_sfDll);
        return 0;
    }

    g_sfDevice->SF_GetNumDevs(&g_sfDeviceCount);
    if (g_sfDeviceCount == 0) {
        return 0;
    }

    for (g_sfDeviceIndex = 0; g_sfDeviceIndex < g_sfDeviceCount; g_sfDeviceIndex++) {
        memset(&g_sfCaps, 0, sizeof(g_sfCaps));
        g_sfCaps.m_SizeOf = sizeof(g_sfCaps);
        g_sfDevice->SF_GetDevCaps(g_sfDeviceIndex, &g_sfCaps);
        sprintf(g_sfTraceBuffer, "Querying %s ", g_sfCaps.m_DevName);
        if (!(g_sfCaps.m_DevCaps & 0x40000000)) {
            if (!(g_sfCaps.m_DevCaps & 0x80000000)) {
                g_sfDevice->SF_Open(g_sfDeviceIndex);
                g_sfDevice->SF_QueryStaticSampleMemorySize(
                    g_sfDeviceIndex,
                    &g_staticSampleBytes,
                    &g_sfCandidateSampleBytes
                );
                u8 r = static_cast<u8>(((g_sfCandidateSampleBytes >> 0x13) + 0x40));
                g_sfDeviceRatings[g_sfDeviceIndex] = r;
                if (r == SF_DEVICE_RATING_UNUSABLE) {
                    g_sfDeviceRatings[g_sfDeviceIndex] = 0;
                }
                g_sfDevice->SF_Close(g_sfDeviceIndex);
            } else {
                g_sfDeviceRatings[g_sfDeviceIndex] = 0x80;
            }
        } else {
            g_sfDeviceRatings[g_sfDeviceIndex] = 0x20;
        }
    }

    g_sfOpenAttemptsRemaining = g_sfDeviceCount;
    if (g_sfDeviceCount > 0) {
        do {
            g_sfDeviceId = 0;
            sprintf(g_sfTraceBuffer, "Device 0's rating is %d", g_sfDeviceRatings[0] & 0xff);
            g_sfOpenAttemptsRemaining--;
            for (g_sfDeviceIndex = 1; g_sfDeviceIndex < g_sfDeviceCount; g_sfDeviceIndex++) {
                if (g_sfDeviceRatings[g_sfDeviceIndex] > g_sfDeviceRatings[g_sfDeviceId]) {
                    g_sfDeviceId = g_sfDeviceIndex;
                    sprintf(
                        g_sfTraceBuffer,
                        "Device %d's rating is %d",
                        g_sfDeviceIndex,
                        g_sfDeviceRatings[g_sfDeviceIndex] & 0xff
                    );
                }
            }
            sprintf(g_sfTraceBuffer, "Best Device number is %d", g_sfDeviceId);
            if (g_sfDevice->SF_Open(g_sfDeviceId) != 0) {
                g_sfDeviceRatings[g_sfDeviceId] = 0;
            } else {
                g_sfOpenAttemptsRemaining = 0;
            }
        } while (g_sfOpenAttemptsRemaining > 0);
    }

    if (g_sfDeviceRatings[g_sfDeviceId] == 0) {
        FreeLibrary(g_sfDll);
        return 0;
    }

    memset(&g_sfCaps, 0, sizeof(g_sfCaps));
    g_sfCaps.m_SizeOf = sizeof(g_sfCaps);
    g_sfDevice->SF_GetDevCaps(g_sfDeviceId, &g_sfCaps);
    if (!(g_sfCaps.m_DevCaps & 0x80000000)) {
        g_sfDevice->SF_QueryStaticSampleMemorySize(g_sfDeviceId, &g_staticSampleBytes, &g_sfVer);
    } else {
        g_sfVer = static_cast<DWORD>(-1);
    }
    g_sfDevice->SF_GetRouterID(g_sfDeviceId, &g_sfRouterId);
    DWORD v = g_sfRouterId;
    g_routerSysEx[7] = static_cast<unsigned char>((v & 0x7f));
    g_routerSysEx[8] = static_cast<unsigned char>(((v >> 8) & 0x7f));
    g_routerSysEx[9] = static_cast<unsigned char>(((v >> 0x10) & 0x7f));
    g_routerSysEx[10] = static_cast<unsigned char>(((v >> 0x18) & 0x7f));
    g_sfReady = true;
    return 1;
}

RVA(0x000f8e20, 0x56)
void CloseSoundFontDevice() {
    if (g_sfReady != false && g_sfDevice != NULL && g_sfDeviceCount != 0) {
        SfDeviceInitKeys();
        g_sfDevice->SF_Close(g_sfDeviceId);
        FreeLibrary(g_sfDll);
        g_sfDll = NULL;
        g_sfReady = false;
    }
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x000f8ea0, 0x6)
i32 SoundFontDeviceReady() {
    return g_sfReady;
}

RVA(0x000f8ec0, 0x50)
i32 SfDeviceInitKeys() {
    if (g_sfReady == false) {
        return 0;
    }
    g_sfMidiLocation.m_PresetIndex = 0;
    for (i32 i = 1; i <= 0x7f; i++) {
        g_sfMidiLocation.m_BankIndex = static_cast<WORD>(i);

        g_sfDevice->SF_ClearLoadedBank(g_sfDeviceId, &g_sfMidiLocation);
    }
    g_sfMidiLocation.m_BankIndex = 1;
    return 1;
}

RVA(0x000f8f30, 0x160)
i32 BuildSoundFontPath(char drive) {
    if (g_sfReady == false) {
        return 0;
    }

    GetCurrentDirectoryA(GRUNTZ_PATH_BUFFER_MAX_CHARS, g_sfDir);
    int len = static_cast<int>(strlen(g_sfDir));
    if (len > 0 && g_sfDir[len - 1] == '\\') {
        g_sfDir[len - 1] = '\0';
    }
    sprintf(g_sfLocal4, "%s\\Gruntz4.SF2", g_sfDir);
    sprintf(g_sfLocal, "%s\\Gruntz.SF2", g_sfDir);
    sprintf(g_sfMusic4, "%c:\\MUSIC\\Gruntz4.SF2", drive);
    sprintf(g_sfMusic, "%c:\\MUSIC\\Gruntz.SF2", drive);
    SfDeviceInitKeys();

    g_sfMidiLocation.m_BankIndex = 1;
    g_sfMidiLocation.m_PresetIndex = 0;
    g_sfBufferObject.m_Size = 0x80;
    g_sfBufferObject.m_Flag = 0;
    int hiVer = 0;
    i32 res = 0x6b;
    if (g_sfVer >= 0x37115c) {
        hiVer = 1;
    }
    g_sfBufferObject.m_Buffer = hiVer ? g_sfLocal4 : g_sfLocal;
    if (SfFileExists(g_sfBufferObject.m_Buffer)) {
        res = g_sfDevice->SF_LoadBank(g_sfDeviceId, &g_sfMidiLocation, &g_sfBufferObject);
    }
    if (res != 0) {
        g_sfBufferObject.m_Buffer = hiVer ? g_sfMusic4 : g_sfMusic;
        res = g_sfDevice->SF_LoadBank(g_sfDeviceId, &g_sfMidiLocation, &g_sfBufferObject);
    }
    return res == 0;
}

RVA(0x000f90f0, 0x45)
b32 SfFileExists(const char* szPath) {
    OFSTRUCT of;

    if (!szPath) {
        return false;
    }
    if (!*szPath) {
        return false;
    }
    return OpenFile(szPath, &of, OF_EXIST) != HFILE_ERROR;
}
