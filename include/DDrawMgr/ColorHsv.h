#ifndef GRUNTZ_DDRAWMGR_COLORHSV_H
#define GRUNTZ_DDRAWMGR_COLORHSV_H

struct ColorHSV {
    float m_h;
    float m_s;
    float m_v;
};

ColorHSV RgbToHsv(COLORREF color);

#endif // GRUNTZ_DDRAWMGR_COLORHSV_H
