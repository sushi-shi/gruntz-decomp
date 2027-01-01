#ifndef GRUNTZ_GRUNTZ_CFADERSUBTYPES_H
#define GRUNTZ_GRUNTZ_CFADERSUBTYPES_H

#include <rva.h>

#include <DDrawMgr/DDSurface.h>
#include <Enums.h>
#include <Gruntz/Fader.h>
#include <Gruntz/FaderConfig.h>
#include <Ints.h>

GZ_ENUM_FORWARD(FaderMode);

class CDDSurface;
struct CDDPalette;

// @identity-TODO: original record spelling is unavailable.
struct FaderMeshTile {
    CRect m_startRect;
    CRect m_endRect;
    // @identity-TODO: Init stores 0.0f and 1.0f; nothing reads them. The names
    // follow the pair of rectangles.
    float m_startTime;
    float m_endTime;
};

typedef CArray<FaderMeshTile, const FaderMeshTile&> FaderMeshTileArray;

struct CFaderRadialCell {
    float m_vx;
    float m_vy;
    float m_radius;
    u8 m_pixel;
};

class CFaderMesh : public CFader {
public:
    virtual ~CFaderMesh() OVERRIDE;
    CFaderMesh();
    virtual void RenderFrame(u32 frame) OVERRIDE;
    virtual u32 GetFrameCount() OVERRIDE;

    b32 Init(CFaderConfig* pInit);

    CDDSurface* m_sourceSurface;
    CDDSurface* m_targetSurface;
    CDDSurface* m_backgroundSurface;
    CDDSurface* m_flipTarget;
    i32 m_unusedOption;
    b32 m_disperse;
    i32 m_cols;
    i32 m_rows;
    FaderMeshTileArray m_tiles;
};

#define FADER_SINE_CAPACITY 2000

class CFaderSine : public CFader {
public:
    CFaderSine();
    virtual ~CFaderSine() OVERRIDE;
    virtual void RenderFrame(u32 frame) OVERRIDE;
    virtual u32 GetFrameCount() OVERRIDE;

    b32 Init(CFaderConfig* pInit);

    i32 GetRandomNumber() {
        static long s_holdrand = timeGetTime();
        return (((s_holdrand = s_holdrand * 214013L + 2531011L) >> 16) & 0x7fff);
    }
    i32 GetRandomNumber(i32 lo, i32 hi) {
        return lo + GetRandomNumber() % (hi - lo + 1);
    }

    CDDSurface* m_targetSurface;
    CDDSurface* m_sourceSurface;
    b32 m_clearToBlack;

    u8* m_targetBits;
    u8* m_sourceBits;
    i32 m_height;
    i32 m_width;
    i32 m_bandRows;
    i32 m_bandPercent;
    i32 m_appliedCounts[FADER_SINE_CAPACITY];
    i32 m_sampleCursors[FADER_SINE_CAPACITY];

    float m_fractionalCounts[FADER_SINE_CAPACITY];
    i32 m_sampleOrder[FADER_SINE_CAPACITY];
};

class CFaderFlat : public CFader {
public:
    virtual ~CFaderFlat() OVERRIDE;
    CFaderFlat();
    virtual void RenderFrame(u32 frame) OVERRIDE;
    virtual u32 GetFrameCount() OVERRIDE;

    b32 Init(CFaderConfig* pInit);
    void PrepareFrame();
    void FinishFrame();

    CDDSurface* m_targetSurface;
    CDDSurface* m_sourceSurface;
    i32 m_unusedOption;
    i32 m_bandPercent;
    i32 m_splitPercent;
    i32* m_rowStates;
};

#define FADER_LIGHT_SPAN_CAPACITY 1024

class CFaderLight : public CFader {
public:
    virtual void BeginFade() OVERRIDE;
    virtual void EndFade() OVERRIDE;
    virtual ~CFaderLight() OVERRIDE;
    CFaderLight();
    virtual void RenderFrame(u32 frame) OVERRIDE;
    virtual u32 GetFrameCount() OVERRIDE;

    b32 Init(CFaderConfig* pInit);
    void Term();

    inline void
    RenderEdgeRow(i32 y, i32 radiusSq, i32 radius, u8* lut, u8* targetBits, u8* sourceBits);

    CDDSurface* m_targetSurface;
    CDDSurface* m_sourceSurface;

    CDDSurface* m_targetCopy;
    CDDPalette* m_palette;
    b32 m_clearToBlack;
    CPoint m_center;

    u8* m_targetBits;
    u8* m_sourceBits;
    i32 m_frameCount;
    i32 m_spanStarts[FADER_LIGHT_SPAN_CAPACITY];
    i32 m_spanEnds[FADER_LIGHT_SPAN_CAPACITY];
    i32 m_edgeWidth;
    i32 m_width;
    i32 m_height;
};

class CFaderRadial : public CFader {
public:
    virtual ~CFaderRadial() OVERRIDE;
    CFaderRadial();
    virtual void RenderFrame(u32 frame) OVERRIDE;
    virtual u32 GetFrameCount() OVERRIDE;

    b32 Init(CFaderConfig* pInit);
    void Term();

    CDDSurface* m_sourceSurface;
    CDDSurface* m_targetSurface;
    i32 m_unusedZero;
    i32 m_maxRadius;
    i32 m_unusedOne;
    float m_fadeDivisor;

    CFaderRadialCell* m_cells;
    i32 m_centerX;
    i32 m_centerY;
};

class CFaderShape : public CFader {
public:
    CFaderShape();
    virtual ~CFaderShape() OVERRIDE;
    virtual void RenderFrame(u32 frame) OVERRIDE;
    virtual u32 GetFrameCount() OVERRIDE;

    b32 Init(CFaderConfig* pInit);

    void RenderRoll(i32 col, i32 stripWidth);
    void RenderPartialRoll(i32 col, i32 stripWidth);

    CDDSurface* m_targetSurface;
    CDDSurface* m_sourceSurface;
    CDDSurface* m_warpSurface;
    i32* m_targetRowOffsets;
    i32* m_sourceRowOffsets;
    i32* m_warpRowOffsets;
    GZ_ENUM_STORAGE(FaderMode, u32) m_mode;
    b32 m_stripCopy;
    i32 m_halfWidth;
    b32 m_useShadeTable;
    CSize m_targetSize;
    CSize m_sourceSize;
    CSize m_warpSize;
    // @identity-TODO: nothing reads or writes this span; Init allocates the
    // lookup tables separately.
    u8 m_unusedBuffer[1024];
    i32* m_warpTable;
    u8* m_targetBits;
    u8* m_sourceBits;
    u8* m_warpBits;
    u8* m_lineBuf;
    u8* m_shadeRamp;

    i32 m_unusedTail;
};

#endif // GRUNTZ_GRUNTZ_CFADERSUBTYPES_H
