#ifndef SRC_WWD_WWDFILE_H
#define SRC_WWD_WWDFILE_H

#include <rva.h>

#include <Enums.h>
#include <Ints.h>
#include <Wwd/WwdFlags.h>

#if GZ_STRICT_ENUMS && !defined(GRUNTZ_WWD_WWDPLANEFLAGS_H)
GZ_ENUM_FORWARD_SPLIT(WwdPlaneFlags, u32);
#endif

class CImageSet;

typedef u8 Bytef;

GZ_ENUM_CONST_BEGIN(WwdFormatConstants)
    WWD_PLANE_HEADER_SIZE = 0xa0
GZ_ENUM_CONST_END(WwdFormatConstants)

struct WwdHeader {
    u32 m_headerSize;
    u32 m_reserved1;
    u32 m_flags;
    u32 m_reserved2;
    char m_name[0x40];
    char m_author[0x40];
    char m_birth[0x40];
    char m_rezFile[0x100];
    char m_imageDir[0x80];
    char m_palRez[0x80];
    i32 m_startX;
    i32 m_startY;
    u32 m_reserved3;
    u32 m_numPlanes;
    u32 m_planesOffset;
    u32 m_tileDescriptionsOffset;
    u32 m_mainBlockLength;
    u32 m_checksum;
    u32 m_reserved4;
    char m_launchApp[0x80];
    char m_imageSet[4][0x80];
    char m_prefix[4][0x20];
};

struct WwdPlaneHeader {
    u32 m_headerSize;
    u32 m_reserved1;
    GZ_ENUM_STORAGE(WwdPlaneFlags, u32) m_flags;

    u32 m_reserved2;
    char m_name[0x40];
    i32 m_pixelWidth;
    i32 m_pixelHeight;
    i32 m_tilePixelWidth;
    i32 m_tilePixelHeight;
    i32 m_tilesWide;
    i32 m_tilesHigh;
    i32 m_scrollX;
    i32 m_scrollY;
    i32 m_xPercent;
    i32 m_yPercent;
    u32 m_fillColor;
    u32 m_imageSetsCount;
    i32 m_objectsCount;
    u32 m_tilesOffset;
    u32 m_imageSetsOffset;
    u32 m_objectsOffset;
    i32 m_zCoord;
    u32 m_reserved3[3];
};

class CDirectDrawSurface;

struct PlaneObjectRecord {
    i32 m_id;

    union {
        struct {
            i32 m_nameLen;
            i32 m_logicLen;
            i32 m_imageSetLen;
            i32 m_animationLen;
            i32 m_x;
            i32 m_y;
            i32 m_z;
            i32 m_i;
            i32 m_addFlags;
            i32 m_dynamicFlags;
            i32 m_drawFlags;
            i32 m_userFlags;
            i32 m_score;
            i32 m_points;
            i32 m_powerup;
            i32 m_damage;
            i32 m_smarts;
            i32 m_health;
            RECT m_moveRect;
            RECT m_hitRect;
            RECT m_attackRect;
            RECT m_clipRect;
            RECT m_userRect1;
            RECT m_userRect2;
            i32 m_user[8];
            i32 m_minX;
            i32 m_minY;
            i32 m_maxX;
            i32 m_maxY;
            i32 m_speedX;
            i32 m_speedY;
            i32 m_tweakX;
            i32 m_tweakY;
            i32 m_counter;
            i32 m_speed;
            i32 m_width;
            i32 m_height;
            i32 m_direction;
            i32 m_faceDirection;
            i32 m_timeDelay;
            i32 m_frameDelay;
            i32 m_objectType;
            i32 m_hitTypeFlags;
            i32 m_moveResX;
            i32 m_moveResY;
        };
        i32 m_fields[(0x11c - 0x4) / 4];
    };
    char m_strings[1];
};

struct WwdTileDescTable {
    u32 m_headerSize;
    u32 m_reserved1;
    u32 m_count;
    u32 m_reserved2[5];
    char m_descriptors[1];
};

class CArchiver;

i32 Custom_GetWorldLevel(CString name);
CString GetMapBaseName(CString path);

#endif // SRC_WWD_WWDFILE_H
