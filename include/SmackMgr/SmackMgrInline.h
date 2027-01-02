#ifndef GRUNTZ_IO_SMACKMGRINLINE_H
#define GRUNTZ_IO_SMACKMGRINLINE_H

#include <SmackMgr/SmackMgr.h>

#include <smack.h>

#undef u8
#undef u16
#undef u32
#undef u64
#undef s8
#undef s16
#undef s32
#undef s64

inline void CSmackMgr::DecodeFrame() {
    HRESULT hr = m_srcSurf->Lock(NULL, &m_srcDesc, DDLOCK_WAIT, NULL);
    while (hr == DDERR_SURFACELOST) {
        if (m_srcSurf->Restore() != DD_OK) {
            return;
        }
        hr = m_srcSurf->Lock(NULL, &m_srcDesc, DDLOCK_WAIT, NULL);
    }
    if (hr == DD_OK) {
        SmackToBuffer(
            m_smackHandle,
            0,
            0,
            m_srcDesc.lPitch,
            m_smackHandle->Height,
            m_srcDesc.lpSurface,
            m_smackBufMode
        );
        SmackDoFrame(m_smackHandle);
        m_frameDecoded = true;
        m_srcSurf->Unlock(m_srcDesc.lpSurface);
    }
}

inline void CSmackMgr::ClearPrimary() {
    DDBLTFX fx;
    memset(&fx, 0, sizeof(fx));
    fx.dwSize = sizeof(fx);
    fx.dwROP = BLACKNESS;
    HRESULT hr = m_primary->Blt(NULL, NULL, NULL, DDBLT_WAIT | DDBLT_ROP, &fx);
    if (hr != DD_OK) {
        memset(&fx, 0, sizeof(fx));
        fx.dwSize = sizeof(fx);
        fx.dwFillColor = 0;
        m_primary->Blt(NULL, NULL, NULL, DDBLT_WAIT | DDBLT_COLORFILL, &fx);
    }
}

#endif // GRUNTZ_IO_SMACKMGRINLINE_H
