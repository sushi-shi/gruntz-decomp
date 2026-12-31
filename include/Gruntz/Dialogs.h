#ifndef SRC_GRUNTZ_DIALOGS_H
#define SRC_GRUNTZ_DIALOGS_H

#include <rva.h>

#include <Enums.h>
#include <Gruntz/ColorTint.h>
#include <Gruntz/NetLobby.h>
#include <Gruntz/ObList.h>
#include <Gruntz/PlayerSlot.h>
#include <Gruntz/String.h>
#include <Ints.h>
#include <Wap32/Object.h>

class CString;
struct HWND__;
struct tagMEASUREITEMSTRUCT;
struct tagDRAWITEMSTRUCT;

GZ_ENUM_CONST_BEGIN(DialogCtrlId)
    CTRL_PLAYER_TYPE0 = 0x500,
    CTRL_PLAYER_COLOR0 = 0x501,
    CTRL_PLAYER_COLOR1 = 0x503,
    CTRL_PLAYER_COLOR2 = 0x505,
    CTRL_PLAYER_COLOR3 = 0x507,
    CTRL_PLAYER_NAME0 = 0x50a,
    CTRL_PLAYER_NAME1 = 0x50b,
    CTRL_PLAYER_NAME2 = 0x50c,
    CTRL_PLAYER_NAME3 = 0x50d,
    CTRL_PLAYER_TYPE1 = 0x50e,
    CTRL_PLAYER_TYPE2 = 0x50f,
    CTRL_PLAYER_TYPE3 = 0x510,
    CTRL_PLAYER_MAX_GRUNTZ0 = 0x51e,
    CTRL_PLAYER_READY0 = 0x51f,
    CTRL_PLAYER_MAX_GRUNTZ1 = 0x520,
    CTRL_PLAYER_MAX_GRUNTZ2 = 0x521,
    CTRL_PLAYER_MAX_GRUNTZ3 = 0x522,
    CTRL_PLAYER_READY1 = 0x523,
    CTRL_PLAYER_READY2 = 0x524,
    CTRL_PLAYER_READY3 = 0x525,
    CTRL_PLAYER_LATENCY_VALUE0 = 0x531,
    CTRL_PLAYER_LATENCY_VALUE1 = 0x532,
    CTRL_PLAYER_LATENCY_VALUE2 = 0x533,
    CTRL_PLAYER_LATENCY_UNIT0 = 0x534,
    CTRL_PLAYER_LATENCY_VALUE3 = 0x535,
    CTRL_PLAYER_LATENCY_UNIT1 = 0x536,
    CTRL_PLAYER_LATENCY_UNIT2 = 0x537,
    CTRL_PLAYER_LATENCY_UNIT3 = 0x538
GZ_ENUM_CONST_END(DialogCtrlId)

GZ_ENUM_CONST_BEGIN(PlayerTypeSelection)
    PLAYER_TYPE_NONE = 0,
    PLAYER_TYPE_COMPUTER_EASY = 1,
    PLAYER_TYPE_COMPUTER_NORMAL = 2,
    PLAYER_TYPE_COMPUTER_DIFFICULT = 3
GZ_ENUM_CONST_END(PlayerTypeSelection)

GZ_ENUM_CONST_BEGIN(ColorDlgCtrlId)
    CTRL_COLOR_LIST = 0x515
GZ_ENUM_CONST_END(ColorDlgCtrlId)

GZ_ENUM_CONST_BEGIN(CustomMapDlgCtrlId)
    IDC_CUSTOM_MAP_LIST = 0x516
GZ_ENUM_CONST_END(CustomMapDlgCtrlId)

GZ_ENUM_CONST_BEGIN(CheckpointDlgCtrlId)
    IDC_CHECKPOINT_DO_NOT_ASK = 0x53a
GZ_ENUM_CONST_END(CheckpointDlgCtrlId)

GZ_ENUM_CONST_BEGIN(MultiStartTimerId)
    MULTI_START_WATCHDOG_TIMER = 1
GZ_ENUM_CONST_END(MultiStartTimerId)

class CLatencyList;

class CBattlezDlg : public CDialog {
public:
    enum {
        IDD = 192
    };

    CBattlezDlg(class CGruntzMgr* gameManager, CWnd* pParent);

    virtual void DoDataExchange(CDataExchange* pDX) OVERRIDE;
    virtual BOOL OnInitDialog() OVERRIDE;
    virtual void OnOK() OVERRIDE;

    class CGruntzMgr* m_gameManager;
    // @identity-TODO: unaccessed span required by m_usesCustomMap's retail offset;
    // dialog initialization and data exchange do not identify its members.
    char m_pad60[8];
    b32 m_usesCustomMap;
    CString m_worldName;

    CComboBox* GetPlayerTypeControl(i32 slot);
    CEdit* GetPlayerNameControl(i32 slot);
    CComboBox* GetMaxGruntzControl(i32 slot);
    CWnd* GetPlayerColorControl(i32 slot);

    i32 SetPlayerTypeSelection(i32 slot, i32 selection);
    i32 GetPlayerTypeSelection(i32 slot);
    i32 GetMaxGruntzSelection(i32 slot);
    i32 SetMaxGruntzSelection(i32 slot, i32 count);

    void OnMaxGruntzSelection0();
    void OnMaxGruntzSelection1();
    void OnMaxGruntzSelection2();
    void OnMaxGruntzSelection3();

    void SetPlayerName(i32 slot, const char* name);

    b32 SetPlayerColor(i32 slot, ColorTint color);

    void ReadPlayerName(i32 slot);

    void PaintPlayerColorControls();

    void OnCustomWorld();

    void UpdatePlayerSlotEnabled(i32 slot);
    void OnPlayerOptionsChanged();

    void OnPlayerTypeSelection0();
    void OnPlayerTypeSelection1();
    void OnPlayerTypeSelection2();
    void OnPlayerTypeSelection3();

    void OnPlayerColor0();
    void OnPlayerColor1();
    void OnPlayerColor2();
    void OnPlayerColor3();

    void OnWorldSelectionChange();

    void OnMeasureItem(i32 nIDCtl, MEASUREITEMSTRUCT* lpmis);

    void OnDrawItem(i32 nIDCtl, DRAWITEMSTRUCT* lpdis);

    i32 UnusedMsgHandler();

    void OnPlayerNameChange0();
    void OnPlayerNameChange1();
    void OnPlayerNameChange2();
    void OnPlayerNameChange3();

    void HandlePlayerNameChange(i32 slot);

    void OnPlayerNameKillFocus0();
    void OnPlayerNameKillFocus1();
    void OnPlayerNameKillFocus2();
    void OnPlayerNameKillFocus3();

    void OnPaint();

    MFC_MESSAGE_MAP_CLASS(CBattlezDlg)
    DECLARE_MESSAGE_MAP()
};

class CBattlezDlgCustom : public CDialog {
public:
    enum {
        IDD = 195
    };

    CBattlezDlgCustom(CWnd* pParent);

    virtual void DoDataExchange(CDataExchange* pDX) OVERRIDE;

    void OnDblclkCustomMapList();

    CString m_customName;

    DECLARE_MESSAGE_MAP()
};

class CBattlezDlgColors : public CDialog {
public:
    enum {
        IDD = 194
    };

    CBattlezDlgColors(class CGruntzMgr* gameManager, i32 slotIndex, b32 networked, CWnd* pParent);

    virtual void DoDataExchange(CDataExchange* pDX) OVERRIDE;

    void OnMeasureItem(i32 nIDCtl, MEASUREITEMSTRUCT* lpmis);
    void OnDrawItem(i32 nIDCtl, DRAWITEMSTRUCT* lpdis);

    void OnOkCommand();

    class CGruntzMgr* m_gameManager;
    i32 m_slotIndex;
    ColorTint m_pickedColor;
    b32 m_networked;

    MFC_MESSAGE_MAP_CLASS(CBattlezDlgColors)
    DECLARE_MESSAGE_MAP()
};

class CMultiStartDlg : public CDialog {
public:
    enum {
        IDD = 197
    };

    CMultiStartDlg(class CGruntzMgr* gameManager, CWnd* pParent);

    virtual BOOL DestroyWindow() OVERRIDE;
    virtual void DoDataExchange(CDataExchange* pDX) OVERRIDE;
    virtual BOOL OnInitDialog() OVERRIDE;

    virtual void OnOK() OVERRIDE;

    i32 BuildLatencyOptions();

    i32 RefreshLatencyControl();

    i32 GetLocalPlayerSlotIndex();

    i32 InitializeWorldCombo();

    void CommitWorldSelection();

    void SetMaxGruntzSelection(i32 slot, i32 count);
    void SetPlayerName(i32 slot, const char* name);
    void AppendChatLine(const char* line);
    i32 RefreshPlayerControls(i32 force);
    void OnMaxGruntzSelection0();
    void OnMaxGruntzSelection1();
    void OnMaxGruntzSelection2();
    void OnMaxGruntzSelection3();
    void CommitReadySelection(i32 slot);

    b32 SetPlayerColor(i32 slot, ColorTint color);
    void OnPlayerColor0();
    void OnPlayerColor1();
    void OnPlayerColor2();
    void OnPlayerColor3();

    void OnCustomWorld();

    void OnTimer(u32 nIDEvent);
    void OnMeasureItem(i32 nIDCtl, MEASUREITEMSTRUCT* lpmis);
    void OnPlayerNameChange0();
    void OnPlayerNameChange1();
    void OnPlayerNameChange2();
    void OnPlayerNameChange3();
    void HandlePlayerNameChange(i32 slot);
    void OnReadyToggle0();
    void OnReadyToggle1();
    void OnReadyToggle2();
    void OnReadyToggle3();

    void OnChatSend();

    void CommitLatencySelection();

    void EchoLatencySettings();

    void BroadcastPlayerSlotChanges();
    i32 RefreshWorldControls();

    void ApplyPlayerTypeSelection(i32 slot);
    i32 EnableChatControls();
    void OnPlayerTypeSelection0();
    void OnPlayerTypeSelection1();

    void OnPlayerTypeSelection2();
    void OnPlayerTypeSelection3();

    void Watchdog();

    CButton* GetReadyControl(i32 slot);
    CEdit* GetPlayerNameControl(i32 slot);
    CComboBox* GetMaxGruntzControl(i32 slot);
    CWnd* GetPlayerColorControl(i32 slot);
    CComboBox* GetPlayerTypeControl(i32 slot);
    void SetPlayerTypeSelection(i32 slot, i32 selection);
    i32 GetPlayerTypeSelection(i32 slot);
    i32 GetMaxGruntzSelection(i32 slot);

    void OnDrawItem(i32 nIDCtl, DRAWITEMSTRUCT* lpdis);

    i32 PaintPlayerColorControls();

    class CGruntzMgr* m_gameManager;

    CLatencyList* m_latencyOptions;
    // @identity-TODO: unaccessed span required by m_usesCustomMap's retail offset;
    // dialog initialization and data exchange do not identify its members.
    char m_pad64[8];
    b32 m_usesCustomMap;
    CString m_worldName;
    // @identity-TODO: only list construction/destruction uses this member;
    // latency options and world selection use different storage.
    CStringList m_reserved74;

    MFC_MESSAGE_MAP_CLASS(CMultiStartDlg)
    DECLARE_MESSAGE_MAP()
};

class CCheckpointDlg : public CDialog {
public:
    enum {
        IDD = 205
    };

    CCheckpointDlg(CWnd* pParent);

    virtual void DoDataExchange(CDataExchange* pDX) OVERRIDE;

    void OnToggleCheckpointPrompts();

    DECLARE_MESSAGE_MAP()
};

class CMultiHelpDlg : public CDialog {
public:
    enum {
        IDD = 203
    };

    CMultiHelpDlg(CWnd* pParent);

    virtual void DoDataExchange(CDataExchange* pDX) OVERRIDE;

    DECLARE_MESSAGE_MAP()
};

#endif // SRC_GRUNTZ_DIALOGS_H
