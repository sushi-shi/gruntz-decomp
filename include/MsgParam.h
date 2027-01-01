#ifndef GRUNTZ_MSGPARAM_H
#define GRUNTZ_MSGPARAM_H

struct CNetProviderNode;
struct SaveSlot;
class CSession;
class CPlayer;

union MsgParam {
    LPARAM m_lparam;
    WPARAM m_wparam;
    LONG m_long;
    const char* m_str;
    CNetProviderNode* m_provider;
    CSession* m_sessionListing;
    CPlayer* m_player;
    HICON m_icon;
    HWND m_hwnd;
    SaveSlot* m_slot;
    WNDPROC m_wndproc;

    int(__stdcall* m_intProc)(HWND, UINT, WPARAM, LPARAM);
};

union RegBuf {
    LPBYTE m_bytes;
    char* m_chars;
    DWORD* m_dword;
};
union RegBufC {
    const BYTE* m_bytes;
    const char* m_chars;
};

#endif // GRUNTZ_MSGPARAM_H
