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
        m_looping = false;
        m_frameDelayMs = 100;
    }

    virtual ~CSBI_ImageSetAni() OVERRIDE;

    virtual b32 SerializeFields(CFileMemBase* ar, SerialMode mode, LogicTypeId typeId, i32 payload)
        OVERRIDE;
    virtual b32 Refresh(i32 deltaMs) OVERRIDE;
    virtual b32 Render() OVERRIDE;

    virtual b32 Init(
        CStatusBarMgr* owner,
        CGameWorld* world,
        SbiCommandId cmd,
        StatusBarTab tab,
        RECT rc,
        const char* key,
        i32 frameStart,
        i32 frameEnd,
        i32 frameDelayMs,
        b32 looping,
        i32 frameStep
    );

    virtual void SetRange(i32 start, i32 end, i32 frameStep, b32 looping, i32 frameDelayMs);

    u32 m_frameDelayMs;
    u32 m_lastFrameTimeMs;
    b32 m_looping;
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
