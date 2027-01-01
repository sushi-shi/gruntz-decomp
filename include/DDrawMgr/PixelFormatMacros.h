#ifndef DDRAWMGR_PIXELFORMATMACROS_H
#define DDRAWMGR_PIXELFORMATMACROS_H

#define PIXEL_FORMAT_IS_RGB555                                                                     \
    (g_dwRightShiftR == PIXEL16_RED_DOWN && g_dwRightShiftG == RGB555_GREEN_DOWN                   \
     && g_dwRightShiftB == PIXEL16_BLUE_DOWN && g_dwLeftShiftR == RGB555_RED_UP                    \
     && g_dwLeftShiftG == PIXEL16_GREEN_UP)

#define PIXEL_FORMAT_IS_RGB565                                                                     \
    (g_dwRightShiftR == PIXEL16_RED_DOWN && g_dwRightShiftG == RGB565_GREEN_DOWN                   \
     && g_dwRightShiftB == PIXEL16_BLUE_DOWN && g_dwLeftShiftR == RGB565_RED_UP                    \
     && g_dwLeftShiftG == PIXEL16_GREEN_UP)

#endif // DDRAWMGR_PIXELFORMATMACROS_H
