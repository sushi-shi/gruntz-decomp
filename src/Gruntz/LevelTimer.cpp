#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/LevelTimer.h>

#include <Enums.h>
#include <Gruntz/FortressLogic.h>
#include <Gruntz/FrameClock.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/Grunt.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntMgr.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/LogicDispatchMacros.h>
#include <Gruntz/Play.h>
#include <Gruntz/PlayerSlot.h>
#include <Gruntz/PlayIntervalMs.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/SerialImageRefMacros.h>
#include <Gruntz/UserLogicInline.h>
#include <Utils/MapTyped.h>
#include <Utils/MillisPer.h>
#include <Wap/CImage.h>
#include <Wap/ImageSet.h>
#include <Wap/ImageSetMgr.h>
#include <Wap/Wap.h>
#include <Wap/WapFindInline.h>
#include <Wap32/TileGeometry.h>
#include <Wwd/Archiver.h>
#include <Wwd/DynamicMgrLookupInline.h>
#include <Wwd/PageMgr.h>

#include <string.h>

// Frames of the image set GAME_TIMER: 0 is blank, 1 to 9 are the digits.
GZ_ENUM_CONST_BEGIN(LevelTimerFrame)
    LEVELTIMER_FRAME_ZERO = 10,
    LEVELTIMER_FRAME_COLON = 11
GZ_ENUM_CONST_END(LevelTimerFrame)

GZ_ENUM_CONST_BEGIN(LevelTimerLimits)
    LEVELTIMER_MINUTES_MAX = 99,
    LEVELTIMER_SECONDS_MAX = 59,
    LEVELTIMER_BLINK_BELOW_MS = 10000
GZ_ENUM_CONST_END(LevelTimerLimits)

RVA(0x0009b770, 0xf1)
i32 LevelTime(CDynamic* owner) {
    LOGIC_RECORD_DISPATCH(CLevelTime)
}

RVA(0x0009b8b0, 0x18f)
CLevelTime::CLevelTime(CDynamic* obj) : CUserLogic(obj), CWapX(obj) {
    SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_ALWAYS_ACTIVE));
}

RVA(0x0009bab0, 0x35)
CLevelTimer::CLevelTimer() {
    RESET_TIMER_IMAGES;
    m_running = false;
}

RVA(0x0009bb00, 0x119)
b32 CLevelTimer::Init(i32 originX, i32 originY) {
    CImageSet* spr = g_pGruntzMgr->World()->FindImageSet("GAME_TIMER");
    m_timerImages = spr;
    if (!spr) {
        return false;
    }

    m_frameMinTens = spr->GetAt(LEVELTIMER_FRAME_ZERO);
    if (!m_frameMinTens) {
        return false;
    }
    m_frameMinOnes = spr->GetAt(LEVELTIMER_FRAME_ZERO);
    if (!m_frameMinOnes) {
        return false;
    }
    m_frameColon = spr->GetAt(LEVELTIMER_FRAME_COLON);
    if (!m_frameColon) {
        return false;
    }
    m_frameSecTens = spr->GetAt(LEVELTIMER_FRAME_ZERO);
    if (!m_frameSecTens) {
        return false;
    }
    m_frameSecOnes = spr->GetAt(LEVELTIMER_FRAME_ZERO);
    if (!m_frameSecOnes) {
        return false;
    }

    m_baseX = originX;
    m_baseY = originY;
    m_active = true;
    m_running = false;
    return true;
}

RVA(0x0009bc70, 0x18)
void CLevelTimer::Term() {
    RESET_TIMER_IMAGES;
}

RVA(0x0009bca0, 0x25d)
b32 CLevelTimer::Update(unsigned long elapsedMs) {
    static_cast<void>(elapsedMs);
    if (!m_running) {
        return true;
    }

    const CTimer& timer = m_countdown; // byte-evidenced: a second name for the interval
    i64 rem = timer.GetInterval() - g_frameTime + m_countdown.GetStartTime();
    i32 v = static_cast<i32>(max(0, rem));
    m_remainingMs = v;

    if (v == 0) {

        Stop();
        CPlay* ls = static_cast<CPlay*>(g_pGruntzMgr->GetCurrentState());
        ls->SetLevelTimeExpired(true);
        ls->m_messageBlinkTimer.Start(MESSAGE_BLINK_INTERVAL_MS);
        g_pGruntzMgr->GetGruntMgr()->StartPlayerDefeatSequence(g_curPlayer);
        CPlayerSlot* slot = &g_pGruntzMgr->GetPlayer(g_curPlayer);
        if (slot != NULL) {
            slot->SetEliminated(true);
        }
        i32 key = g_pGruntzMgr->GetPlayer(0).GetWarlordObjectId();
        if (key != 0) {
            CDynamic* hit = g_pGruntzMgr->World()->GetDynamicMgr()->GetObjectById(key);
            if (hit != NULL && hit->GetLogicRecord()->UserLogic() != NULL) {
                static_cast<CWarlord*>(hit->GetLogicRecord()->UserLogic())->SetDeath();
            }
        }
        return true;
    }

    if (static_cast<u32>(v) < MILLIS_PER_MINUTE) {
        i32 key = g_pGruntzMgr->GetPlayer(0).GetWarlordObjectId();
        if (key != 0) {
            CDynamic* hit = g_pGruntzMgr->World()->GetDynamicMgr()->GetObjectById(key);
            if (hit != NULL && hit->GetLogicRecord()->UserLogic() != NULL) {
                static_cast<CWarlord*>(hit->GetLogicRecord()->UserLogic())->SetPanic();
            }
        }
    }

    u32 t = m_remainingMs;
    i32 d10min = t / (MILLIS_PER_MINUTE * 10);
    i32 d1min = t / MILLIS_PER_MINUTE % 10;
    if (d1min == 0 && d10min != 0) {
        d1min = LEVELTIMER_FRAME_ZERO;
    }
    u32 r = t % MILLIS_PER_MINUTE;
    i32 d10sec = r / (MILLIS_PER_SECOND * 10);
    if (d10sec == 0 && (d10min != 0 || d1min != 0)) {
        d10sec = LEVELTIMER_FRAME_ZERO;
    }
    i32 d1sec = r / MILLIS_PER_SECOND % 10;
    if (d1sec == 0 && (d10min != 0 || d1min != 0 || d10sec != 0)) {
        d1sec = LEVELTIMER_FRAME_ZERO;
    }

    CImageSet* spr = m_timerImages;
    m_frameMinTens = spr->GetAt(d10min);
    m_frameMinOnes = spr->GetAt(d1min);
    m_frameSecTens = spr->GetAt(d10sec);
    m_frameSecOnes = spr->GetAt(d1sec);
    return true;
}

RVA(0x0009bfa0, 0xb4)
b32 CLevelTimer::Draw(CVirtPage* target, b32 forceVisible) {
    if (!m_running) {
        return true;
    }
    if (forceVisible == false && m_remainingMs < LEVELTIMER_BLINK_BELOW_MS
        && static_cast<u32>(g_period500CountdownMs) >= FRAME_CLOCK_PERIOD_500_MS / 2) {
        return true;
    }
    if (m_frameMinTens) {
        m_frameMinTens->RenderFrame(target, m_baseX - 0x22, m_baseY, IDX(SPRITE_STATE_NONE));
    }
    if (m_frameMinOnes) {
        m_frameMinOnes->RenderFrame(target, m_baseX - 0x10, m_baseY, IDX(SPRITE_STATE_NONE));
    }
    if (m_frameColon) {
        m_frameColon->RenderFrame(target, m_baseX, m_baseY, IDX(SPRITE_STATE_NONE));
    }
    if (m_frameSecTens) {
        m_frameSecTens->RenderFrame(target, m_baseX + 0x10, m_baseY, IDX(SPRITE_STATE_NONE));
    }
    if (m_frameSecOnes) {
        m_frameSecOnes->RenderFrame(target, m_baseX + 0x22, m_baseY, IDX(SPRITE_STATE_NONE));
    }
    return true;
}

RVA(0x0009c090, 0x37)
void CLevelTimer::SetTime(unsigned long minutes, unsigned long seconds) {
    u32 clampedMinutes = static_cast<u32>(minutes);
    clampedMinutes = min(LEVELTIMER_MINUTES_MAX, clampedMinutes);
    u32 clampedSeconds = static_cast<u32>(seconds);
    clampedSeconds = min(LEVELTIMER_SECONDS_MAX, clampedSeconds);
    m_remainingMs = (clampedMinutes * 60 + clampedSeconds) * MILLIS_PER_SECOND;
}

RVA(0x0009c0e0, 0xa3)
void CLevelTimer::AddTime(unsigned long minutes, unsigned long seconds) {
    if (!m_running) {
        return;
    }
    u32 secs = static_cast<u32>(seconds);
    secs = min(LEVELTIMER_SECONDS_MAX, secs);
    u32 mins = static_cast<u32>(minutes);
    mins = min(LEVELTIMER_MINUTES_MAX, mins);
    u32 cur = m_remainingMs;
    u32 carry = 0;
    u32 onClock;
    if (cur % MILLIS_PER_MINUTE / MILLIS_PER_SECOND + secs > LEVELTIMER_SECONDS_MAX) {
        carry = 1;
    }

    onClock = cur / MILLIS_PER_MINUTE;
    // Retail bug: the minute that the seconds carry over is left out of the test. 50:30 and 49:40
    // make 100:10, and the clock shows 00:10 then.
    if (onClock + mins > LEVELTIMER_MINUTES_MAX) {
        mins = LEVELTIMER_MINUTES_MAX - onClock - carry;
    }
    u32 total = (secs + mins * 60) * MILLIS_PER_SECOND;
    m_countdown.m_interval += total;
}

RVA(0x0009c1c0, 0xdb)
b32 CLevelTimer::Archive(CArchiver* ar, i32 mode, u32 typeId, long payload) {
    if (ar == NULL) {
        return false;
    }
    switch (mode) {
        case SERIAL_SAVE: {
            if (Save(ar) == false) {
                return false;
            }
            break;
        }
        case SERIAL_LOAD: {
            if (Load(ar) == false) {
                return false;
            }
            break;
        }
    }

    SerializeClockPair(ar, static_cast<SerialMode>(mode), &m_countdown);

    SerializeClockPair(ar, static_cast<SerialMode>(mode), &m_elapsedTimer);
    return true;
}

RVA(0x0009c2e0, 0x2b6)
b32 CLevelTimer::Save(CArchiver* ar) {
    if (ar == NULL) {
        return false;
    }
    CWap* mgr = g_pGruntzMgr->World();
    if (mgr == NULL) {
        return false;
    }

    ar->Write(&m_baseX, sizeof(m_baseX));
    ar->Write(&m_baseY, sizeof(m_baseY));

    char tmp[SERIAL_NAME_LEN];

    SERIAL_WRITE_IMAGE_SET(ar, tmp, m_timerImages);

    ar->Write(&m_active, sizeof(m_active));

    {
        i32 zero;
        SERIAL_WRITE_FRAME(ar, mgr, tmp, zero, m_frameMinTens);
    }

    {
        i32 zero;
        SERIAL_WRITE_FRAME(ar, mgr, tmp, zero, m_frameMinOnes);
    }

    {
        i32 zero;
        SERIAL_WRITE_FRAME(ar, mgr, tmp, zero, m_frameSecTens);
    }

    {
        i32 zero;
        SERIAL_WRITE_FRAME(ar, mgr, tmp, zero, m_frameSecOnes);
    }

    {
        i32 zero;
        SERIAL_WRITE_FRAME(ar, mgr, tmp, zero, m_frameColon);
    }

    ar->Write(&m_running, sizeof(m_running));
    ar->Write(&m_remainingMs, sizeof(m_remainingMs));
    return true;
}

RVA(0x0009c650, 0x372)
b32 CLevelTimer::Load(CArchiver* s) {
    if (s == NULL) {
        return false;
    }
    CWap* reg = g_pGruntzMgr->World();
    if (reg == NULL) {
        return false;
    }

    char buf[SERIAL_NAME_LEN];
    i32 idx;

    s->Read(&m_baseX, sizeof(m_baseX));
    s->Read(&m_baseY, sizeof(m_baseY));

    SERIAL_READ_IMAGE_SET(s, reg, buf, m_timerImages);

    s->Read(&m_active, sizeof(m_active));

    SERIAL_READ_FRAME(s, reg, buf, idx, m_frameMinTens);

    SERIAL_READ_FRAME(s, reg, buf, idx, m_frameMinOnes);

    SERIAL_READ_FRAME(s, reg, buf, idx, m_frameSecTens);

    SERIAL_READ_FRAME(s, reg, buf, idx, m_frameSecOnes);

    SERIAL_READ_FRAME(s, reg, buf, idx, m_frameColon);

    s->Read(&m_running, sizeof(m_running));
    s->Read(&m_remainingMs, sizeof(m_remainingMs));

    return true;
}
