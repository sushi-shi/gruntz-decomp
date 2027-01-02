#ifndef GRUNTZ_GRUNTZ_LEVELTIMER_H
#define GRUNTZ_GRUNTZ_LEVELTIMER_H

#include <rva.h>

#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/Timer.h>
#include <Ints.h>
#include <Logic/UserLogic.h>
#include <Wap/CImage.h>
#include <Wap/ImageSet.h>

class CVirtPage;

#define LOGIC_LEVELTIME 1022

class CLevelTime : public CUserLogic, public CWapX {
public:
    RVA(0x00011990, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_LEVELTIME;
    }
    RVA(0x000119b0, 0x47)
    virtual i32 Archive(CArchiver* ar, i32 mode, u32 typeId, long object)
        OVERRIDE{SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE(ar, mode, typeId, object)}

    CLevelTime() {}

    CLevelTime(CDynamic* obj);
};

class CLevelTimer {
public:
    CLevelTimer();
    i32 Init(i32 originX, i32 originY);
    void Term();
    i32 Update(unsigned long elapsedMs);
    i32 Draw(CVirtPage* target, b32 forceVisible);
    void SetTime(unsigned long minutes, unsigned long seconds);
    void AddTime(unsigned long minutes, unsigned long seconds);
    i32 Archive(CArchiver* ar, i32 mode, u32 typeId, long payload);
    i32 Save(CArchiver* ar);
    i32 Load(CArchiver* ar);

    void SetPosition(i32 x, i32 y) {
        m_baseX = x;
        m_baseY = y;
    }

    u32 GetElapsedMs() const {
        return m_elapsedTimer.Elapsed();
    }

    u32 GetRemainingMs() const {
        return m_remainingMs;
    }

    void SetPosition(i32 x, i32 y) {
        m_baseX = x;
        m_baseY = y;
    }

    u32 GetElapsedMs() const {
        return m_elapsedTimer.Elapsed();
    }

    void Start() {
        if (GetRemainingMs() != 0) {
            m_elapsedTimer.Start(0xffffffff);
            m_countdown.Start(GetRemainingMs());
            m_running = true;
        } else {
            m_elapsedTimer.Start(0xffffffff);
        }
    }

    void Stop() {
        m_elapsedTimer.m_intervalLo = 0;
        m_elapsedTimer.m_intervalHi = 0;
        m_countdown.m_intervalLo = 0;
        m_countdown.m_intervalHi = 0;
        m_running = false;
        m_remainingMs = 0;
    }

    i32 m_baseX;
    i32 m_baseY;
    CImageSet* m_timerImages;
    b32 m_active;

    CImage* m_frameMinTens;
    CImage* m_frameMinOnes;
    CImage* m_frameSecTens;
    CImage* m_frameSecOnes;
    CImage* m_frameColon;

    CTimer m_countdown;
    CTimer m_elapsedTimer; // interval: only 0/-1 sentinel writes; never read
    b32 m_running;
    u32 m_remainingMs;
};

#define RESET_TIMER_IMAGES                                                                         \
    m_timerImages = NULL;                                                                          \
    m_frameMinTens = NULL;                                                                         \
    m_frameMinOnes = NULL;                                                                         \
    m_frameColon = NULL;                                                                           \
    m_frameSecTens = NULL;                                                                         \
    m_frameSecOnes = NULL;                                                                         \
    m_active = false

i32 LevelTime(CDynamic*);

#endif // GRUNTZ_GRUNTZ_LEVELTIMER_H
