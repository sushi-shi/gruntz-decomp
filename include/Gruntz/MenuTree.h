#ifndef GRUNTZ_MENU_TREE_H
#define GRUNTZ_MENU_TREE_H

#include <rva.h>

#include <Enums.h>
#include <Ints.h>

class CGameWorld;
class CImage;
class CImageSet;
class CMenuItem;
class CMenuPage;
class CRenderBuffer;

GZ_ENUM_FLAGS_BEGIN(MenuTreeFlags, i32)
    MENU_TREE_WRAP = 0x1
GZ_ENUM_FLAGS_END(MenuTreeFlags, i32)
GZ_ENUM_FLAGS_OPS(MenuTreeFlags)

class CMenuTree {
public:
    CMenuTree() {
        InitializeMembers();
    }
    RVA(0x000a0360, 0x64)
    ~CMenuTree() {
        Reset();
    }

    RVA(0x000a0280, 0x2b)
    void InitializeMembers() {
        m_world = NULL;
        m_windowHandle = NULL;
        m_activePage = NULL;
        m_leftCursorFrames = NULL;
        m_rightCursorFrames = NULL;
        m_leftCursorFrame = NULL;
        m_rightCursorFrame = NULL;
        m_focusSoundKey.Empty();
        m_activationSoundKey.Empty();
    }

    b32 Configure(
        CGameWorld* world,
        HWND windowHandle,
        RECT* bounds,
        i32 headerGap,
        i32 rowSpacing,
        GZ_ENUM_PARAM(MenuTreeFlags, i32) flags
    );
    void Reset();
    void ClearPages();

    CMenuPage* FindPage(const char* pageKey);
    b32 AddPage(CMenuPage* page);
    b32 SetActivePage(CMenuPage* page);
    b32 SetActivePageByKey(const char* pageKey);
    b32 ConfigureLeftCursorAnimation(const char* imageSetKey, u32 framePeriodMs, i32 offsetX);
    b32 ConfigureRightCursorAnimation(const char* imageSetKey, u32 framePeriodMs, i32 offsetX);
    b32 ConfigureCursorAnimations(const char* imageSetKey, u32 framePeriodMs, i32 offsetX) {
        if (!ConfigureLeftCursorAnimation(imageSetKey, framePeriodMs, offsetX)) {
            return false;
        }
        return ConfigureRightCursorAnimation(imageSetKey, framePeriodMs, offsetX);
    }
    b32 UpdateCursorAnimations(u32 deltaMs);
    b32 DrawFocusCursors(CRenderBuffer* target, CMenuItem* item, i32 centerX, i32 centerY);
    void SetSoundKeys(const char* focusSoundKey, const char* activationSoundKey) {
        m_focusSoundKey = focusSoundKey;
        m_activationSoundKey = activationSoundKey;
    }
    b32 PlayFocusSound();
    b32 PlayActivationSound();
    b32 FocusItemAt(i32 screenX, i32 screenY);
    b32 ClickAt(i32 screenX, i32 screenY);
    b32 MoveFocusUpFollowingLinks();
    b32 MoveFocusDownFollowingLinks();
    b32 MoveFocusLeftFollowingLinks();
    b32 MoveFocusRightFollowingLinks();

    b32 Update(u32 deltaMs);
    b32 DrawActivePage();
    b32 PresentFrame();
    b32 MoveFocusDown();
    b32 MoveFocusUp();
    b32 ActivateFocusedItem();
    b32 ReturnToParentPage();
    b32 MoveFocusLeft();
    b32 MoveFocusRight();

    CGameWorld* m_world;
    HWND m_windowHandle;
    RECT m_bounds;
    i32 m_headerGap;
    i32 m_rowSpacing;
    MenuTreeFlags m_flags;
    CPtrList m_pages;
    CMenuPage* m_activePage;
    CString m_focusSoundKey;
    CString m_activationSoundKey;
    CImageSet* m_leftCursorFrames;
    CImage* m_leftCursorFrame;
    u32 m_leftCursorFramePeriodMs;
    u32 m_leftCursorFrameTimerMs;
    i32 m_leftCursorOffsetX;
    i32 m_leftCursorFrameIndex;
    CImageSet* m_rightCursorFrames;
    CImage* m_rightCursorFrame;
    u32 m_rightCursorFramePeriodMs;
    u32 m_rightCursorFrameTimerMs;
    i32 m_rightCursorOffsetX;
    i32 m_rightCursorFrameIndex;
};

#endif // GRUNTZ_MENU_TREE_H
