#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/SBI_MenuItem.h>

#include <DDrawMgr/DDrawSubMgrPages.h>
#include <DDrawMgr/DDrawSurfaceMgr.h>
#include <DDrawMgr/DDrawWorker.h>
#include <DDrawMgr/DDrawWorkerRegistry.h>
#include <DDrawMgr/WorkerLookup.h>
#include <Dsndmgr/SoundBuffer.h>
#include <Globals.h>
#include <Gruntz/FrameClock.h>
#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SbiConfig.h>
#include <Gruntz/SbiMenuItemState.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/SerialRefMacros.h>
#include <Gruntz/SoundCue.h>
#include <Gruntz/SoundCueInline.h>
#include <Gruntz/SoundCueRegistry.h>
#include <Gruntz/SoundState.h>
#include <Gruntz/Sprite.h>
#include <Gruntz/StatusBarMgr.h>
#include <Gruntz/StatusBarTab.h>
#include <Image/CImage.h>
#include <Io/FileMem.h>
#include <Utils/MapTyped.h>

RVA(0x000e80e0, 0x8c)
b32 CSBI_MenuItem::SetupImage(
    CStatusBarMgr* owner,
    CGameWorld* world,
    SbiCommandId cmd,
    StatusBarTab tab,
    RECT rc,
    const char* key,
    i32 frameIndex,
    i32 unused
) {
    if (key == NULL) {
        return false;
    }
    if (!CStatusBarItem::Setup(owner, world, cmd, tab, rc, key, frameIndex)) {
        return false;
    }
    m_kind = SBI_KIND_MENU_ITEM;
    SetFrame(NULL);
    m_redrawFrames = 0;
    m_state = MENUITEM_NORMAL;
    SetEnabled(true);
    if (!ResolveFrame(key, frameIndex)) {
        return false;
    }
    return true;
}

RVA(0x000e81a0, 0x8)
void CSBI_MenuItem::Reset() {
    SetFrame(NULL);
}

RVA(0x000e81c0, 0x8)
b32 CSBI_MenuItem::Refresh(i32) {
    return true;
}

RVA(0x000e81e0, 0x8b)
b32 CSBI_MenuItem::ResolveFrame(const char* key, i32 frameIndex) {
    if (key == NULL) {
        return false;
    }

    CImageSet* frames = m_world->FindImageSet(key);
    m_stateFrames = frames;
    if (frames == NULL) {
        return false;
    }

    if (frameIndex == SBI_DEFAULT) {
        SetFrame(IMAGE_SET_FRAME_AT_UNCHECKED(frames, frames->GetMinIndex()));
    } else {
        SetFrame(frames->GetAt(frameIndex));
    }
    return m_frame != NULL;
}

RVA(0x000e82a0, 0x45)
b32 CSBI_MenuItem::Render() {
    if (m_redrawFrames > 0) {
        m_redrawFrames--;
        CImage* image = m_frame;
        if (image != NULL) {
            image->RenderFrame(
                g_gameReg->World()->GetDisplayBuffers()->GetBackBuffer(),
                m_rect.left + image->GetAnchorX(),
                m_rect.top + image->GetAnchorY(),
                0
            );
        }
    }
    return true;
}

RVA(0x000e8310, 0x112)
b32 CSBI_MenuItem::SetState(SbiMenuItemState state, b32 playHighlightSound) {
    if (m_state == state || m_stateFrames == NULL) {
        return false;
    }
    if (state == MENUITEM_HIGHLIGHT && m_state == MENUITEM_SELECTED) {
        return true;
    }

    if (state == MENUITEM_SELECTED) {
        m_owner->ClearActiveTabContent();
        m_owner->SetActiveTab(static_cast<StatusBarTab>(IDX(m_cmd)));
        m_owner->BuildActiveTabContent();
        m_owner->RequestRedraw();
    } else if (state == MENUITEM_HIGHLIGHT && playHighlightSound) {
        PlayRegistryCueIfElapsed(g_gameReg->World()->SoundRegistry(), "GAME_TABHIGHLIGHT2");
    }
    SetFrame(m_stateFrames->GetAt(IDX(state)));
    m_state = state;
    RequestRedraw();
    return true;
}

RVA(0x000e8480, 0x4a)
b32 CSBI_MenuItem::ClearMatchingState(SbiMenuItemState stateToClear) {
    if (stateToClear == MENUITEM_NORMAL || m_stateFrames == NULL) {
        return false;
    }
    if (stateToClear == MENUITEM_HIGHLIGHT && m_state == MENUITEM_HIGHLIGHT) {
        return SetState(MENUITEM_NORMAL, true);
    }
    if (stateToClear == MENUITEM_SELECTED && m_state == MENUITEM_SELECTED) {
        return SetState(MENUITEM_NORMAL, true);
    }
    return true;
}

RVA(0x000e84f0, 0x16)
b32 CSBI_MenuItem::ClearHighlight() {
    if (m_state != MENUITEM_HIGHLIGHT) {
        return true;
    }
    return SetState(MENUITEM_NORMAL, true);
}

RVA(0x000e8520, 0x152)
b32 CSBI_MenuItem::SerializeFields(
    CFileMemBase* ar,
    SerialMode mode,
    LogicTypeId typeId,
    i32 payload
) {
    if (ar == NULL) {
        return false;
    }
    CGameWorld* world = g_gameReg->World();
    if (world == NULL) {
        return false;
    }

    switch (mode) {
        case SERIAL_LOAD:
            ar->Read(&m_state, sizeof(m_state));
            SERIAL_READ_IMAGE_SET_REF(ar, world, m_stateFrames);
            break;
        case SERIAL_SAVE:
            ar->Write(&m_state, sizeof(m_state));
            SERIAL_WRITE_IMAGE_SET_REF(ar, m_stateFrames);
            break;
    }

    if (!CSBI_Image::SerializeFields(ar, mode, typeId, payload)) {
        return false;
    }
    return true;
}
