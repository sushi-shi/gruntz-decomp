#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/WinAPICdRom.h>

#include <RegMgr/RegMgr.h>

#include <stdio.h>

DATA(0x0022b25c)
char g_cdDriveLetter;

RVA(0x0001fd50, 0xf)
b32 CD_ExistGame() {
    char cdDrive = CD_GetDriveLetterWithGame();
    return cdDrive != 0;
}

RVA(0x0001fd70, 0x45)
b32 CD_ExistFile(const char* szPath) {
    OFSTRUCT of;

    if (!szPath) {
        return false;
    }
    if (!*szPath) {
        return false;
    }
    return OpenFile(szPath, &of, OF_EXIST) != HFILE_ERROR;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0001fde0, 0x189)
char CD_GetDriveLetter() {
    DWORD bufsize;
    char sDrive[32];
    char drivePath[32];
    char sDir[256];
    CRegMgr reg;
    char cdDrive;
    i32 i;

    if (reg.Init("Monolith Productions", "Gruntz", "1.0", NULL, HKEY_LOCAL_MACHINE, NULL)) {
        bufsize = 30;
        sDrive[0] = '\0';
        if (reg.Get("CdRom Drive", sDrive, bufsize, NULL) && sDrive[0] > 20) {
            cdDrive = sDrive[0];
            sprintf(drivePath, "%c:\\", cdDrive);
            if (GetDriveTypeA(drivePath) == DRIVE_CDROM) {
                return cdDrive;
            }
        }
    }

    GetCurrentDirectoryA(255, sDir);
    sDir[3] = '\0';
    if (GetDriveTypeA(sDir) == DRIVE_CDROM) {
        cdDrive = sDir[0];
        return cdDrive;
    }

    cdDrive = 'A';
    for (i = 0; i < 26; i++) {
        sprintf(sDir, "%c:\\", cdDrive);
        if (GetDriveTypeA(sDir) == DRIVE_CDROM) {
            return cdDrive;
        }
        cdDrive++;
    }
    return 0;
}

RVA(0x0001ffe0, 0x192)
char CD_GetDriveLetterWithGame() {
    if (g_cdDriveLetter != 0) {
        return g_cdDriveLetter;
    }

    DWORD bufsize;
    char sDrive[32];
    char drivePath[32];
    char exePath[256];
    CRegMgr reg;
    char sDir[256];
    char cdDrive;

    if (reg.Init("Monolith Productions", "Gruntz", "1.0", NULL, HKEY_LOCAL_MACHINE, NULL)) {
        bufsize = 30;
        sDrive[0] = '\0';
        if (reg.Get("CdRom Drive", sDrive, bufsize, NULL) && sDrive[0] > 20) {
            cdDrive = sDrive[0];
            sprintf(drivePath, "%c:\\", cdDrive);
            if (GetDriveTypeA(drivePath) == DRIVE_CDROM) {
                sprintf(exePath, "%c:\\GAME\\GRUNTZ.EXE", cdDrive);
                if (CD_ExistFile(exePath)) {
                    g_cdDriveLetter = cdDrive;
                    return cdDrive;
                }
            }
        }
    }

    for (cdDrive = 'A'; cdDrive <= 'Z'; cdDrive++) {
        sprintf(sDir, "%c:\\", cdDrive);
        if (GetDriveTypeA(sDir) == DRIVE_CDROM) {
            sprintf(exePath, "%c:\\GAME\\GRUNTZ.EXE", cdDrive);
            if (CD_ExistFile(exePath)) {
                g_cdDriveLetter = cdDrive;
                return cdDrive;
            }
        }
    }
    return 0;
}

RVA_COMPGEN(0x000201f0, 0x5, ??1CRegMgr@@QAE@XZ)
