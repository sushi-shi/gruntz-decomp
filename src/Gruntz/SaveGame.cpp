#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/SaveGame.h>

#include <DDrawMgr/ColorDepth.h>
#include <DDrawMgr/DDrawSubMgrPages.h>
#include <Enums.h>
#include <Gruntz/ChainForward.h>
#include <Gruntz/CheatMgr.h>
#include <Gruntz/FontConfig.h>
#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/Play.h>
#include <Gruntz/QuestLevel.h>
#include <Image/Image.h>
#include <Io/GameSave.h>
#include <RegMgr/RegMgr.h>
#include <Wap32/ScreenGeometry.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const u32 s_campaignCompleteMagic = 0x42a;

RVA(0x000e4b60, 0x158)
b32 CSaveGame::InitializeSaveDirectory(const char* saveDirectory) {
    if (saveDirectory == NULL) {
        return false;
    }
    m_saveDirectory = saveDirectory;
    m_progressFilePath = m_saveDirectory + "Gruntz.sav";
    memset(&m_progress, 0, sizeof(m_progress));
    Init();
    Load();
    for (i32 i = 0; i < SAVE_SLOT_COUNT; i++) {
        SaveSlot* slot = GetSlot(i);
        if (slot != NULL) {
            char numbuf[16];
            itoa(i + 1, numbuf, 10);
            wsprintfA(slot->m_savePath, m_saveDirectory + "Slot" + numbuf + ".sav");
        }
    }
    return true;
}

RVA(0x000e4d20, 0x12)
void CSaveGame::Reset() {
    Init();
    m_progressFilePath.Empty();
}

RVA(0x000e4d50, 0x2f)
void CSaveGame::Init() {
    m_progress.m_maxLevel = QUESTLEVEL_TRAINING_FIRST;
    for (i32 i = 0; i < SAVE_SLOT_COUNT; i++) {
        SaveSlot* slot = GetSlot(i);
        if (slot != NULL) {
            memset(slot, 0, sizeof(SaveSlot));
        }
    }
}

RVA(0x000e4d90, 0xcc)
b32 CSaveGame::Load() {
    CFile file;
    if (!file.Open(m_progressFilePath, CFile::modeRead, NULL)) {
        return false;
    }
    file.Read(&m_progress, sizeof(m_progress));
    file.Read(m_slots, sizeof(m_slots));
    file.Close();
    if (!DecodeSlots()) {
        Init();
    }
    return true;
}

RVA(0x000e4ea0, 0x18c)
b32 CSaveGame::Save(char* savePath, i32 messageId) {
    CWaitCursor wait;
    CFile file;
    if (!file.Open(m_progressFilePath, CFile::modeCreate, NULL)) {
        return false;
    }
    file.Close();
    if (!file.Open(m_progressFilePath, CFile::modeWrite, NULL)) {
        return false;
    }
    EncodeSlots();
    file.Write(&m_progress, sizeof(m_progress));
    file.Write(m_slots, sizeof(m_slots));
    file.Close();
    DecodeSlots();
    if (savePath != NULL) {
        CPlay* state = static_cast<CPlay*>(g_gameReg->GetCurrentState());
        g_gameReg->World()->GetDisplayBuffers()->CopyFrontToOverlay();
        state->DrawSaveMessage(messageId);
        if (!SaveGame(g_gameReg, savePath)) {
            return false;
        }
        if (!SaveOverlayBufferShot(
                g_gameReg->m_settings,
                g_gameReg,
                SCREEN_HALF_W_PX,
                SCREEN_HALF_H_PX,
                savePath,
                true
            )) {
            return false;
        }
    }
    return true;
}

RVA(0x000e50a0, 0x3e)
b32 CSaveGame::EncodeSlots() {
    i32 sum = 0;
    for (i32 i = 0; i < SAVE_SLOT_COUNT; i++) {
        sum += Encode(GetSlot(i));
    }
    m_progress.m_header[0] = 0;
    m_progress.m_header[1] = 1;
    m_progress.m_header[SAVE_HEADER_CHECKSUM] = sum;
    m_progress.m_header[3] = 0;
    return true;
}

RVA(0x000e50f0, 0x2f)
b32 CSaveGame::DecodeSlots() {
    i32 sum = 0;
    for (i32 i = 0; i < SAVE_SLOT_COUNT; i++) {
        sum += Decode(GetSlot(i));
    }
    return m_progress.m_header[SAVE_HEADER_CHECKSUM] == sum;
}

RVA(0x000e5130, 0x78)
b32 CSaveGame::InitializeNamedSlot(SaveSlot* slot, const char* name, CGruntzMgr* mgr) {
    if (slot == NULL) {
        return false;
    }
    if (mgr == NULL) {
        return false;
    }
    slot->m_flags = SAVESLOT_PRESENT;
    slot->m_levelId = static_cast<CPlay*>(mgr->GetCurrentState())->m_levelIndex;
    slot->m_count = 0;
    slot->m_active = true;
    if (mgr->CheatMgr()->HasUsedCheats()) {
        slot->m_flags = SAVESLOT_PRESENT | SAVESLOT_CHEATS_USED;
    }
    strncpy(slot->m_name, name, sizeof(slot->m_name) - 1);
    slot->m_levelChecksum = ComputeLevelChecksum(slot);
    return true;
}

RVA(0x000e51d0, 0x49)
b32 CSaveGame::CopySlot(SaveSlot* dst, const SaveSlot* src) {
    if (dst == NULL) {
        return false;
    }
    if (src == NULL) {
        return false;
    }
    dst->m_flags = src->m_flags;
    dst->m_levelId = src->m_levelId;
    dst->m_count = src->m_count;
    dst->m_active = src->m_active;
    dst->m_levelChecksum = src->m_levelChecksum;
    dst->m_levelChecksum = ComputeLevelChecksum(dst);
    return true;
}

RVA(0x000e5240, 0x54)
b32 CSaveGame::InitializeLevelSlot(SaveSlot* slot, i32 levelId, CGruntzMgr* mgr) {
    if (slot == NULL) {
        return false;
    }
    if (mgr == NULL) {
        return false;
    }
    slot->m_flags = SAVESLOT_PRESENT;
    slot->m_levelId = levelId;
    slot->m_count = 0;
    if (mgr->CheatMgr()->HasUsedCheats()) {
        slot->m_flags = SAVESLOT_PRESENT | SAVESLOT_CHEATS_USED;
    }
    slot->m_levelChecksum = ComputeLevelChecksum(slot);
    return true;
}

RVA(0x000e52c0, 0x99)
b32 CSaveGame::VerifySlot(SaveSlot* slot) {
    if (slot == NULL) {
        return false;
    }
    b32 isBattlez = slot->m_isBattlez;
    b32 isCustom = slot->m_isCustom;
    const char* levelName = (!isBattlez && !isCustom) ? "" : slot->m_levelName;
    i32 checksum = g_gameReg->ResolveLevelChecksum(
        !isBattlez,
        isBattlez,
        isCustom,
        slot->m_levelId,
        CString(levelName)
    );
    if (checksum == 0) {
        g_gameReg->ShowModalMessage(
            "The level that this game was saved on does not exist!\n\nThis "
            "saved game cannot be loaded and should be deleted."
        );
        return false;
    }
    if (slot->m_levelChecksum != checksum) {
        g_gameReg->ShowModalMessage(
            "The level that this game was saved on has changed!\n\nThis "
            "saved game cannot be loaded and should be deleted."
        );
        return false;
    }
    return true;
}

RVA(0x000e5390, 0x59)
i32 CSaveGame::ComputeLevelChecksum(SaveSlot* slot) {
    if (slot == NULL) {
        return 0;
    }
    b32 isBattlez = slot->m_isBattlez;
    b32 isCustom = slot->m_isCustom;
    const char* levelName = (!isBattlez && !isCustom) ? "" : slot->m_levelName;

    return g_gameReg->ResolveLevelChecksum(
        !isBattlez,
        isBattlez,
        isCustom,
        slot->m_levelId,
        CString(levelName)
    );
}

RVA(0x000e5410, 0x3d)
i32 CSaveGame::Encode(void* slot) {
    if (slot == NULL) {
        return 0;
    }
    u8* bytes = static_cast<u8*>(slot);
    i32 sum = 0;
    for (i32 i = 0; i < sizeof(SaveSlot); i++) {
        u8 value = bytes[i];
        sum += value * i;
        bytes[i] = value ^ i;
    }
    return sum;
}

RVA(0x000e5460, 0x3f)
i32 CSaveGame::Decode(void* slot) {
    if (slot == NULL) {
        return 0;
    }
    u8* bytes = static_cast<u8*>(slot);
    i32 sum = 0;
    for (i32 i = 0; i < sizeof(SaveSlot); i++) {
        u8 value = bytes[i] ^ i;
        bytes[i] = value;
        sum += value * i;
    }
    return sum;
}

RVA(0x000e54b0, 0x1f)
SaveSlot* CSaveGame::GetSlot(i32 index) {
    if (index < 0 || index >= SAVE_SLOT_COUNT) {
        return NULL;
    }
    return &m_slots[index];
}

RVA(0x000e54e0, 0x25)
b32 CSaveGame::InitializeNamedSlotAt(i32 index, const char* name, CGruntzMgr* mgr) {
    return InitializeNamedSlot(GetSlot(index), name, mgr);
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x000e5520, 0x20)
b32 CSaveGame::CopySlotAt(i32 index, const SaveSlot* src) {
    return CopySlot(GetSlot(index), src);
}

RVA(0x000e5550, 0x9a)
b32 CSaveGame::DeleteSlot(SaveSlot* slot) {
    if (slot == NULL) {
        return false;
    }
    CFile file;
    if (file.Open(slot->m_savePath, CFile::modeRead, NULL)) {
        file.Close();
        CFile::Remove(slot->m_savePath);
    }
    slot->m_flags = SAVESLOT_EMPTY;
    return true;
}

RVA(0x000e5620, 0x27)
void CSaveGame::SetMaxLevel(QuestLevel level) {
    if ((level < QUESTLEVEL_CAMPAIGN_END
         && (level > m_progress.m_maxLevel || m_progress.m_maxLevel > QUESTLEVEL_LAST))
        || (m_progress.m_maxLevel > QUESTLEVEL_LAST && level > m_progress.m_maxLevel)) {
        m_progress.m_maxLevel = level;
    }
}

RVA(0x000e5660, 0x1e)
void CSaveGame::SetCurLevel(QuestLevel level) {
    if (level >= QUESTLEVEL_CAMPAIGN_END) {
        return;
    }
    if (level <= m_progress.m_completedLevel) {
        return;
    }
    m_progress.m_completedLevel = level;
    if (level == QUESTLEVEL_CAMPAIGN_LAST) {
        SetMagic();
    }
}

RVA(0x000e5690, 0xf)
b32 CSaveGame::CheckMagic() {
    return m_progress.m_campaignCompleteMagic == s_campaignCompleteMagic;
}

RVA(0x000e56b0, 0x8)
void CSaveGame::SetMagic() {
    m_progress.m_campaignCompleteMagic = s_campaignCompleteMagic;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x000e56d0, 0x16)
b32 CSaveGame::TempFileExistsAt(i32 index) {
    return TempFileExists(GetSlot(index));
}

RVA(0x000e5700, 0x9e)
b32 TempFileExists(SaveSlot* slot) {
    if (slot != NULL && (slot->m_flags & SAVESLOT_PRESENT)) {
        CFile file;
        if (file.Open(slot->m_savePath, CFile::modeRead, NULL)) {
            file.Close();
            return true;
        }
    }
    return false;
}

// @identity-TODO SlotCheatsUsed: `ret 4` proves one callee-popped pointer, but
// not whether the original was a member, nor its name.
// @early-stop
// Retail loads the whole flag dword and masks it to a byte before the shift.
// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x000e57d0, 0x1a)
b32 __stdcall SlotCheatsUsed(SaveSlot* slot) {
    if (slot == NULL) {
        return false;
    }
    return (slot->m_flags & SAVESLOT_CHEATS_USED) != 0;
}
