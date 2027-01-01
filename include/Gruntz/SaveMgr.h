#ifndef SRC_IO_SAVEMGR_H
#define SRC_IO_SAVEMGR_H

#include <rva.h>

#include <Enums.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/QuestLevel.h>
#include <Gruntz/QuestLevelStats.h>

#include <string.h>

GZ_ENUM_CONST_BEGIN(SaveSlotFlags)
    SAVESLOT_EMPTY = 0,
    SAVESLOT_PRESENT = 0x1,
    SAVESLOT_CHEATS_USED = 0x2
GZ_ENUM_CONST_END(SaveSlotFlags)

GZ_ENUM_CONST_BEGIN(SaveGameStringId)
    IDS_SAVING_GAME = 0x81a6,
    IDS_QUICKSAVING_GAME = 0x81a7
GZ_ENUM_CONST_END(SaveGameStringId)

enum {
    SAVE_HEADER_CHECKSUM = 2,
    SAVE_HEADER_COUNT = 4,
    SAVE_SLOT_COUNT = 10,
    SAVE_LEVEL_STATS_COUNT = 40
};

struct SaveGameProgress {
    // @identity-TODO: only the checksum has a reader; the words around it are
    // written as 0, 1 and 0.
    i32 m_header[SAVE_HEADER_COUNT];
    GZ_ENUM_STORAGE(QuestLevel, u32) m_maxLevel;
    GZ_ENUM_STORAGE(QuestLevel, u32) m_completedLevel;
    u32 m_campaignCompleteMagic;
    QuestLevelStats m_levelStats[SAVE_LEVEL_STATS_COUNT];
};

struct SaveSlot {
    i32 m_flags;
    i32 m_levelId;
    i32 m_count;
    b32 m_active;
    i32 m_levelChecksum;
    char m_name[0x21];
    char m_savePath[0x40];
    char m_levelName[0x83];
    b32 m_isCustom;
    b32 m_isBattlez;
};

class CSaveMgr {
public:
    ~CSaveMgr();

    b32 Init(const char* saveDirectory);
    void Term();

private:
    void Clear();

    b32 Load();

public:
    b32 Save(char* savePath, i32 messageId);

private:
    b32 Encode();

    b32 Decode();

public:
    b32 InitializeNamedSlot(SaveSlot* slot, const char* name, CGruntzMgr* mgr);
    b32 CopySlot(SaveSlot* dst, const SaveSlot* src);
    b32 InitializeLevelSlot(SaveSlot* slot, i32 levelId, CGruntzMgr* mgr);
    b32 VerifySlot(SaveSlot* slot);
    i32 ComputeLevelChecksum(SaveSlot* slot);
    i32 Encode(void* slot);
    i32 Decode(void* slot);
    SaveSlot* GetSlot(i32 index);
    b32 SlotFileExistsAt(i32 index);
    b32 SetSlot(i32 index, const char* name, CGruntzMgr* mgr);
    b32 CopySlotAt(i32 index, const SaveSlot* src);
    b32 DeleteSlot(SaveSlot* slot);
    b32 SlotCheatsUsed(SaveSlot* slot);

    void UpdateLastLevel(i32 level);
    void UpdateMaxLevel(i32 level);
    QuestLevel GetCompletedLevel() const {
        return static_cast<QuestLevel>(m_progress.m_completedLevel);
    }
    b32 IsCampaignComplete();

    void SetCampaignComplete();

    CString m_saveDirectory;
    CString m_progressFilePath;

    SaveGameProgress m_progress;
    SaveSlot m_slots[SAVE_SLOT_COUNT];
};

inline CSaveMgr::~CSaveMgr() {
    Term();
}

BOOL CALLBACK SaveMgr_SaveDlg(HWND, UINT, WPARAM, LPARAM);
BOOL CALLBACK SaveMgr_InfoDlg(HWND, UINT, WPARAM, LPARAM);
BOOL CALLBACK SaveMgr_DeleteDlg(HWND, UINT, WPARAM, LPARAM);
BOOL CALLBACK SaveMgr_OverwriteDlg(HWND, UINT, WPARAM, LPARAM);
BOOL CALLBACK SaveMgr_MsgDlg(HWND, UINT, WPARAM, LPARAM);

void Save_InitDialog(HWND hDlg, CSaveMgr* saveGame);
b32 Save_OnCommand(HWND hDlg, u32 command, CSaveMgr* saveGame);

b32 SlotFileExists(SaveSlot* slot);
void Save_InitSlot(
    HWND hDlg,
    SaveSlot* slot,
    i32 nameControlId,
    i32 loadControlId,
    i32 infoControlId,
    i32 deleteControlId
);
void SetSaveSlotDialogName(HWND hDlg, CSaveMgr* saveGame, SaveSlot* slot);

void Info_InitDialog(HWND hDlg, CSaveMgr* saveGame, SaveSlot* slot);

extern SaveSlot* g_dialogSaveSlot;

#endif // SRC_IO_SAVEMGR_H
