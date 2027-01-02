#ifndef GRUNTZ_DDRAWMGR_DDSURFACECAPS_H
#define GRUNTZ_DDRAWMGR_DDSURFACECAPS_H

#include <DDrawMgr/DDSurface.h>

inline DWORD SurfaceCaps(CDirectDrawSurface* surface, DWORD mask) {
    DDSCAPS caps;
    if (surface->GetDirectDrawSurface()->GetCaps(&caps) == DD_OK) {
        return caps.dwCaps & mask;
    }
    return 0;
}

#endif // GRUNTZ_DDRAWMGR_DDSURFACECAPS_H
