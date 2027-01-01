#ifndef SRC_IMAGE_CFILEIMAGERECORDS_H
#define SRC_IMAGE_CFILEIMAGERECORDS_H

#include <rva.h>

#include <Image/PcxFormat.h>
#include <Ints.h>

struct Bmp256Info {
    BITMAPINFOHEADER m_bmiHeader;
    RGBQUAD m_bmiColors[256];
};

#pragma pack(push, 1)

struct BmpFileImage {
    BITMAPFILEHEADER m_fh;
    Bmp256Info m_info;
};

struct PcxRgb {
    u8 red;
    u8 green;
    u8 blue;
};

struct PcxHeader {
    i8 manufacturer;
    i8 version;
    i8 encoding;
    GZ_ENUM_STORAGE(PcxBitsPerPlane, u8) bitsPerPixel;
    i16 x0, y0, x1, y1;
    i16 xDPI, yDPI;
    PcxRgb pal16[16];
    i8 reserved;
    GZ_ENUM_STORAGE(PcxPlaneCount, i8) planes;
    i16 bytesPerLine;
    i16 paletteInfo;
    i16 xScreenSize, yScreenSize;
    i8 filler[54];
};

#pragma pack(pop)

#endif // SRC_IMAGE_CFILEIMAGERECORDS_H
