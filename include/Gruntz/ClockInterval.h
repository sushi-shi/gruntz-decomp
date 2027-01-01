#ifndef GRUNTZ_CLOCKINTERVAL_H
#define GRUNTZ_CLOCKINTERVAL_H

#include <rva.h>

#include <Gruntz/FrameClock.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Ints.h>

class CArchiver;
class CDynamic;

class CTimer {
public:
    union {
        i64 m_start;
        struct {
            i32 m_startLo;
            i32 m_startHi;
        };
    };
    union {
        i64 m_interval;
        struct {
            i32 m_intervalLo;
            i32 m_intervalHi;
        };
    };

    CTimer() {
        m_start = 0;
        m_interval = 0;
    }

    void Clear() {
        m_start = 0;
        m_interval = 0;
    }

    void Start(u32 interval) {
        m_interval = interval;
        m_start = g_frameTime;
    }

    void Stop() {
        m_interval = 0;
    }

    b32 Expired() const {
        return static_cast<i64>(g_frameTime) - m_start >= m_interval;
    }

    u32 Elapsed() const {
        i64 elapsed = static_cast<i64>(g_frameTime) - m_start;
        return elapsed < 0 ? 0 : static_cast<u32>(elapsed);
    }

    const i64& GetStartTime() const {
        return m_start;
    }

    const i64& GetInterval() const {
        return m_interval;
    }

    i64 Deadline() const {
        return m_interval + m_start;
    }

    u32 Remaining() const {
        i64 left = Deadline() - static_cast<i64>(g_frameTime);
        return left < 0 ? 0 : static_cast<u32>(left);
    }

    i32 Archive(CArchiver* ar, i32 mode, u32 typeId, long object);
};

#endif // GRUNTZ_CLOCKINTERVAL_H
