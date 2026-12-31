#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/SBI_ImageSetAni.h>

#include <DDrawMgr/DDrawSubMgrPages.h>
#include <DDrawMgr/DDrawSurfaceMgr.h>
#include <DDrawMgr/DDrawWorkerRegistry.h>
#include <DDrawMgr/WorkerLookup.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SbiConfig.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/Sprite.h>
#include <Image/CImage.h>
#include <Ints.h>
#include <Io/FileMem.h>

RVA(0x000e7980, 0x109)
b32 CSBI_ImageSetAni::Init(
    CStatusBarMgr* owner,
    CGameWorld* world,
    SbiCommandId cmd,
    StatusBarTab tab,
    RECT rc,
    const char* key,
    i32 frameStart,
    i32 frameEnd,
    i32 frameDelayMs,
    b32 looping,
    i32 frameStep
) {
    if (!CStatusBarItem::Setup(owner, world, cmd, tab, rc, key, frameStart)) {
        return false;
    }
    m_redrawFrames = 0;
    SetEnabled(true);
    if (key == NULL) {
        return false;
    }
    CImageSet* frames = world->FindImageSet(key);
    m_frameSet = frames;
    if (frames == NULL) {
        return false;
    }
    m_frameDelayMs = frameDelayMs;
    m_frameStep = frameStep;
    m_looping = looping;

    if (frameStart == SBI_DEFAULT) {
        if (frameStep >= 0) {
            m_frameStart = frames->GetMinIndex();
        } else {
            m_frameStart = frames->GetMaxIndex();
        }
    } else {
        m_frameStart = frameStart;
    }
    if (frameEnd == SBI_DEFAULT) {
        if (frameStep >= 0) {
            m_frameEnd = frames->GetMaxIndex();
        } else {
            m_frameEnd = frames->GetMinIndex();
        }
    } else {
        m_frameEnd = frameEnd;
    }
    m_frameIndex = m_frameStart;

    CImage* image = frames->GetAt(m_frameStart);
    SetFrame(image);
    return image != NULL;
}

RVA(0x000e7ae0, 0x8)
b32 CSBI_ImageSetAni::Refresh(i32) {
    return true;
}

RVA(0x000e7b00, 0xe1)
b32 CSBI_ImageSetAni::Render() {
    if (m_redrawFrames > 0) {
        CImage* image = m_frameSet->GetAt(m_frameIndex);
        SetFrame(image);
        if (image != NULL) {
            image->RenderFrame(
                g_gameReg->World()->GetDisplayBuffers()->GetBackBuffer(),
                m_rect.left + image->GetAnchorX(),
                m_rect.top + image->GetAnchorY(),
                0
            );
        }
        u32 now = timeGetTime();
        if (now - m_lastFrameTimeMs > m_frameDelayMs) {
            m_frameIndex += m_frameStep;
            m_lastFrameTimeMs = timeGetTime();
        }
        if (m_frameStep > 0) {
            if (m_frameIndex > m_frameEnd) {
                if (m_looping) {
                    m_frameIndex = m_frameStart;
                    return true;
                }
                m_redrawFrames--;
                m_frameIndex = m_frameEnd;
                return true;
            }
        } else if (m_frameStep < 0) {
            if (m_frameIndex < m_frameEnd) {
                if (m_looping) {
                    m_frameIndex = m_frameStart;
                    return true;
                }
                m_redrawFrames--;
                m_frameIndex = m_frameEnd;
                return true;
            }
        } else {
            m_redrawFrames--;
        }
    }
    return true;
}

RVA(0x000e7c30, 0x7d)
void CSBI_ImageSetAni::SetRange(i32 start, i32 end, i32 frameStep, b32 looping, i32 frameDelayMs) {
    if (start == SBI_DEFAULT) {
        if (frameStep >= 0) {
            m_frameStart = m_frameSet->GetMinIndex();
        } else {
            m_frameStart = m_frameSet->GetMaxIndex();
        }
    } else {
        m_frameStart = start;
    }
    if (end == SBI_DEFAULT) {
        if (frameStep >= 0) {
            m_frameEnd = m_frameSet->GetMaxIndex();
        } else {
            m_frameEnd = m_frameSet->GetMinIndex();
        }
    } else {
        m_frameEnd = end;
    }
    if (frameDelayMs != SBI_DEFAULT) {
        m_frameDelayMs = frameDelayMs;
    }
    m_frameStep = frameStep;
    m_looping = looping;
    m_frameIndex = m_frameStart;
    m_redrawFrames = SBI_REDRAW_FRAMES;
    m_lastFrameTimeMs = timeGetTime();
}

RVA(0x000e7cd0, 0xf8)
b32 CSBI_ImageSetAni::SerializeFields(
    CFileMemBase* ar,
    SerialMode mode,
    LogicTypeId typeId,
    i32 payload
) {
    if (ar == NULL) {
        return false;
    }
    if (g_gameReg->World() == NULL) {
        return false;
    }
    switch (mode) {
        case SERIAL_LOAD:
            ar->Read(&m_frameDelayMs, sizeof(m_frameDelayMs));
            ar->Read(&m_lastFrameTimeMs, sizeof(m_lastFrameTimeMs));
            ar->Read(&m_looping, sizeof(m_looping));
            ar->Read(&m_frameStep, sizeof(m_frameStep));
            ar->Read(&m_frameEnd, sizeof(m_frameEnd));
            ar->Read(&m_frameStart, sizeof(m_frameStart));
            break;
        case SERIAL_SAVE:
            ar->Write(&m_frameDelayMs, sizeof(m_frameDelayMs));
            ar->Write(&m_lastFrameTimeMs, sizeof(m_lastFrameTimeMs));
            ar->Write(&m_looping, sizeof(m_looping));
            ar->Write(&m_frameStep, sizeof(m_frameStep));
            ar->Write(&m_frameEnd, sizeof(m_frameEnd));
            ar->Write(&m_frameStart, sizeof(m_frameStart));
            break;
    }
    if (!CSBI_ImageSet::SerializeFields(ar, mode, typeId, payload)) {
        return false;
    }
    return true;
}
