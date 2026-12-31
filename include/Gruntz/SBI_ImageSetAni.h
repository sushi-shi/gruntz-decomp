#ifndef GRUNTZ_SBI_IMAGESETANI_H
#define GRUNTZ_SBI_IMAGESETANI_H

#include <rva.h>

#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SBI_ImageSet.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/StatusBarDock.h>
#include <Ints.h>

#include <stddef.h>

class CSBI_ImageSetAni : public CSBI_ImageSet {
public:
    CSBI_ImageSetAni() {
        m_kind = SBI_KIND_IMAGE_SET_ANI;
        m_frameSet = NULL;
        m_looping = 0;
        m_frameDelayMs = 0x64;
    }

    virtual ~CSBI_ImageSetAni() OVERRIDE;

    virtual i32 SerializeFields(CFileMemBase* ar, SerialMode mode, LogicTypeId typeId, i32 payload)
        OVERRIDE;
    virtual i32 Refresh(i32 deltaMs) OVERRIDE;
    virtual i32 Render() OVERRIDE;

    virtual i32 Init(
        CStatusBarMgr* owner,
        CGameWorld* host,
        SbiCommandId cmd,
        StatusBarTab tab,
        RECT rc,
        const char* key,
        i32 frameStart,
        i32 frameEnd,
        i32 frameDelayMs,
        i32 looping,
        i32 frameStep
    );

    virtual void SetRange(i32 start, i32 end, i32 frameStep, i32 looping, i32 frameDelayMs);

    i32 m_frameDelayMs;
    i32 m_lastFrameTimeMs;
    i32 m_looping;
    i32 m_frameStep;
    i32 m_frameEnd;
    i32 m_frameStart;
};

RVA(0x001047f0, 0x94)
inline CSBI_ImageSetAni::~CSBI_ImageSetAni() {
    Reset();
}

class CSBI_StatzTabArrow : public CSBI_ImageSetAni {
public:
    CSBI_StatzTabArrow() {
        m_kind = SBI_KIND_STATZ_TAB_ARROW;
    }

    RVA(0x001048f0, 0xa9)
    virtual ~CSBI_StatzTabArrow() OVERRIDE {
        Reset();
    }

    void SetUnsampledDirection(StatusBarDock position, b32 animate);
    void SetSampledDirection(StatusBarDock position, b32 animate);
};

#endif // GRUNTZ_SBI_IMAGESETANI_H
