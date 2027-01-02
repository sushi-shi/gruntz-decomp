#include <Wwd/StdAfx.h>

#include <rva.h>

#include <Gruntz/ImageSets.h>

RVA(0x00166990, 0x4c)
b32 CRectTileImageSet::Parse(WwdTileImageRecord* record) {
    // Byte-forced view of packed WWD storage.
    i32* cursor = reinterpret_cast<i32*>(record);
    cursor++;
    cursor++;
    m_width = *cursor++;
    m_height = *cursor++;
    m_outsideAttribute = *cursor++;
    m_insideAttribute = *cursor++;
    m_left = *cursor++;
    m_top = *cursor++;
    m_right = *cursor++;
    m_bottom = *cursor++;
    return true;
}

RVA(0x001669e0, 0x5e)
i32 CRectTileImageSet::ScanLeft(i32 x, i32 y, i32* outX, i32* outValue) {
    if (y < m_top || y > m_bottom || x < m_left) {
        return 0;
    }
    if (x > m_right) {
        *outX = m_right;
        *outValue = m_insideAttribute;
        return 1;
    }
    if (m_left <= 0) {
        return 0;
    }
    *outX = m_left - 1;
    *outValue = m_outsideAttribute;
    return 1;
}

RVA(0x00166a40, 0x62)
i32 CRectTileImageSet::ScanLeftForValue(i32 x, i32 y, i32 value, i32* outX) {
    if (y < m_top || y > m_bottom || x < m_left) {
        return 0;
    }
    if (x > m_right) {
        if (m_insideAttribute != value) {
            return 0;
        }
        *outX = m_right;
        return 1;
    }
    if (m_left <= 0) {
        return 0;
    }
    if (m_outsideAttribute != value) {
        return 0;
    }
    *outX = m_left - 1;
    return 1;
}

RVA(0x00166ab0, 0x62)
i32 CRectTileImageSet::ScanRight(i32 x, i32 y, i32* outX, i32* outValue) {
    if (y < m_top || y > m_bottom || x > m_right) {
        return 0;
    }
    if (x < m_left) {
        *outX = m_left;
        *outValue = m_insideAttribute;
        return 1;
    }
    if (m_right >= m_width - 1) {
        return 0;
    }
    *outX = m_right + 1;
    *outValue = m_outsideAttribute;
    return 1;
}

RVA(0x00166b20, 0x66)
i32 CRectTileImageSet::ScanRightForValue(i32 x, i32 y, i32 value, i32* outX) {
    if (y < m_top || y > m_bottom || x > m_right) {
        return 0;
    }
    if (x < m_left) {
        if (m_insideAttribute != value) {
            return 0;
        }
        *outX = m_left;
        return 1;
    }
    if (m_right >= m_width - 1) {
        return 0;
    }
    if (m_outsideAttribute != value) {
        return 0;
    }
    *outX = m_right + 1;
    return 1;
}

RVA(0x00166b90, 0x5e)
i32 CRectTileImageSet::ScanUp(i32 x, i32 y, i32* outY, i32* outValue) {
    if (x < m_left || x > m_right || y < m_top) {
        return 0;
    }
    if (y > m_bottom) {
        *outY = m_bottom;
        *outValue = m_insideAttribute;
        return 1;
    }
    if (m_top <= 0) {
        return 0;
    }
    *outY = m_top - 1;
    *outValue = m_outsideAttribute;
    return 1;
}

RVA(0x00166bf0, 0x62)
i32 CRectTileImageSet::ScanUpForValue(i32 x, i32 y, i32 value, i32* outY) {
    if (x < m_left || x > m_right || y < m_top) {
        return 0;
    }
    if (y > m_bottom) {
        if (m_insideAttribute != value) {
            return 0;
        }
        *outY = m_bottom;
        return 1;
    }
    if (m_top <= 0) {
        return 0;
    }
    if (m_outsideAttribute != value) {
        return 0;
    }
    *outY = m_top - 1;
    return 1;
}

RVA(0x00166c60, 0x62)
i32 CRectTileImageSet::ScanDown(i32 x, i32 y, i32* outY, i32* outValue) {
    if (x < m_left || x > m_right || y > m_bottom) {
        return 0;
    }
    if (y < m_top) {
        *outY = m_top;
        *outValue = m_insideAttribute;
        return 1;
    }
    if (m_bottom >= m_height - 1) {
        return 0;
    }
    *outY = m_bottom + 1;
    *outValue = m_outsideAttribute;
    return 1;
}

RVA(0x00166cd0, 0x66)
i32 CRectTileImageSet::ScanDownForValue(i32 x, i32 y, i32 value, i32* outY) {
    if (x < m_left || x > m_right || y > m_bottom) {
        return 0;
    }
    if (y < m_top) {
        if (m_insideAttribute != value) {
            return 0;
        }
        *outY = m_top;
        return 1;
    }
    if (m_bottom >= m_height - 1) {
        return 0;
    }
    if (m_outsideAttribute != value) {
        return 0;
    }
    *outY = m_bottom + 1;
    return 1;
}
