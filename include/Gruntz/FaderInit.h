#ifndef GRUNTZ_GRUNTZ_FADERINIT_H
#define GRUNTZ_GRUNTZ_FADERINIT_H

#include <rva.h>

#include <Gruntz/FaderInitType.h>
#include <Ints.h>

class CFaderInit {
public:
    CFaderInit();

    FaderInitType m_kind;
    class CDirectDrawSurface* m_targetSurface;
    class CDirectDrawSurface* m_sourceSurface;
};

class CFaderLightInit : public CFaderInit {
public:
    CFaderLightInit();
    class CDDPalette* m_palette;
    b32 m_clearMode;
    i32 m_spanCount;
    CPoint m_center;
    class CShadeTable* m_shadeTable;
};

class CFaderSineInit : public CFaderInit {
public:
    CFaderSineInit();
    b32 m_clearToBlack;
    i32 m_intensityPercent;
};

class CFaderRadialInit : public CFaderInit {
public:
    CFaderRadialInit();
    i32 m_unusedOption;
    class CDDPalette* m_palette;
    class CShadeTable* m_shadeTable;
};

class CFaderFlatInit : public CFaderInit {
public:
    CFaderFlatInit();
    i32 m_unusedOption;
    i32 m_durationPercent;
    i32 m_splitPercent;
};

class CFaderMeshInit : public CFaderInit {
public:
    CFaderMeshInit();
    class CDirectDrawSurface* m_primeSource;
    class CDirectDrawSurface* m_flipTarget;
    b32 m_reverseOrder;
    i32 m_unusedOption;
    i32 m_cols;
    i32 m_rows;
};

#endif // GRUNTZ_GRUNTZ_FADERINIT_H
