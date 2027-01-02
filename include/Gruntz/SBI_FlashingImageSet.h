#ifndef GRUNTZ_SBI_FLASHINGIMAGESET_H
#define GRUNTZ_SBI_FLASHINGIMAGESET_H

#include <rva.h>

#include <Gruntz/SBI_ImageSetAni.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/Timer.h>

// Nothing in retail constructs one.
class CSBI_FlashingImageSet : public CSBI_ImageSetAni {
public:
    virtual b32 Init(
        CGruntzStatusBar* owner,
        CWap* world,
        i32 cmd,
        i32 tab,
        CRect rc,
        const char* key,
        i32 frameStart,
        i32 frameEnd,
        i32 frameDelayMs,
        b32 looping,
        i32 frameStep
    ) OVERRIDE;
    virtual b32 Update(unsigned long deltaMs) OVERRIDE;
    virtual b32 Draw() OVERRIDE;
    virtual b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long payload) OVERRIDE;

    CTimer m_toggleTimer;
};

#endif // GRUNTZ_SBI_FLASHINGIMAGESET_H
