#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/SBI_FlashingImageSet.h>

#include <Gruntz/FrameClock.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SbiConfig.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/SerialRecords.h>
#include <Wap/CImage.h>
#include <Wap/ImageSetMgr.h>
#include <Wap/Wap.h>
#include <Wwd/Archiver.h>
#include <Wwd/PageMgr.h>

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x000e5ad0, 0x84)
b32 CSBI_FlashingImageSet::Init(
    CGruntzStatusBar* owner,
    CWap* world,
    i32 cmd,
    i32 tab,
    CRect rc,
    const char* key,
    i32 frameStart,
    i32 frameEnd,
    i32 frameDelayMs,
    b32 looping,
    i32 frameStep
) {
    if (CSBI_ImageSetAni::Init(
            owner,
            world,
            cmd,
            tab,
            rc,
            key,
            frameStart,
            frameEnd,
            frameDelayMs,
            looping,
            frameStep
        )
        == SBICMD_NONE) {
        return false;
    }
    m_toggleTimer.Start(m_frameDelayMs);
    return true;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x000e5b90, 0x51)
b32 CSBI_FlashingImageSet::Update(unsigned long) {
    if (m_toggleTimer.Expired()) {
        if (m_frameIndex == m_frameStart) {
            m_frameIndex = m_frameEnd;
        } else {
            m_frameIndex = m_frameStart;
        }
        m_toggleTimer.Start(m_frameDelayMs);
    }
    return true;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x000e5c10, 0x54)
b32 CSBI_FlashingImageSet::Draw() {
    CImage* cel = m_frameSet->GetAt(m_frameIndex);
    SetFrame(cel);
    if (cel != NULL) {
        CVirtPage* surfaceCtx = g_pGruntzMgr->World()->GetPageMgr()->GetBackPage();
        cel->RenderFrame(
            surfaceCtx,
            cel->GetAnchorX() + m_rect.left,
            cel->GetAnchorY() + m_rect.top,
            IDX(SPRITE_STATE_NONE)
        );
    }
    return true;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x000e5c90, 0x87)
b32 CSBI_FlashingImageSet::Archive(CArchiver* ar, i32 mode, u32 typeId, long payload) {
    if (ar == NULL) {
        return false;
    }

    if (!CSBI_ImageSetAni::Archive(ar, mode, typeId, payload)) {
        return false;
    }
    SerializeClockPair(ar, static_cast<SerialMode>(mode), &m_toggleTimer);
    return true;
}
