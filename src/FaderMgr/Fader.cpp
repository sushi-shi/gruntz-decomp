#include <FaderMgr/StdAfx.h>

#include <rva.h>

#include <FaderMgr/Fader.h>

#include <DDrawMgr/DirectDrawMgr.h>
#include <FaderMgr/FaderMode.h>
#include <FaderMgr/FaderShapeInit.h>
#include <Wap32/ScreenGeometry.h>

RVA(0x0017e450, 0x23)
CFader::CFader() {
    m_shadeTable = NULL;
    m_ownsTable = true;
}

RVA_COMPGEN(0x0017e480, 0x1e, ??_GCFader@@UAEPAXI@Z)
RVA(0x0017e4a0, 0x69)
CFader::~CFader() {
    if (m_shadeTable && m_ownsTable) {
        m_cache.Remove(m_shadeTable);
        m_shadeTable = NULL;
    }
}

RVA(0x0017e510, 0x23)
void CFader::Wait(i32 delayMs) {
    DWORD target = GetTickCount() + delayMs;
    while (GetTickCount() < target) {
    }
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0017e540, 0xd8)
void CFader::RunFadeStepped(i32 step, i32 leadMs, b32 waitVBlank) {
    i32 count = GetFrameCount();
    if (count < 1) {
        return;
    }
    BeginFade();
    RenderFrame(0);
    Wait(leadMs);
    DWORD startTick = GetTickCount();
    i32 loops = 0;
    i32 frame = 1;
    while (frame <= count) {
        if (waitVBlank && m_deviceManager) {
            m_deviceManager->GetDirectDraw()->WaitForVerticalBlank(DDWAITVB_BLOCKBEGIN, NULL);
        }
        RenderFrame(frame);
        loops++;
        frame += step;
    }
    if (frame != count) {
        RenderFrame(count);
        loops++;
    }
    m_measuredFps = static_cast<i32>(
        static_cast<float>(loops) / (static_cast<float>(GetTickCount() - startTick) * 0.001f)
    );
    EndFade();
}

RVA(0x0017e620, 0x13b)
void CFader::RunFade(u32 durationMs, i32 leadMs, b32 waitVBlank) {
    i32 frame = 0;
    i32 prev = 0;
    i32 count = GetFrameCount();
    if (count < 1) {
        return;
    }
    BeginFade();
    RenderFrame(0);
    Wait(leadMs);
    i32 loops = 0;
    DWORD startTick = GetTickCount();
    while (frame <= count) {
        frame = static_cast<i32>(
            (static_cast<float>(GetTickCount()) - static_cast<float>(startTick))
            / static_cast<float>(durationMs) * static_cast<float>(count)
        );
        if (prev != frame && frame <= count && frame > 0) {
            if (waitVBlank && m_deviceManager) {
                m_deviceManager->GetDirectDraw()->WaitForVerticalBlank(DDWAITVB_BLOCKBEGIN, NULL);
            }
            RenderFrame(frame);
            loops++;
        }
        prev = frame;
    }
    if (frame != count) {
        RenderFrame(count);
        loops++;
    }
    m_measuredFps = static_cast<i32>(
        static_cast<float>(loops) / (static_cast<float>(GetTickCount() - startTick) * 0.001f)
    );
    EndFade();
}

RVA(0x0017e760, 0x11)
void CFader::SetDefaultSurfaces(CDirectDrawSurface* target, CDirectDrawSurface* source) {
    m_defaultTarget = target;
    m_defaultSource = source;
}

RVA(0x0017e780, 0xa)
void CFader::SetDeviceManager(CDirectDrawMgr* manager) {
    m_deviceManager = manager;
}

RVA(0x0017e790, 0x1)
void CFader::BeginFade() {}

RVA(0x0017e7a0, 0x1)
void CFader::EndFade() {}

RVA(0x0017e7b0, 0x9)
CFaderInit::CFaderInit() {
    m_kind = FADER_INIT_UNTAGGED;
}

RVA(0x0017e7c0, 0x7a)
CFaderShapeInit::CFaderShapeInit() {
    m_kind = FADER_INIT_SHAPE;
    m_targetSurface = NULL;
    m_sourceSurface = NULL;
    m_warpSurface = NULL;
    m_halfWidth = 50;
    m_mode = FADER_SWEEP_FORWARD;
    m_stripCopy = true;
    m_useShadeTable = false;
    m_shadeTable = NULL;
    m_shadeTablePath = "";
    m_palette = NULL;
}

RVA(0x0017e840, 0x37)
CFaderLightInit::CFaderLightInit() {
    m_kind = FADER_INIT_LIGHT;
    m_targetSurface = NULL;
    m_sourceSurface = NULL;
    m_clearToBlack = true;
    m_edgeWidth = 0;
    m_center = CPoint(SCREEN_HALF_W_PX, SCREEN_HALF_H_PX);
    // Retail bug: m_palette is not cleared as in the other parameter blocks, so CFaderLight::Init
    // tests a random pointer for a missing palette.
    m_shadeTable = NULL;
}

RVA(0x0017e880, 0x28)
CFaderSineInit::CFaderSineInit() {
    m_kind = FADER_INIT_SINE;
    m_targetSurface = NULL;
    m_sourceSurface = NULL;
    m_clearToBlack = true;
    m_bandPercent = 15;
}

RVA(0x0017e8b0, 0x27)
CFaderRadialInit::CFaderRadialInit() {
    m_kind = FADER_INIT_RADIAL;
    m_targetSurface = NULL;
    m_sourceSurface = NULL;
    m_palette = NULL;
    m_shadeTable = NULL;
    m_unusedOption = 1;
}

RVA(0x0017e8e0, 0x27)
CFaderFlatInit::CFaderFlatInit() {
    m_kind = FADER_INIT_FLAT;
    m_targetSurface = NULL;
    m_sourceSurface = NULL;
    m_unusedOption = 0;
    m_splitPercent = 0;
    m_bandPercent = 25;
}

RVA(0x0017e910, 0x29)
CFaderMeshInit::CFaderMeshInit() {
    m_kind = FADER_INIT_MESH;
    m_targetSurface = NULL;
    m_sourceSurface = NULL;
    // Retail bug: m_backgroundSurface is not cleared, so a fader without a background copies from a
    // random pointer.
    m_flipTarget = NULL;
    m_disperse = false;
    m_unusedOption = 0;
    m_cols = 0;
    m_rows = 0;
}
