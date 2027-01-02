#ifndef GRUNTZ_GRUNTZ_FADERSHAPEINIT_H
#define GRUNTZ_GRUNTZ_FADERSHAPEINIT_H

#include <rva.h>

#include <FaderMgr/FaderInit.h>

GZ_ENUM_FORWARD(FaderMode);

class CFaderShapeInit : public CFaderInit {
public:
    CFaderShapeInit();
    class CDirectDrawSurface* m_warpSurface;
    i32 m_halfWidth;
    GZ_ENUM_STORAGE(FaderMode, u32) m_mode;
    b32 m_stripCopy;
    b32 m_useShadeTable;
    class CShadeTable* m_shadeTable;
    CString m_shadeTablePath;
    class CDDPalette* m_palette;
};

#endif // GRUNTZ_GRUNTZ_FADERSHAPEINIT_H
