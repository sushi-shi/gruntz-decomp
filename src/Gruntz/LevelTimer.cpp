#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <DDrawMgr/DDrawSubMgrPages.h>
#include <DDrawMgr/DDrawSurfaceMgr.h>
#include <DDrawMgr/DDrawWorker.h>
#include <DDrawMgr/DDrawWorkerRegistry.h>
#include <DDrawMgr/WorkerLookup.h>
#include <Gruntz/FrameClock.h>
#include <Gruntz/GameObjectLogicTypes.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/Grunt.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntMgr.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/GruntzPlayer.h>
#include <Gruntz/LevelTime.h>
#include <Gruntz/LogicRecordHandler.h>
#include <Gruntz/LogicTypeTableInline.h>
#include <Gruntz/Play.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/SerialWorkerRefMacros.h>
#include <Gruntz/Sprite.h>
#include <Gruntz/Timer.h>
#include <Gruntz/Warlord.h>
#include <Image/CImage.h>
#include <Io/FileMem.h>
#include <Utils/MapTyped.h>
#include <Utils/MillisPer.h>
#include <Wap32/TileGeometry.h>

#include <string.h>

RVA(0x0009b770, 0xf1)
i32 LevelTime(CDynamic* owner) {
    LOGIC_RECORD_DISPATCH(CLevelTime)
}

RVA(0x0009b8b0, 0x18f)
CLevelTime::CLevelTime(CDynamic* obj) : CUserLogic(obj, CUserLogic::INLINE_BASE), CWapX(obj) {
    SetObjectFlags(IDX(WWD_GAME_OBJECT_FLAG_ALWAYS_ACTIVE));
}

RVA(0x0009bab0, 0x35)
CLevelTimer::CLevelTimer() {
    RESET_TIMER_SPRITES;
    m_running = false;
}

RVA(0x0009bb00, 0x119)
i32 CLevelTimer::Init(i32 originX, i32 originY) {
    CImageSet* spr = g_gameReg->World()->FindImageSet("GAME_TIMER");
    m_sprite = spr;
    if (!spr) {
        return 0;
    }

    m_frameMinTens = spr->GetAt(10);
    if (!m_frameMinTens) {
        return 0;
    }
    m_frameMinOnes = spr->GetAt(10);
    if (!m_frameMinOnes) {
        return 0;
    }
    m_frameColon = spr->GetAt(11);
    if (!m_frameColon) {
        return 0;
    }
    m_frameSecTens = spr->GetAt(10);
    if (!m_frameSecTens) {
        return 0;
    }
    m_frameSecOnes = spr->GetAt(10);
    if (!m_frameSecOnes) {
        return 0;
    }

    m_baseX = originX;
    m_baseY = originY;
    m_active = true;
    m_running = false;
    return 1;
}

RVA(0x0009bc70, 0x18)
void CLevelTimer::Term() {
    RESET_TIMER_SPRITES;
}

RVA(0x0009bca0, 0x25d)
i32 CLevelTimer::Update(unsigned long elapsedMs) {
    static_cast<void>(elapsedMs);
    if (!m_running) {
        return 1;
    }

    // Preserve subtraction before the start addition; Remaining reassociates this caller.
    i64 rem =
        m_countdown.GetInterval() - static_cast<u32>(g_frameTime) + m_countdown.GetStartTime();
    i32 v = static_cast<i32>(max(0, rem));
    m_remainingMs = v;

    if (v == 0) {

        Stop();
        CPlay* ls = static_cast<CPlay*>(g_gameReg->GetCurrentState());
        ls->m_levelTimeExpired = true;
        ls->m_messageBlinkTimer.Start(0x1f4);
        g_gameReg->GetTriggerMgr()->StartPlayerDefeatSequence(g_curPlayer);
        CPlayerSlot* slot = &g_gameReg->GetPlayer(g_curPlayer);
        if (slot != NULL) {
            slot->SetEliminated(true);
        }
        i32 key = g_gameReg->GetPlayer(0).GetWarlordObjectId();
        if (key != 0) {
            CDynamic* obj = NULL;
            CDynamic* hit = NULL;
            if (g_gameReg->World()->ChildGroup()->LookupRegisteredObject(key, obj)) {
                hit = obj;
            }
            if (hit != NULL && hit->GetLogicRecord()->UserLogic() != NULL) {
                static_cast<CWarlord*>(hit->GetLogicRecord()->UserLogic())->SetDeath();
            }
        }
        return 1;
    }

    if (static_cast<u32>(v) < 0xea60) {
        i32 key = g_gameReg->GetPlayer(0).GetWarlordObjectId();
        if (key != 0) {
            CDynamic* obj = NULL;
            CDynamic* hit = NULL;
            if (g_gameReg->World()->ChildGroup()->LookupRegisteredObject(key, obj)) {
                hit = obj;
            }
            if (hit != NULL && hit->GetLogicRecord()->UserLogic() != NULL) {
                static_cast<CWarlord*>(hit->GetLogicRecord()->UserLogic())->SetPanic();
            }
        }
    }

    u32 t = static_cast<u32>(m_remainingMs);
    i32 d10min = t / (MILLIS_PER_MINUTE * 10);
    i32 d1min = t / MILLIS_PER_MINUTE % 10;
    if (d1min == 0 && d10min != 0) {
        d1min = 10;
    }
    u32 r = t % MILLIS_PER_MINUTE;
    i32 d10sec = r / 10000;
    if (d10sec == 0 && (d10min != 0 || d1min != 0)) {
        d10sec = 10;
    }
    i32 d1sec = r / MILLIS_PER_SECOND % 10;
    if (d1sec == 0 && (d10min != 0 || d1min != 0 || d10sec != 0)) {
        d1sec = 10;
    }

    CImageSet* spr = m_sprite;
    m_frameMinTens = spr->GetAt(d10min);
    m_frameMinOnes = spr->GetAt(d1min);
    m_frameSecTens = spr->GetAt(d10sec);
    m_frameSecOnes = spr->GetAt(d1sec);
    return 1;
}

RVA(0x0009bfa0, 0xb4)
i32 CLevelTimer::Draw(CVirtPage* target, b32 forceVisible) {
    if (!m_running) {
        return 1;
    }
    if (forceVisible == false && static_cast<u32>(m_remainingMs) < 0x2710
        && static_cast<u32>(g_period500CountdownMs) >= 0xfa) {
        return 1;
    }
    if (m_frameMinTens) {
        m_frameMinTens->RenderFrame(target, m_baseX - 0x22, m_baseY, 0);
    }
    if (m_frameMinOnes) {
        m_frameMinOnes->RenderFrame(target, m_baseX - 0x10, m_baseY, 0);
    }
    if (m_frameColon) {
        m_frameColon->RenderFrame(target, m_baseX, m_baseY, 0);
    }
    if (m_frameSecTens) {
        m_frameSecTens->RenderFrame(target, m_baseX + 0x10, m_baseY, 0);
    }
    if (m_frameSecOnes) {
        m_frameSecOnes->RenderFrame(target, m_baseX + 0x22, m_baseY, 0);
    }
    return 1;
}

RVA(0x0009c090, 0x37)
void CLevelTimer::SetTime(i32 minutes, i32 seconds) {
    u32 clampedMinutes = static_cast<u32>(minutes);
    clampedMinutes = min(0x63, clampedMinutes);
    u32 clampedSeconds = static_cast<u32>(seconds);
    clampedSeconds = min(0x3b, clampedSeconds);
    m_remainingMs = static_cast<i32>((clampedMinutes * 60 + clampedSeconds) * MILLIS_PER_SECOND);
}

RVA(0x0009c0e0, 0xa3)
void CLevelTimer::AddTime(i32 minutes, i32 seconds) {
    if (!m_running) {
        return;
    }
    u32 secs = static_cast<u32>(seconds);
    secs = min(0x3b, secs);
    u32 mins = static_cast<u32>(minutes);
    mins = min(0x63, mins);
    u32 cur = static_cast<u32>(m_remainingMs);
    u32 carry = 0;
    u32 onClock;
    if (cur % MILLIS_PER_MINUTE / MILLIS_PER_SECOND + secs > 0x3b) {
        carry = 1;
    }

    onClock = cur / MILLIS_PER_MINUTE;
    if (onClock + mins > 0x63) {
        mins = 0x63 - onClock - carry;
    }
    u32 total = (secs + mins * 60) * MILLIS_PER_SECOND;
    m_countdown.m_interval += total;
}

RVA(0x0009c1c0, 0xdb)
i32 CLevelTimer::Archive(CArchiver* ar, i32 mode, u32 typeId, long payload) {
    if (ar == NULL) {
        return 0;
    }
    switch (mode) {
        case SERIAL_SAVE: {
            if (Save(ar) == 0) {
                return 0;
            }
            break;
        }
        case SERIAL_LOAD: {
            if (Load(ar) == 0) {
                return 0;
            }
            break;
        }
    }

    SerializeClockPair(ar, static_cast<SerialMode>(mode), &m_countdown);

    SerializeClockPair(ar, static_cast<SerialMode>(mode), &m_stamp);
    return 1;
}

RVA(0x0009c2e0, 0x2b6)
i32 CLevelTimer::Save(CArchiver* ar) {
    if (ar == NULL) {
        return 0;
    }
    CWap* mgr = g_gameReg->World();
    if (mgr == NULL) {
        return 0;
    }

    ar->Write(&m_baseX, sizeof(m_baseX));
    ar->Write(&m_baseY, sizeof(m_baseY));

    char tmp[SERIAL_NAME_LEN];

    SERIAL_WRITE_IMAGE_SET(ar, tmp, m_sprite);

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
    return 1;
}

RVA(0x0009c650, 0x372)
i32 CLevelTimer::Load(CArchiver* s) {
    if (s == NULL) {
        return 0;
    }
    CWap* reg = g_gameReg->World();
    if (reg == NULL) {
        return 0;
    }

    char buf[SERIAL_NAME_LEN];
    i32 idx;

    s->Read(&m_baseX, sizeof(m_baseX));
    s->Read(&m_baseY, sizeof(m_baseY));

    SERIAL_READ_IMAGE_SET(s, reg, buf, m_sprite);

    s->Read(&m_active, sizeof(m_active));

    SERIAL_READ_FRAME(s, reg, buf, idx, m_frameMinTens);

    SERIAL_READ_FRAME(s, reg, buf, idx, m_frameMinOnes);

    SERIAL_READ_FRAME(s, reg, buf, idx, m_frameSecTens);

    SERIAL_READ_FRAME(s, reg, buf, idx, m_frameSecOnes);

    SERIAL_READ_FRAME(s, reg, buf, idx, m_frameColon);

    s->Read(&m_running, sizeof(m_running));
    s->Read(&m_remainingMs, sizeof(m_remainingMs));

    return 1;
}
