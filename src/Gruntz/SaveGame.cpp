#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/SaveGame.h>

#include <DDrawMgr/ColorDepth.h>
#include <DDrawMgr/DDrawSubMgrPages.h>
#include <DibMgr/DibMgr.h>
#include <Enums.h>
#include <Gruntz/ChainForward.h>
#include <Gruntz/CheatMgr.h>
#include <Gruntz/FontConfig.h>
#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/Play.h>
#include <Gruntz/QuestLevel.h>
#include <Gruntz/SaveSlotCtrlId.h>
#include <Image/Image.h>
#include <Io/GameSave.h>
#include <MsgParam.h>
#include <RegMgr/RegMgr.h>
#include <Wap32/ScreenGeometry.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

DATA(0x00213a9c)
i32 g_savedMenuCmd = -1;
DATA(0x0024c814)
CDibMgr* g_previewMgr;
DATA(0x0024c864)
SaveSlot* g_slotState;
DATA(0x0024c868)
CDib* g_previewImage;
DATA(0x0024c86c)
CSaveGame* g_saveDlgSink = NULL;

static const u32 s_saveProgressMagic = 0x42a;

RVA(0x000e4b60, 0x158)
i32 CSaveGame::InitializeSaveDirectory(const char* saveDirectory) {
    if (saveDirectory == NULL) {
        return 0;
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
    return 1;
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
        SaveSlot* p = GetSlot(i);
        if (p != NULL) {
            memset(p, 0, sizeof(SaveSlot));
        }
    }
}

RVA(0x000e4d90, 0xcc)
i32 CSaveGame::Load() {
    CFile file;
    if (!file.Open(m_progressFilePath, CFile::modeRead, NULL)) {
        return 0;
    }
    file.Read(&m_progress, sizeof(m_progress));
    file.Read(m_slots, sizeof(m_slots));
    file.Close();
    if (!Verify()) {
        Init();
    }
    return 1;
}

RVA(0x000e4ea0, 0x18c)
i32 CSaveGame::Save(char* screenshotPath, i32 messageId) {
    CWaitCursor wait;
    CFile file;
    if (!file.Open(m_progressFilePath, CFile::modeCreate, NULL)) {
        return 0;
    }
    file.Close();
    if (!file.Open(m_progressFilePath, CFile::modeWrite, NULL)) {
        return 0;
    }
    ComputeAll();
    file.Write(&m_progress, sizeof(m_progress));
    file.Write(m_slots, sizeof(m_slots));
    file.Close();
    Verify();
    if (screenshotPath != NULL) {
        CPlay* state = static_cast<CPlay*>(g_gameReg->GetCurrentState());
        g_gameReg->World()->GetDisplayBuffers()->CopyFrontToOverlay();
        state->DrawSaveMessage(messageId);
        if (!SaveGame(g_gameReg, screenshotPath)) {
            return 0;
        }
        if (!SaveOverlayBufferShot(
                g_gameReg->m_settings,
                g_gameReg,
                SCREEN_HALF_W_PX,
                SCREEN_HALF_H_PX,
                screenshotPath,
                1
            )) {
            return 0;
        }
    }
    return 1;
}

RVA(0x000e50a0, 0x3e)
i32 CSaveGame::ComputeAll() {
    i32 sum = 0;
    for (i32 i = 0; i < SAVE_SLOT_COUNT; i++) {
        // Byte-forced checksum view.

        sum += Encode(reinterpret_cast<u8*>(GetSlot(i)));
    }
    m_progress.m_header[0] = 0;
    m_progress.m_header[1] = 1;
    m_progress.m_header[2] = sum;
    m_progress.m_header[3] = 0;
    return 1;
}

RVA(0x000e50f0, 0x2f)
i32 CSaveGame::Verify() {
    i32 sum = 0;
    for (i32 i = 0; i < SAVE_SLOT_COUNT; i++) {
        // Byte-forced checksum view.
        sum += Decode(reinterpret_cast<u8*>(GetSlot(i)));
    }
    return m_progress.m_header[2] == sum;
}

RVA(0x000e5130, 0x78)
i32 CSaveGame::InitializeNamedSlot(SaveSlot* dst, const char* name, CGruntzMgr* reg) {
    if (dst == NULL) {
        return 0;
    }
    if (reg == NULL) {
        return 0;
    }
    dst->m_type = SAVESLOT_PRESENT;
    dst->m_levelId = (static_cast<CPlay*>(reg->GetCurrentState()))->m_levelIndex;
    dst->m_count = 0;
    dst->m_active = true;
    if (reg->CheatMgr()->HasUsedCheats() != false) {
        dst->m_type = SAVESLOT_PRESENT | SAVESLOT_CHEATS_USED;
    }
    strncpy(dst->m_name, name, sizeof(dst->m_name) - 1);
    dst->m_checksum = Register(dst);
    return 1;
}

RVA(0x000e51d0, 0x49)
i32 CSaveGame::CopySlot(SaveSlot* dst, const SaveSlot* src) {
    if (dst == NULL) {
        return 0;
    }
    if (src == NULL) {
        return 0;
    }
    dst->m_type = src->m_type;
    dst->m_levelId = src->m_levelId;
    dst->m_count = src->m_count;
    dst->m_active = src->m_active;
    dst->m_checksum = src->m_checksum;
    dst->m_checksum = Register(dst);
    return 1;
}

RVA(0x000e5240, 0x54)
i32 CSaveGame::InitializeLevelSlot(SaveSlot* dst, i32 levelId, CGruntzMgr* mgr) {
    if (dst == NULL) {
        return 0;
    }
    if (mgr == NULL) {
        return 0;
    }
    dst->m_type = SAVESLOT_PRESENT;
    dst->m_levelId = levelId;
    dst->m_count = 0;
    if (mgr->CheatMgr()->HasUsedCheats() != false) {
        dst->m_type = SAVESLOT_PRESENT | SAVESLOT_CHEATS_USED;
    }
    dst->m_checksum = Register(dst);
    return 1;
}

RVA(0x000e52c0, 0x99)
i32 CSaveGame::VerifySlot(SaveSlot* slot) {
    if (slot == NULL) {
        return 0;
    }
    b32 isBattlez = slot->m_isBattlez;
    b32 isCustom = slot->m_isCustom;
    const char* name = (isBattlez == false && isCustom == false) ? "" : slot->m_levelName;
    i32 r = g_gameReg->ResolveLevelChecksum(
        isBattlez == false,
        isBattlez,
        isCustom,
        slot->m_levelId,
        CString(name)
    );
    if (r == 0) {
        g_gameReg->ShowModalMessage(
            "The level that this game was saved on does not exist!\n\nThis "
            "saved game cannot be loaded and should be deleted."
        );
        return 0;
    }
    if (slot->m_checksum != r) {
        g_gameReg->ShowModalMessage(
            "The level that this game was saved on has changed!\n\nThis "
            "saved game cannot be loaded and should be deleted."
        );
        return 0;
    }
    return 1;
}

RVA(0x000e5390, 0x59)
i32 CSaveGame::Register(SaveSlot* slot) {
    if (slot == NULL) {
        return 0;
    }
    b32 isBattlez = slot->m_isBattlez;
    b32 isCustom = slot->m_isCustom;
    const char* name = (isBattlez == false && isCustom == false) ? "" : slot->m_levelName;

    return g_gameReg->ResolveLevelChecksum(
        isBattlez == false,
        isBattlez,
        isCustom,
        slot->m_levelId,
        CString(name)
    );
}

RVA(0x000e5410, 0x3d)
i32 CSaveGame::Encode(u8* buf) {
    if (buf == NULL) {
        return 0;
    }
    i32 acc = 0;
    for (u32 i = 0; i < sizeof(SaveSlot); i++) {
        u8 t = buf[i];
        acc += static_cast<i32>((t & 0xff)) * static_cast<i32>(i);
        buf[i] = static_cast<u8>((t ^ i));
    }
    return acc;
}

RVA(0x000e5460, 0x3f)
i32 CSaveGame::Decode(u8* buf) {
    if (buf == NULL) {
        return 0;
    }
    i32 acc = 0;
    for (u32 i = 0; i < sizeof(SaveSlot); i++) {
        u8 t = static_cast<u8>((i ^ buf[i]));
        buf[i] = t;
        acc += static_cast<i32>((t & 0xff)) * static_cast<i32>(i);
    }
    return acc;
}

RVA(0x000e54b0, 0x1f)
SaveSlot* CSaveGame::GetSlot(i32 i) {
    if (i < 0 || i >= SAVE_SLOT_COUNT) {
        return NULL;
    }
    return &m_slots[i];
}

RVA(0x000e54e0, 0x25)
i32 CSaveGame::InitializeNamedSlotAt(i32 index, const char* name, CGruntzMgr* mgr) {

    return InitializeNamedSlot(GetSlot(index), name, mgr);
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x000e5520, 0x20)
i32 CSaveGame::StoreSlot(i32 idx, const SaveSlot* src) {
    return CopySlot(GetSlot(idx), src);
}

RVA(0x000e5550, 0x9a)
i32 CSaveGame::CloseTempFile(SaveSlot* p) {
    if (p == NULL) {
        return 0;
    }
    CFile file;
    if (file.Open(p->m_savePath, CFile::modeRead, NULL)) {
        file.Close();
        CFile::Remove(p->m_savePath);
    }
    p->m_type = SAVESLOT_EMPTY;
    return 1;
}

RVA(0x000e5620, 0x27)
void CSaveGame::SetMaxLevel(QuestLevel v) {
    if ((v < QUESTLEVEL_CAMPAIGN_END
         && (static_cast<u32>(IDX(v)) > static_cast<u32>(IDX(m_progress.m_maxLevel))
             || static_cast<u32>(IDX(m_progress.m_maxLevel)) > IDX(QUESTLEVEL_LAST)))
        || (static_cast<u32>(IDX(m_progress.m_maxLevel)) > IDX(QUESTLEVEL_LAST)
            && static_cast<u32>(IDX(v)) > static_cast<u32>(IDX(m_progress.m_maxLevel)))) {
        m_progress.m_maxLevel = v;
    }
}

RVA(0x000e5660, 0x1e)
void CSaveGame::SetCurLevel(QuestLevel v) {
    if (v >= QUESTLEVEL_CAMPAIGN_END) {
        return;
    }
    if (v <= m_progress.m_curLevel) {
        return;
    }
    m_progress.m_curLevel = v;
    if (v == QUESTLEVEL_CAMPAIGN_LAST) {
        SetMagic();
    }
}

RVA(0x000e5690, 0xf)
i32 CSaveGame::CheckMagic() {
    i32 v = m_progress.m_magic;
    return v == s_saveProgressMagic;
}

RVA(0x000e56b0, 0x8)
void CSaveGame::SetMagic() {
    m_progress.m_magic = s_saveProgressMagic;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x000e56d0, 0x16)
i32 CSaveGame::TempFileExistsAt(i32 index) {
    return TempFileExists(GetSlot(index));
}

RVA(0x000e5700, 0x9e)
int TempFileExists(SaveSlot* p) {
    if (p != NULL && (p->m_type & SAVESLOT_PRESENT)) {
        CFile file;
        if (file.Open(p->m_savePath, CFile::modeRead, NULL)) {
            file.Close();
            return 1;
        }
    }
    return 0;
}

// @identity-TODO SlotCheatsUsed - SaveGame.cpp ownership follows from its place
// behind TempFileExists and from its incremental-link thunk, which proves an
// external symbol. `ret 4` proves one callee-popped pointer, but not whether the
// original was a member, nor its name: the body tests SAVESLOT_CHEATS_USED.
// @early-stop
// Retail loads the whole flag dword and masks it to a byte before the shift;
// a byte member, a byte cast and an eight-bit field all narrow the load instead.
// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x000e57d0, 0x1a)
i32 __stdcall SlotCheatsUsed(SaveSlot* p) {
    if (p == NULL) {
        return 0;
    }
    return (p->m_flags & SAVESLOT_CHEATS_USED) != 0;
}
