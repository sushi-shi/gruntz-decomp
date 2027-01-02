#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/ScreenPos.h>

#include <ButeMgr/ButeMgr.h>
#include <Gruntz/FrameClock.h>
#include <Gruntz/FrameCountdown.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/GruntzStatusBar.h>
#include <Gruntz/MgrAutoScroll.h>
#include <Gruntz/PlayHudLayoutPx.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/StatusBarDock.h>
#include <Gruntz/Timer.h>
#include <Ints.h>
#include <RectMacros.h>
#include <Wap/ImageSetMgr.h>
#include <Wap32/TileGeometry.h>
#include <Wwd/Archiver.h>
#include <Wwd/PageMgr.h>
#include <Wwd/WorldMgr.h>
#include <Wwd/WwdFile.h>

#include <minmax.h>
#include <stddef.h>

RVA_DYNINIT(0x000ebd00, 0x17, g_scrollStepTimer)
DATA(0x0024cfb0)
CTimer g_scrollStepTimer;

DATA(0x0024cfc0)
u32 g_screenShakeEndTime;

DATA(0x0024cfc4)
u32 g_screenShakeDelayRemainingMs;

DATA(0x0024cfc8)
i32 g_serializedScrollReservedFirst;

DATA(0x0024cfcc)
i32 g_serializedScrollReservedSecond;

DATA(0x0024cfd0)
i32 g_lastScrollX;

DATA(0x0024cfd4)
i32 g_lastScrollY;

RVA(0x000ebd30, 0x21)
void ScreenPos_Reset() {
    g_screenShakeEndTime = 0;
    g_screenShakeDelayRemainingMs = 0;
    g_scrollStepTimer.Clear();
}
RVA(0x000ebd70, 0x366)
void ScreenPos_Update(CGruntzMgr* pm, class CGruntzStatusBar* bar, b32 snapFlag) {
    CPlane* v = pm->World()->GetLevel()->m_mainPlane;
    i32 scrollX = v->GetScrollPixelX();
    i32 scrollY = v->GetScrollPixelY();

    if (g_screenShakeEndTime > g_frameTime) {
        CountDown(g_screenShakeDelayRemainingMs, g_frameDelta);
        if (g_screenShakeDelayRemainingMs == 0) {
            g_screenShakeDelayRemainingMs =
                pm->GetRandomNumber(g_nScreenShakeDelayMin, g_nScreenShakeDelayMax);
            i32 jitterX = pm->GetRandomNumber(-g_nScreenShakeXMax, g_nScreenShakeXMax);
            i32 jitterY = pm->GetRandomNumber(-g_nScreenShakeYMax, g_nScreenShakeYMax);
            scrollX += jitterX;
            scrollY += jitterY;
        }
    }

    tagSIZE screenSize = g_pGruntzMgr->GetModeSize();
    i32 cx = screenSize.cx / 2;
    i32 cy = screenSize.cy / 2;
    if (bar->GetPos() != STATUSBAR_HIDDEN) {
        cx -= STATUSBAR_WIDTH_PX;
    }
    if (snapFlag) {
        cx = VIEW_BOUNDS_MARGIN_PX;
        cy = VIEW_BOUNDS_MARGIN_PX;
    }

    if (scrollX < cx - 1) {
        scrollX = cx - 1;
    }
    CPlane* boundsPlane = pm->World()->GetLevel()->m_mainPlane;
    CLAMP_UPPER_INPLACE(scrollX, boundsPlane->GetPlanePixelWidth() - cx);
    if (scrollY < cy - 1) {
        scrollY = cy - 1;
    }
    CLAMP_UPPER_INPLACE(scrollY, boundsPlane->GetPlanePixelHeight() - cy);

    i32 deltaX = scrollX - g_lastScrollX;
    i32 deltaY = scrollY - g_lastScrollY;
    g_lastScrollX = scrollX;
    g_lastScrollY = scrollY;

    CPlane* scrollPlane = pm->World()->GetLevel()->m_mainPlane;
    scrollPlane->SetScrollPosition(scrollX, scrollY);

    CPlane* gm = g_backView;
    if (gm != NULL) {
        i32 nx = gm->GetScrollPixelX();
        i32 ny = gm->GetScrollPixelY();
        if (deltaX != 0 || deltaY != 0) {
            nx = static_cast<i32>((static_cast<float>(nx) - static_cast<float>(deltaX) * -0.05f));
            ny = static_cast<i32>((static_cast<float>(ny) - static_cast<float>(deltaY) * -0.05f));
        }
        // Retail bug: the place worked out above is used only here. In every frame between two
        // steps of its own the background does not follow the camera, and that part of the way is
        // lost.
        if (g_scrollStepTimer.Expired()) {
            nx += g_ButeMgr.GetDword("BackPlane", "ScrollDistX");
            ny += g_ButeMgr.GetDword("BackPlane", "ScrollDistY");
            CPlane* g2 = g_backView;
            g2->SetScrollPosition(nx, ny);
            g_scrollStepTimer.Start(g_ButeMgr.GetDword("BackPlane", "ScrollTime"));
        }
    }

    CWap* o = pm->World();
    SET_RECT_COMPONENTS(
        pm->m_viewBounds,
        o->GetLevel()->m_mainPlane->GetPlaneViewRect()->left - VIEW_BOUNDS_MARGIN_PX,
        o->GetLevel()->m_mainPlane->GetPlaneViewRect()->top - VIEW_BOUNDS_MARGIN_PX,
        o->GetLevel()->m_mainPlane->GetPlaneViewRect()->right + VIEW_BOUNDS_MARGIN_PX,
        o->GetLevel()->m_mainPlane->GetPlaneViewRect()->bottom + VIEW_BOUNDS_MARGIN_PX
    );
}

RVA(0x000ec1c0, 0x43)
void ScreenPos_Shake(
    unsigned long durationMs,
    i32 amplitudeX,
    i32 amplitudeY,
    i32 minDelayMs,
    i32 maxDelayMs
) {
    i32 endTime = durationMs + g_frameTime;
    g_screenShakeEndTime = max(g_screenShakeEndTime, static_cast<u32>(endTime));
    g_nScreenShakeXMax = amplitudeX;
    g_nScreenShakeYMax = amplitudeY;
    g_nScreenShakeDelayMin = minDelayMs;
    g_nScreenShakeDelayMax = maxDelayMs;
}

RVA(0x000ec230, 0x11c)
b32 ScreenPos_Archive(CArchiver* ar, i32 mode, u32, long) {
    if (ar == NULL) {
        return false;
    }
    switch (mode) {
        case SERIAL_SAVE:
            ar->Write(&g_scrollStepTimer.m_start, sizeof(g_scrollStepTimer.m_start));
            ar->Write(&g_scrollStepTimer.m_interval, sizeof(g_scrollStepTimer.m_interval));
            break;
        case SERIAL_LOAD:
            ar->Read(&g_scrollStepTimer.m_start, sizeof(g_scrollStepTimer.m_start));
            ar->Read(&g_scrollStepTimer.m_interval, sizeof(g_scrollStepTimer.m_interval));
            break;
    }
    switch (mode) {
        case SERIAL_SAVE:
            ar->Write(&g_screenShakeEndTime, sizeof(g_screenShakeEndTime));
            ar->Write(&g_screenShakeDelayRemainingMs, sizeof(g_screenShakeDelayRemainingMs));
            ar->Write(&g_serializedScrollReservedFirst, sizeof(g_serializedScrollReservedFirst));
            ar->Write(&g_serializedScrollReservedSecond, sizeof(g_serializedScrollReservedSecond));
            ar->Write(&g_lastScrollX, sizeof(g_lastScrollX));
            ar->Write(&g_lastScrollY, sizeof(g_lastScrollY));
            break;
        case SERIAL_LOAD:
            ar->Read(&g_screenShakeEndTime, sizeof(g_screenShakeEndTime));
            ar->Read(&g_screenShakeDelayRemainingMs, sizeof(g_screenShakeDelayRemainingMs));
            ar->Read(&g_serializedScrollReservedFirst, sizeof(g_serializedScrollReservedFirst));
            ar->Read(&g_serializedScrollReservedSecond, sizeof(g_serializedScrollReservedSecond));
            ar->Read(&g_lastScrollX, sizeof(g_lastScrollX));
            ar->Read(&g_lastScrollY, sizeof(g_lastScrollY));
            break;
    }
    return true;
}
