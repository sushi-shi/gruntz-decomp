#ifndef GRUNTZ_IMAGE_IMAGEROTATE_H
#define GRUNTZ_IMAGE_IMAGEROTATE_H

#include <Ints.h>

class CDirectDrawSurface;

void ImageRotateBlit(
    i32 destX,
    i32 destY,
    i32* pivot,
    CDirectDrawSurface* dst,
    CDirectDrawSurface* src,
    float rot,
    float scale,
    b32 useColorKey,
    i32 colorkey
);

#endif // GRUNTZ_IMAGE_IMAGEROTATE_H
