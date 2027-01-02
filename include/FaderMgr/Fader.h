#ifndef GRUNTZ_GRUNTZ_CFADER_H
#define GRUNTZ_GRUNTZ_CFADER_H

#include <rva.h>

#include <Ints.h>
#include <ShadeTable/ShadeTableCache.h>

class CDirectDrawSurface;
class CDirectDrawMgr;

class CFader {
public:
    CFader();
    virtual ~CFader();

    virtual void RenderFrame(u32 frame) = 0;
    virtual u32 GetFrameCount() = 0;
    virtual void BeginFade();
    virtual void EndFade();

    void Wait(i32 delayMs);
    void SetDefaultSurfaces(CDirectDrawSurface* target, CDirectDrawSurface* source);
    void SetDeviceManager(CDirectDrawMgr* manager);

    void RunFadeStepped(i32 step, i32 leadMs, b32 waitVBlank);

    void RunFade(u32 durationMs, i32 leadMs, b32 waitVBlank);

    void SelectTarget(CDirectDrawSurface*& dst, CDirectDrawSurface* target) {
        if (target == NULL) {
            dst = m_defaultTarget;
        } else {
            dst = target;
        }
    }
    void SelectSource(CDirectDrawSurface*& dst, CDirectDrawSurface* source) {
        if (source == NULL) {
            dst = m_defaultSource;
        } else {
            dst = source;
        }
    }

    CShadeTableCache m_cache;
    CShadeTable* m_shadeTable;
    i32 m_previousFrame;
    CDirectDrawSurface* m_defaultTarget;
    CDirectDrawSurface* m_defaultSource;

    CDirectDrawMgr* m_deviceManager;
    b32 m_ownsTable;
    i32 m_measuredFps;
};

void ScatterSamples(i32* out, i32 start, i32 end, i32 seed);
b32 IsPrime(i32 n);

#endif // GRUNTZ_GRUNTZ_CFADER_H
