#ifndef SRC_GRUNTZ_DIALOGS_H
#define SRC_GRUNTZ_DIALOGS_H

#include <rva.h>

#include <Enums.h>
#include <Gruntz/ColorTint.h>
#include <Gruntz/MultiStartDlgCtrlId.h>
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
    IDC_TYPE1 = 0x500,
    IDC_COLOR1 = 0x501,
    IDC_COLOR2 = 0x503,
    IDC_COLOR3 = 0x505,
    IDC_COLOR4 = 0x507,
    IDC_NAME1 = 0x50a,
    IDC_NAME2 = 0x50b,
    IDC_NAME3 = 0x50c,
    IDC_NAME4 = 0x50d,
    IDC_TYPE2 = 0x50e,
    IDC_TYPE3 = 0x50f,
    IDC_TYPE4 = 0x510,
    IDC_MAXGRUNTZ1 = 0x51e,
    IDC_READY1 = 0x51f,
    IDC_MAXGRUNTZ2 = 0x520,
    IDC_MAXGRUNTZ3 = 0x521,
    IDC_MAXGRUNTZ4 = 0x522,
    IDC_READY2 = 0x523,
    IDC_READY3 = 0x524,
    IDC_READY4 = 0x525,
    IDC_PLAYER_LATENCY_VALUE0 = 0x531,
    IDC_PLAYER_LATENCY_VALUE1 = 0x532,
    IDC_PLAYER_LATENCY_VALUE2 = 0x533,
    IDC_PLAYER_LATENCY_UNIT0 = 0x534,
    IDC_PLAYER_LATENCY_VALUE3 = 0x535,
    IDC_PLAYER_LATENCY_UNIT1 = 0x536,
    IDC_PLAYER_LATENCY_UNIT2 = 0x537,
    IDC_PLAYER_LATENCY_UNIT3 = 0x538
GZ_ENUM_CONST_END(DialogCtrlId)

GZ_ENUM_CONST_BEGIN(ColorDlgCtrlId)
    IDC_COLOR_LIST = 0x515
GZ_ENUM_CONST_END(ColorDlgCtrlId)

GZ_ENUM_CONST_BEGIN(CustomMapDlgCtrlId)
    IDC_CUSTOM_MAP_LIST = 0x516
GZ_ENUM_CONST_END(CustomMapDlgCtrlId)

GZ_ENUM_CONST_BEGIN(CheckpointDlgCtrlId)
    IDC_AGAIN = 0x53a
GZ_ENUM_CONST_END(CheckpointDlgCtrlId)

GZ_ENUM_CONST_BEGIN(MultiStartTimerId)
    MULTI_START_UPDATE_TIMER = 1
GZ_ENUM_CONST_END(MultiStartTimerId)

class CConMgr;

class CBattlezDlg : public CDialog {
    CWnd* GetMapEdit() {
        return GetDlgItem(IDX(IDC_MAPLIST))->GetWindow(GW_CHILD);
    }
    void UpdateOkButton() {
        if (GetType(1) || GetType(2) || GetType(3)) {
            GetDlgItem(IDOK)->EnableWindow(true);
        } else {
            GetDlgItem(IDOK)->EnableWindow(false);
        }
    }

public:
    enum {
        IDD = 192
    };

    CBattlezDlg(class CGruntzMgr* gameManager, CWnd* pParent);

protected:
    virtual void DoDataExchange(CDataExchange* pDX) OVERRIDE;
    virtual BOOL OnInitDialog() OVERRIDE;
    virtual void OnOK() OVERRIDE;

public:
    class CGruntzMgr* m_gameManager;
    // @identity-TODO: unaccessed span required by m_usesCustomMap's retail offset;
    // dialog initialization and data exchange do not identify its members.
    char m_pad60[8];
    b32 m_usesCustomMap;
    CString m_worldName;

    CComboBox* GetTypeComboBox(i32 slot);
    CEdit* GetNameEditCtrl(i32 slot);
    CComboBox* GetMaxGruntzComboBox(i32 slot);
    CButton* GetColourButton(i32 slot);

    void SetType(i32 slot, i32 selection);
    i32 GetType(i32 slot);
    i32 GetMaxGruntz(i32 slot);
    void SetMaxGruntz(i32 slot, i32 count);

protected:
    void OnSelchangeMaxgruntz1();
    void OnSelchangeMaxgruntz2();
    void OnSelchangeMaxgruntz3();
    void OnSelchangeMaxgruntz4();

public:
    void SetName(i32 slot, char* name);

    b32 ChangeColor(i32 slot, i32 color);

    void HandleNameKillfocus(i32 slot);

    void UpdateButtonColours();

protected:
    void OnLoadCustom();

public:
    void UpdatePlayerSlotEnabled(i32 slot);
    void OnPlayerOptionsChanged();
    void UpdateGameSettings();
    void UpdatePlayers(b32 force);
    i32 GetLocalSlot();

protected:
    void OnSelChangeType1();
    void OnSelChangeType2();
    void OnSelChangeType3();
    void OnSelChangeType4();
    void OnColor1();
    void OnColor2();
    void OnColor3();
    void OnColor4();
    void OnSelchangeMaplist();
    void OnMeasureItem(i32 nIDCtl, MEASUREITEMSTRUCT* lpmis);
    void OnDrawItem(i32 nIDCtl, DRAWITEMSTRUCT* lpdis);

    void OnChangeName1();
    void OnChangeName2();
    void OnChangeName3();
    void OnChangeName4();

public:
    void HandleNameChange(i32 slot);

protected:
    void OnKillfocusName1();
    void OnKillfocusName2();
    void OnKillfocusName3();
    void OnKillfocusName4();

    MFC_MESSAGE_MAP_CLASS(CBattlezDlg)
    DECLARE_MESSAGE_MAP()
};

class CBattlezDlgCustom : public CDialog {
public:
    enum {
        IDD = 195
    };

    CBattlezDlgCustom(CWnd* pParent);

protected:
    virtual void DoDataExchange(CDataExchange* pDX) OVERRIDE;

public:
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

protected:
    virtual void DoDataExchange(CDataExchange* pDX) OVERRIDE;
    void OnMeasureItem(i32 nIDCtl, MEASUREITEMSTRUCT* lpmis);
    void OnDrawItem(i32 nIDCtl, DRAWITEMSTRUCT* lpdis);

public:
    void OnDblclkColorList();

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

    b32 InitMapControls();
    b32 UpdateMapControls();
    b32 InitNetControls();
    b32 UpdateNetControls();

    CComboBox* GetTypeComboBox(i32 slot);
    CButton* GetReadyCheck(i32 slot);
    CEdit* GetNameEditCtrl(i32 slot);
    CComboBox* GetMaxGruntzComboBox(i32 slot);
    CButton* GetColourButton(i32 slot);

    void SetType(i32 slot, i32 selection);
    i32 GetType(i32 slot);
    i32 GetMaxGruntz(i32 slot);
    void SetMaxGruntz(i32 slot, i32 count);
    void SetName(i32 slot, const char* name);

    void HandleTypeSelchange(i32 slot);
    void AddChatMessage(const char* message);
    b32 UpdateButtonColours();
    void BroadcastPlayerSlotChanges();
    b32 UpdateGameSettings();
    b32 UpdatePlayers(b32 force);
    void OnUpdate();
    i32 GetLocalSlot();
    b32 ChangeColor(i32 slot, i32 color);
    void HandleNameChange(i32 slot);
    void HandleChangeReady(i32 slot);

    class CGruntzMgr* m_gameManager;
    CConMgr* m_latencyList;
    // @identity-TODO: unaccessed span required by m_usesCustomMap's retail offset;
    // dialog initialization and data exchange do not identify its members.
    char m_pad64[8];
    b32 m_usesCustomMap;
    CString m_mapName;
    // @identity-TODO: only list construction/destruction uses this member;
    // latency options and map selection use different storage.
    CStringList m_reserved74;

protected:
    virtual void DoDataExchange(CDataExchange* pDX) OVERRIDE;
    virtual BOOL OnInitDialog() OVERRIDE;
    virtual void OnOK() OVERRIDE;

    void OnSelChangeType1();
    void OnSelChangeType2();
    void OnSelChangeType3();
    void OnSelChangeType4();
    void OnTimer(u32 nIDEvent);
    void OnMeasureItem(i32 nIDCtl, MEASUREITEMSTRUCT* lpmis);
    void OnDrawItem(i32 nIDCtl, DRAWITEMSTRUCT* lpdis);
    void OnColor1();
    void OnColor2();
    void OnColor3();
    void OnColor4();
    void OnLoadCustom();
    void OnSelchangeMaplist();
    void OnSend();
    void OnChangeName1();
    void OnChangeName2();
    void OnChangeName3();
    void OnChangeName4();
    void OnSelchangeMaxgruntz1();
    void OnSelchangeMaxgruntz2();
    void OnSelchangeMaxgruntz3();
    void OnSelchangeMaxgruntz4();
    void OnSelchangeNetlist();
    void OnReady1();
    void OnReady2();
    void OnReady3();
    void OnReady4();
    void OnMultihelp();

    MFC_MESSAGE_MAP_CLASS(CMultiStartDlg)
    DECLARE_MESSAGE_MAP()
};

class CCheckpointDlg : public CDialog {
public:
    enum {
        IDD = 205
    };

    CCheckpointDlg(CWnd* pParent);

protected:
    virtual void DoDataExchange(CDataExchange* pDX) OVERRIDE;
    void OnAgain();

public:
    DECLARE_MESSAGE_MAP()
};

class CMultiHelpDlg : public CDialog {
public:
    enum {
        IDD = 203
    };

    CMultiHelpDlg(CWnd* pParent);

protected:
    virtual void DoDataExchange(CDataExchange* pDX) OVERRIDE;

    DECLARE_MESSAGE_MAP()
};

#endif // SRC_GRUNTZ_DIALOGS_H
