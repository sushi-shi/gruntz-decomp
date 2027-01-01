#ifndef WAP32_WAPOBJINLINE_H
#define WAP32_WAPOBJINLINE_H

#include <rva.h>

#include <Ints.h>
#include <Wap32/WapObj.h>

RVA(0x00156cb0, 0x20)
inline CWapObj::CWapObj(CWap* owner, i32 id, i32 flags) {
    m_id = id;
    m_flags = flags;
    m_world = owner;
}

#endif // WAP32_WAPOBJINLINE_H
