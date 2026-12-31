#ifndef GRUNTZ_ANIMATED_MENU_ITEM_H
#define GRUNTZ_ANIMATED_MENU_ITEM_H

#include <rva.h>

#include <Enums.h>
#include <Gruntz/MenuItem.h>
#include <Image/CImage.h>
#include <Image/ImageSet.h>
#include <Ints.h>

class CMenuPage;

class CAnimatedMenuItem : public CMenuItem {
public:
    CAnimatedMenuItem();
    virtual ~CAnimatedMenuItem() OVERRIDE {
        Cleanup();
    }
    virtual b32 Init(
        CMenuPage* page,
        const char* name,
        const char* imageSetKey,
        i32 commandId,
        const char* targetPageKey,
        GZ_ENUM_PARAM(MenuItemFlags, i32) flags
    ) OVERRIDE;
    virtual void Reset() OVERRIDE;
    virtual i32 GetFrameHeight() OVERRIDE;
    virtual i32 GetFrameWidth() OVERRIDE;
    RVA(0x00184780, 0x17)
    virtual void SetState(MenuItemState state) OVERRIDE {
        m_state = state;
        m_frameIndex = 0;
        m_frameTimerMs = m_framePeriodMs;
    }
    virtual b32 Update(u32 deltaMs) OVERRIDE;
    virtual b32 DrawAt(CRenderBuffer* target, i32 centerX, i32 centerY) OVERRIDE;
    RVA(0x001847a0, 0xa)
    virtual void SetFramePeriod(u32 framePeriodMs) {
        m_framePeriodMs = framePeriodMs;
    }
    RVA(0x001847b0, 0x6)
    virtual b32 UsesStateAnimations() OVERRIDE {
        return true;
    }

    CImageSet* GetStateFrames();
    CImage* GetCurrentFrame();
    b32 AdvanceFrame();

    CImageSet* m_normalFrames;
    CImageSet* m_selectedFrames;
    CImageSet* m_disabledFrames;
    i32 m_frameIndex;
    u32 m_frameTimerMs;
    u32 m_framePeriodMs;
};

RVA(0x00184890, 0x1a)
inline void CAnimatedMenuItem::Reset() {
    m_framePeriodMs = 100;
    m_normalFrames = NULL;
    m_selectedFrames = NULL;
    m_disabledFrames = NULL;
    m_frameIndex = 0;
    m_frameTimerMs = 0;
}

inline CAnimatedMenuItem::CAnimatedMenuItem() {
    m_normalFrames = NULL;
    m_selectedFrames = NULL;
    m_disabledFrames = NULL;
    m_frameIndex = 0;
    m_frameTimerMs = 0;
    SetFramePeriod(100);
}

#endif // GRUNTZ_ANIMATED_MENU_ITEM_H
