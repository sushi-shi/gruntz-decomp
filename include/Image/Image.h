#ifndef SRC_IMAGE_IMAGE_H
#define SRC_IMAGE_IMAGE_H

#include <rva.h>

#include <DDrawMgr/DDSurface.h>
#include <Enums.h>
#include <Gruntz/FileStream.h>

class CDDrawDeviceManager;

class CFileImageSurface : public CDDSurface {
public:
    virtual DDSurfacePoolKind GetPoolKind() OVERRIDE;

    virtual i32 ResolveEx(
        CDDrawDeviceManager* manager,
        void* data,
        FileImageFormat format,
        u32 dataSize,
        i32 surfaceCaps,
        i32 colorKey
    );
    virtual i32 LoadByExt(CDDrawDeviceManager* manager, char* sFile, i32 surfaceCaps, i32 colorKey);
    virtual i32 LoadKeyed(
        CDDrawDeviceManager* manager,
        i32 width,
        i32 height,
        ColorDepth bitDepth,
        i32 caps,
        i32 colorKey
    );
};

// @identity-TODO
// SaveBmp proves the palette-entry pointer only. SaveScreenshot passes NULL through
// the sole SaveFile call site, so the prefix and possible CDDPalette identity remain unproven.
class CFileImagePal {
public:
    char m_reserved[0x0c];
    PALETTEENTRY* m_srcPalette;
};

#endif // SRC_IMAGE_IMAGE_H
