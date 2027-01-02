#include <Wwd/StdAfx.h>

#include <rva.h>

#include <Gruntz/ImageSets.h>

#include <string.h>

RVA(0x00166d70, 0x8d)
b32 CPixelTileImageSet::Parse(WwdTileImageRecord* record) {
    // Byte-forced view of packed WWD storage.
    i32* cursor = reinterpret_cast<i32*>(record);
    cursor++;
    cursor++;
    m_width = *cursor++;
    m_height = *cursor++;
    i32 h = m_height;
    m_heightLog2 = 0;
    i32 size = m_width * m_height;
    m_byteSize = size;
    for (; h > 1; h >>= 1) {
        m_heightLog2++;
    }
    if ((1 << m_heightLog2) != m_width) {
        return false;
    }

    u8* dst = new u8[size];
    m_pixels = dst;
    if (dst == NULL) {
        return false;
    }
    memcpy(dst, cursor, m_byteSize);
    return true;
}

RVA(0x00166e00, 0x60)
i32 CPixelTileImageSet::ScanLeft(i32 x, i32 y, i32* outX, i32* outValue) {
    i32 off = (y << m_heightLog2) + x;
    i32 target = (m_pixels)[off];
    while (x > 0) {
        --x;
        --off;
        if ((m_pixels)[off] != target) {
            *outX = x;
            *outValue = (m_pixels)[off];
            return 1;
        }
    }
    return 0;
}

RVA(0x00166e60, 0x48)
i32 CPixelTileImageSet::ScanLeftForValue(i32 x, i32 y, i32 value, i32* outX) {
    i32 off = (y << m_heightLog2) + x;
    while (x > 0) {
        --x;
        --off;
        if (m_pixels[off] == value) {
            *outX = x;
            return 1;
        }
    }
    return 0;
}

RVA(0x00166eb0, 0x6a)
i32 CPixelTileImageSet::ScanUp(i32 x, i32 y, i32* outY, i32* outValue) {
    i32 off = (y << m_heightLog2) + x;
    i32 target = (m_pixels)[off];
    while (y > 0) {
        off -= m_width;
        --y;
        if ((m_pixels)[off] != target) {
            *outY = y;
            *outValue = (m_pixels)[off];
            return 1;
        }
    }
    return 0;
}

RVA(0x00166f20, 0x52)
i32 CPixelTileImageSet::ScanUpForValue(i32 x, i32 y, i32 value, i32* outY) {
    i32 off = (y << m_heightLog2) + x;
    while (y > 0) {
        off -= m_width;
        --y;
        if (m_pixels[off] == value) {
            *outY = y;
            return 1;
        }
    }
    return 0;
}

RVA(0x00166f80, 0x68)
i32 CPixelTileImageSet::ScanRight(i32 x, i32 y, i32* outX, i32* outValue) {
    i32 off = (y << m_heightLog2) + x;
    i32 target = (m_pixels)[off];
    while (x < m_width - 1) {
        ++x;
        ++off;
        if ((m_pixels)[off] != target) {
            *outX = x;
            *outValue = (m_pixels)[off];
            return 1;
        }
    }
    return 0;
}

RVA(0x00166ff0, 0x52)
i32 CPixelTileImageSet::ScanRightForValue(i32 x, i32 y, i32 value, i32* outX) {
    i32 off = (y << m_heightLog2) + x;
    while (x < m_width - 1) {
        ++x;
        ++off;
        if (m_pixels[off] == value) {
            *outX = x;
            return 1;
        }
    }
    return 0;
}

RVA(0x00167050, 0x74)
i32 CPixelTileImageSet::ScanDown(i32 x, i32 y, i32* outY, i32* outValue) {
    i32 off = (y << m_heightLog2) + x;
    i32 target = (m_pixels)[off];
    while (y < m_height - 1) {
        off += m_width;
        ++y;
        if ((m_pixels)[off] != target) {
            *outY = y;
            *outValue = (m_pixels)[off];
            return 1;
        }
    }
    return 0;
}

RVA(0x001670d0, 0x5d)
i32 CPixelTileImageSet::ScanDownForValue(i32 x, i32 y, i32 value, i32* outY) {
    i32 off = (y << m_heightLog2) + x;
    while (y < m_height - 1) {
        off += m_width;
        ++y;
        if ((m_pixels)[off] == value) {
            *outY = y;
            return 1;
        }
    }
    return 0;
}
