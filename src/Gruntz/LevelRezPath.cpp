#include <StdAfx.h>

#include <rva.h>

#include <Enums.h>
#include <Gruntz/FileStream.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/LevelArea.h>
#include <Rez/RezArchive.h>
#include <Rez/RezArchiveEntry.h>
#include <Rez/RezTypeTag.h>
#include <Wwd/WwdFile.h>

#include <stdio.h>
#include <string.h>

// @early-stop
RVA(0x00093d40, 0x473)

i32 CGruntzMgr::ResolveLevelChecksum(
    b32 useDirectLevelReference,
    b32 isBattlez,
    b32 isCustom,
    i32 levelId,
    CString levelName
) {
    if (isCustom != false) {
        WwdHeader buf;
        CFile file;
        CString path;
        if (useDirectLevelReference == false && isBattlez == false) {
            path = "custom\\" + levelName;
        } else {
            path = levelName;
        }
        if (file.Open(path, CFile::modeRead, NULL)) {
            if (file.GetLength() < sizeof(buf)) {
                file.Close();
            } else {
                file.Read(&buf, sizeof(buf));
                file.Close();
                return buf.m_checksum;
            }
        }
        return 0;
    }

    if (useDirectLevelReference == false) {
        if (isBattlez != false) {
            WwdHeader buf;
            CRezDir* node = m_resourceArchive->GetDirFromPath("GAME_BATTLEZ");
            if (node == NULL) {
                return 0;
            }
            CRezItm* sub = node->GetRez(levelName, REZ_TAG_WWD);
            if (sub == NULL) {
                return 0;
            }
            u8* parsed = sub->Load();
            if (parsed == NULL) {
                return 0;
            }
            memcpy(&buf, parsed, sizeof(buf));
            sub->UnLoad();
            return buf.m_checksum;
        } else {
            WwdHeader buf;
            CRezDir* node = m_resourceArchive->GetDirFromPath("GAME_MULTI");
            if (node == NULL) {
                return 0;
            }
            CRezItm* sub = node->GetRez(levelName, REZ_TAG_WWD);
            if (sub == NULL) {
                return 0;
            }
            u8* parsed = sub->Load();
            if (parsed == NULL) {
                return 0;
            }
            memcpy(&buf, parsed, sizeof(buf));
            sub->UnLoad();
            return buf.m_checksum;
        }
    } else {
        WwdHeader buf;
        char scratch[32];
        sprintf(scratch, "AREA%i_WORLDZ", IDX(LevelAreaForLevel(levelId)));
        CRezDir* node = m_resourceArchive->GetDirFromPath(scratch);
        if (node == NULL) {
            return 0;
        }
        if (levelId > 0x24) {
            sprintf(scratch, "TRAINING%i", levelId % 0x24);
        } else {
            sprintf(scratch, "LEVEL%i", levelId);
        }
        CRezItm* sub = node->GetRez(scratch, REZ_TAG_WWD);
        if (sub == NULL) {
            return 0;
        }
        u8* parsed = sub->Load();
        if (parsed == NULL) {
            return 0;
        }
        memcpy(&buf, parsed, sizeof(buf));
        sub->UnLoad();
        return buf.m_checksum;
    }
}

DATA(0x00245510)
FILE* g_logFile;

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x000942e0, 0x18)
void OpenDebugLog() {
    g_logFile = fopen("c:\\foo.log", "wb");
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00094310, 0x1d)
void CloseDebugLog() {
    if (g_logFile != NULL) {
        fclose(g_logFile);
        g_logFile = NULL;
    }
}
