#ifndef GRUNTZ_WWD_ANIINLINE_H
#define GRUNTZ_WWD_ANIINLINE_H

#include <Wwd/Ani.h>
#include <Wwd/AniFrameRecord.h>

#include <stddef.h>

RVA(0x0006b270, 0x1b)
inline CAniFrameRecord* CAni::RecordAt(i32 index) const {
    if (index >= 0 && index < m_records.GetSize()) {
        return static_cast<CAniFrameRecord*>(m_records.GetAt(index));
    }
    return NULL;
}

#endif // GRUNTZ_WWD_ANIINLINE_H
