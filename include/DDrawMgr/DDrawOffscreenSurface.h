#ifndef GRUNTZ_DDRAWMGR_DDRAWOFFSCREENSURFACE_H
#define GRUNTZ_DDRAWMGR_DDRAWOFFSCREENSURFACE_H

#include <rva.h>

#include <DDrawMgr/DDSurface.h>
#include <Enums.h>

class CDirectDrawMgr;

class CDDrawOffscreenSurface : public CDirectDrawSurface {
public:
    virtual DDSurfacePoolKind GetPoolKind() OVERRIDE;

    virtual i32 Init(
        CDirectDrawMgr* manager,
        i32 width,
        i32 height,
        ColorDepth bitDepth,
        i32 caps,
        i32 colorKey
    );
    virtual i32 Init(CDirectDrawMgr* manager, char* sFile, i32 surfaceCaps, i32 colorKey);
    virtual i32 Init(
        CDirectDrawMgr* manager,
        void* data,
        FileImageFormat format,
        u32 dataSize,
        i32 surfaceCaps,
        i32 colorKey
    );
};

#endif // GRUNTZ_DDRAWMGR_DDRAWOFFSCREENSURFACE_H
