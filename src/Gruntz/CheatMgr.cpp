#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/CheatMgr.h>

#include <ButeMgr/ButeMgr.h>
#include <Gruntz/GruntzCommandId.h>
#include <Utils/MapTyped.h>

#include <stddef.h>

static const i32 s_codeOffset = 0x3d;

RVA(0x00022ad0, 0x1f)
b32 CCheatMgr::Init(HWND commandWindow) {
    m_commandWindow = commandWindow;
    m_pendingCode[0] = 0;
    m_pendingCodeLength = 0;
    m_cheatsUsed = false;
    return true;
}

RVA(0x00022b00, 0xaf)
void CCheatMgr::Term() {
    POSITION pos = m_entries.GetStartPosition();
    CString code;
    while (pos != NULL) {
        CheatEntry* entry = NULL;
        MapGetNext(m_entries, pos, code, entry);
        if (entry != NULL) {
            delete entry;
        }
    }
    m_entries.RemoveAll();
    m_commandWindow = NULL;
    m_pendingCode[0] = 0;
    m_pendingCodeLength = 0;
    m_cheatsUsed = false;
}

RVA(0x00022be0, 0x71)
b32 CCheatMgr::SetCheat(const char* code, u32 commandId, unsigned long flags) {
    if (FindCheat(code) != NULL) {
        return false;
    }
    CheatEntry* entry = new CheatEntry;
    if (entry == NULL) {
        return false;
    }
    entry->m_commandId = commandId;
    entry->m_flags = flags;
    m_entries[code] = entry;
    return true;
}

// The codes are stored as CheckCode compares them: in capitals, with s_codeOffset added
// to each letter.
RVA(0x00022c80, 0x173)
void CCheatMgr::SetDefaultCheats() {
    // MPFPS, MPPOS, MPOBJECTS, MPNOINFO, MPSTOPWATCH
    AddNonCheat("\x8a\x8d\x83\x8d\x90", IDX(CHEAT_FRAME_RATE_DISPLAY));
    AddNonCheat("\x8a\x8d\x8d\x8c\x90", IDX(CHEAT_WORLD_POSITION_DISPLAY));
    AddNonCheat("\x8a\x8d\x8c\x7f\x87\x82\x80\x91\x90", IDX(CHEAT_OBJECT_COUNT_DISPLAY));
    AddNonCheat("\x8a\x8d\x8b\x8c\x86\x8b\x83\x8c", IDX(CHEAT_NO_INFO));
    AddNonCheat("\x8a\x8d\x90\x91\x8c\x8d\x94\x7e\x91\x80\x85", IDX(CHEAT_ELAPSED_TIME_DISPLAY));
    // MPHOLOGRAM, MPLAMBERT, MPLAMBERTIAN, MPGOBLE, MPSCORPIO, MPCHOP
    AddNonCheat("\x8a\x8d\x85\x8c\x89\x8c\x84\x8f\x7e\x8a", IDX(CHEAT_HOLOGRAM));
    AddNonCheat("\x8a\x8d\x89\x7e\x8a\x7f\x82\x8f\x91", IDX(CHEAT_KEVIN_LAMBERT));
    AddNonCheat("\x8a\x8d\x89\x7e\x8a\x7f\x82\x8f\x91\x86\x7e\x8b", IDX(CHEAT_KEVIN_LAMBERT));
    AddNonCheat("\x8a\x8d\x84\x8c\x7f\x89\x82", IDX(CHEAT_PROGRAMMING_GOD));
    AddNonCheat("\x8a\x8d\x90\x80\x8c\x8f\x8d\x86\x8c", IDX(CHEAT_PROGRAMMING_GOD));
    AddNonCheat("\x8a\x8d\x80\x85\x8c\x8d", IDX(CHEAT_KEVIN_LAMBERT));
    // MPLITH, MPLOGO, MPMONOLITH, MONOLITH
    AddNonCheat("\x8a\x8d\x89\x86\x91\x85", IDX(CHEAT_MONOLITH));
    AddNonCheat("\x8a\x8d\x89\x8c\x84\x8c", IDX(CHEAT_MONOLITH));
    AddNonCheat("\x8a\x8d\x8a\x8c\x8b\x8c\x89\x86\x91\x85", IDX(CHEAT_MONOLITH));
    AddNonCheat("\x8a\x8c\x8b\x8c\x89\x86\x91\x85", IDX(CHEAT_MONOLITH));
    // MPDEVHEADS, MPBUILD, MPWILDWACKY, MPWAWAWAWAWAWA
    AddNonCheat("\x8a\x8d\x81\x82\x93\x85\x82\x7e\x81\x90", IDX(CHEAT_DEVHEADS));
    AddNonCheat("\x8a\x8d\x7f\x92\x86\x89\x81", IDX(CHEAT_BUILD_INFO));
    AddNonCheat("\x8a\x8d\x94\x86\x89\x81\x94\x7e\x80\x88\x96", IDX(CHEAT_WILD_WACKY));
    AddNonCheat("\x8a\x8d\x94\x7e\x94\x7e\x94\x7e\x94\x7e\x94\x7e\x94\x7e", IDX(CHEAT_WAWA));
    AddButeCheatz();
}

RVA(0x00022e60, 0x1be)
void CCheatMgr::AddButeCheatz() {
    CString noText = "";
    CString section;
    SYSTEMTIME now;
    GetLocalTime(&now);

    for (i32 i = 1; i <= g_ButeMgr.GetInt("Cheatz", "NumCheatz", 0); i++) {
        section.Format("Cheat%i", i);
        i32 expMonth = g_ButeMgr.GetInt(section, "ExpMonth", 0);
        i32 expYear = g_ButeMgr.GetInt(section, "ExpYear", 0);
        // Retail bug: the month is compared in every year, so a cheat that has run out comes back
        // each year until that month. It should count only in the year expYear.
        if (expMonth == 0 || expYear == 0 || expYear > now.wYear || expMonth > now.wMonth) {
            if (g_ButeMgr.Exist(section, "Text")) {
                if (g_ButeMgr.GetInt(section, "NonCheat", 0) == 1) {
                    AddNonCheat(
                        g_ButeMgr.GetString(section, "Text", noText),
                        g_ButeMgr.GetInt(section, "Value", IDX(CHEAT_KEVIN_LAMBERT))
                    );
                } else {
                    SetCheat(
                        g_ButeMgr.GetString(section, "Text", noText),
                        g_ButeMgr.GetInt(section, "Value", IDX(CHEAT_KEVIN_LAMBERT)),
                        CHEAT_ENTRY_NO_FLAGS
                    );
                }
            }
        }
    }
}

RVA(0x00023090, 0xfc)
b32 CCheatMgr::TryCheat(CString code) {
    code.MakeUpper();
    for (i32 i = 0; i < code.GetLength(); i++) {
        code.SetAt(i, static_cast<char>(code[i] + s_codeOffset));
    }

    CheatEntry* entry = FindCheat(code);
    if (entry == NULL) {
        return false;
    }
    if (entry->m_commandId > 0) {
        PostMessageA(m_commandWindow, WM_COMMAND, entry->m_commandId, 0);
        if (!(entry->m_flags & CHEAT_ENTRY_NON_CHEAT)) {
            m_cheatsUsed = true;
        }
        m_pendingCode[0] = 0;
        m_pendingCodeLength = 0;
    }
    return true;
}
