#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <DDrawMgr/DDrawWorker.h>
#include <DDrawMgr/DDrawWorkerRegistry.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/SerialWorkerRefMacros.h>
#include <Gruntz/Sprite.h>
#include <Gruntz/Timer.h>
#include <Image/CImage.h>
#include <Io/FileMem.h>

RVA(0x0009c650, 0x372)
i32 CLevelTimer::Deserialize(CFileMemBase* s) {
    if (s == NULL) {
        return 0;
    }
    CGameWorld* reg = g_gameReg->World();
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
