#ifndef GRUNTZ_ANIELEMENTINLINE_H
#define GRUNTZ_ANIELEMENTINLINE_H

#include <DDrawMgr/AniRecord.h>
#include <Gruntz/AniElement.h>

#include <stddef.h>

RVA(0x0006b270, 0x1b)
inline CAniFrameRecord* CAni::RecordAt(i32 index) const {
    if (index >= 0 && index < m_records.GetSize()) {
        return static_cast<CAniFrameRecord*>(m_records.GetAt(index));
    }
    return NULL;
}

#endif // GRUNTZ_ANIELEMENTINLINE_H
