#ifndef GRUNTZ_GRUNTZ_CHEATMGR_H
#define GRUNTZ_GRUNTZ_CHEATMGR_H

#include <rva.h>

#include <Enums.h>
#include <Ints.h>
#include <Utils/MapTyped.h>

GZ_ENUM_CONST_BEGIN(CheatEntryFlags)
    CHEAT_ENTRY_NO_FLAGS = 0,
    CHEAT_ENTRY_NON_CHEAT = 0x1
GZ_ENUM_CONST_END(CheatEntryFlags)

// The codes are stored as CCheatMgr::TryCheat compares them: in capitals, with this added to
// each letter.
GZ_ENUM_CONST_BEGIN(CheatCodeLayout)
    CHEAT_CODE_SHIFT = 61
GZ_ENUM_CONST_END(CheatCodeLayout)

struct CheatEntry {
    i32 m_commandId;
    i32 m_flags;
};

class CCheatMgr {
public:
    CCheatMgr() {
        m_commandWindow = NULL;
        m_pendingCode[0] = 0;
        m_pendingCodeLength = 0;
        m_cheatsUsed = false;
    }

    b32 Init(HWND commandWindow);
    void Term();
    b32 SetCheat(const char* code, u32 commandId, unsigned long flags);
    b32 AddNonCheat(const char* code, i32 commandId) {
        return SetCheat(code, commandId, CHEAT_ENTRY_NON_CHEAT);
    }
    CheatEntry* FindCheat(const char* code) {
        CheatEntry* entry = NULL;
        if (!MapLookup(m_entries, code, entry)) {
            return NULL;
        }
        return entry;
    }
    void SetCheatsUsed(b32 cheatsUsed) {
        m_cheatsUsed = cheatsUsed;
    }

    b32 HasUsedCheats() const {
        return m_cheatsUsed;
    }

    void SetDefaultCheats();
    void AddButeCheatz();
    b32 TryCheat(CString code);
    RVA(0x00085e60, 0x4a)
    ~CCheatMgr() {
        Term();
    }

    HWND m_commandWindow;
    CMapStringToPtr m_entries;
    char m_pendingCode[256];
    i32 m_pendingCodeLength;
    b32 m_cheatsUsed;
};

#endif // GRUNTZ_GRUNTZ_CHEATMGR_H
