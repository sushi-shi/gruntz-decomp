#ifndef GRUNTZ_LEVELTIMER_H
#define GRUNTZ_LEVELTIMER_H

#include <rva.h>

#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/Sprite.h>
#include <Gruntz/Timer.h>
#include <Image/CImage.h>
#include <Ints.h>

class CVirtPage;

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

    void Start() {
        m_stamp.m_interval = 0xffffffff;
        if (m_remainingMs != 0) {
            m_running = true;
            m_stamp.m_start = static_cast<u32>(g_frameTime);
            m_countdown.Start(m_remainingMs);
        } else {
            m_stamp.m_start = static_cast<u32>(g_frameTime);
        }
    }

    void Stop() {
        m_stamp.m_intervalLo = 0;
        m_stamp.m_intervalHi = 0;
        m_countdown.m_intervalLo = 0;
        m_countdown.m_intervalHi = 0;
        m_running = false;
        m_remainingMs = 0;
    }

    i32 m_baseX;
    i32 m_baseY;
    CImageSet* m_sprite;
    b32 m_active;

    CImage* m_frameMinTens;
    CImage* m_frameMinOnes;
    CImage* m_frameSecTens;
    CImage* m_frameSecOnes;
    CImage* m_frameColon;

    CTimer m_countdown;
    CTimer m_stamp; // interval: only 0/-1 sentinel writes; never read
    b32 m_running;
    i32 m_remainingMs;
};

#define RESET_TIMER_SPRITES                                                                        \
    m_sprite = NULL;                                                                               \
    m_frameMinTens = NULL;                                                                         \
    m_frameMinOnes = NULL;                                                                         \
    m_frameColon = NULL;                                                                           \
    m_frameSecTens = NULL;                                                                         \
    m_frameSecOnes = NULL;                                                                         \
    m_active = false

#endif // GRUNTZ_LEVELTIMER_H
