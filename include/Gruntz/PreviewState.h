#ifndef GRUNTZ_PREVIEWSTATE_H
#define GRUNTZ_PREVIEWSTATE_H

#include <rva.h>

#include <Enums.h>
#include <Gruntz/State.h>

GZ_ENUM_CONST_BEGIN(PreviewTiming)
    PREVIEW_DISPLAY_MS = 60000
GZ_ENUM_CONST_END(PreviewTiming)

class CPreviewState : public CState {
public:
    virtual i32 Init(CGruntzMgr* gameManager, i32 levelIndex, i32 previousStateId) OVERRIDE;

    virtual i32 OnUpdate() OVERRIDE;

    void Cancel();
    void ShowNextPreviewScreen();
    virtual void Term() OVERRIDE;
    virtual i32 OnEnter(i32 unused) OVERRIDE;
    virtual i32 OnExit(i32 unused) OVERRIDE;
    virtual i32 OnRestore() OVERRIDE;
    virtual i32 OnRebuild() OVERRIDE;
    virtual i32 OnKeyDown(i32 virtualKey, long unused) OVERRIDE;
    virtual i32 OnLButtonDown(u16 unused, i32 x, i32 y) OVERRIDE;

    // @identity-TODO: unaccessed word required by m_previewCountdownMs's retail offset.
    char m_pad1b4[0x1b8 - 0x1b4];
    u32 m_previewCountdownMs;
    CString m_currentPreviewName;
    i32 m_nextPreviewIndex;
};

#endif // GRUNTZ_PREVIEWSTATE_H
