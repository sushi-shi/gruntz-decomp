#ifndef SRC_IMAGE_IMAGE_H
#define SRC_IMAGE_IMAGE_H

#include <rva.h>

#include <DDrawMgr/DDSurface.h>
#include <Enums.h>

class CDirectDrawMgr;

class CFileImageSurface : public CDirectDrawSurface {
public:
    virtual DDSurfacePoolKind GetPoolKind() OVERRIDE;

    virtual i32 ResolveEx(
        CDirectDrawMgr* manager,
        void* data,
        FileImageFormat format,
        u32 dataSize,
        i32 surfaceCaps,
        i32 colorKey
    );
    virtual i32 LoadByExt(CDirectDrawMgr* manager, char* sFile, i32 surfaceCaps, i32 colorKey);
    virtual i32 LoadKeyed(
        CDirectDrawMgr* manager,
        i32 width,
        i32 height,
        ColorDepth bitDepth,
        i32 caps,
        i32 colorKey
    );
};

#endif // SRC_IMAGE_IMAGE_H
