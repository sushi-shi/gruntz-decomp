#include <Wap/StdAfx.h>

#include <rva.h>

#include <DDrawMgr/DDSurface.h>
#include <Gruntz/FrameClock.h>
#include <Gruntz/SerialArchive.h>
#include <Ints.h>
#include <Utils/MapTyped.h>
#include <Wap/AniMgr.h>
#include <Wap/CImage.h>
#include <Wap/Dynamic.h>
#include <Wap/Sound.h>
#include <Wap/SoundMgr.h>
#include <Wap/Wap.h>
#include <Wap/WapFindInline.h>
#include <Wwd/Ani.h>
#include <Wwd/Archiver.h>
#include <Wwd/PageInline.h>
#include <Wwd/PageMgr.h>
#include <Wwd/VirtPage.h>
#include <Wwd/WorldMgr.h>

#include <ddraw.h>
#include <string.h>

RVA(0x001504d0, 0x6c)
void CSprite::SetImageFrameByName(const char* name, i32 frame) {
    m_imageSet = GetWorld()->FindImageSet(name);
    SetImageFrame(frame);
}

RVA(0x00150540, 0x65)
void CSprite::SetImageSetByName(const char* name) {
    m_imageSet = GetWorld()->FindImageSet(name);
    ClampToFirstFrame();
}

RVA(0x001505b0, 0x5e)
b32 CSprite::SetAnimationByName(const char* name, b32 advanceImmediately) {
    CAni* animation = MapFind<CAni>(GetWorld()->GetAniMgr()->m_animations, name);
    if (!animation) {
        return false;
    }
    m_animationCursor.SetAnimation(animation);
    if (advanceImmediately) {
        m_animationCursor.Advance(g_engineFrameDelta);
    }
    return true;
}

RVA(0x00150610, 0x41)
b32 CSprite::SetSoundCueByName(const char* name) {
    CSound* cue = GetWorld()->GetSoundMgr()->GetSound(name);
    if (cue == NULL) {
        return false;
    }
    m_soundCue = cue;
    return true;
}

RVA(0x00150660, 0x49)
void CSprite::BltDirty(CVirtPage* dst, CVirtPage* src) {
    m_lastDirty = m_dirty;
    if (m_dirty.m_armed != DIRTY_RECT_INVALID) {
        RECT* r = &m_dirty.m_rect;
        // Retail bug: m_rect holds the last column and row of the picture, but BltFast stops in
        // front of them, so these two stay on the screen.
        dst->GetSurface()->BltFast(r->left, r->top, src->GetSurface(), r, DDBLTFAST_WAIT);
        m_dirty.Invalidate();
    }
}

RVA(0x001506b0, 0x1ec)
void CSprite::BltDirtyEx(CPage* dst, CVirtPage* src, CVirtPage* restoreSrc) {
    if (m_dirty.IsValid() && m_lastDirty.IsValid()) {
        RECT ir;
        if (IntersectRect(&ir, &m_dirty.m_rect, &m_lastDirty.m_rect)) {
            UnionRect(&ir, &m_dirty.m_rect, &m_lastDirty.m_rect);
            CPoint pos;
            CSize size;
            pos = CPoint(ir.left, ir.top);
            size = CSize(ir.right - ir.left + 1, ir.bottom - ir.top + 1);
            dst->BlitDirtyRect(src, pos, size);
        } else {
            dst->BlitDirtyRect(src, m_dirty.m_position, m_dirty.m_size);
            dst->BlitDirtyRect(src, m_lastDirty.m_position, m_lastDirty.m_size);
        }
    } else if (m_dirty.IsValid()) {
        dst->BlitDirtyRect(src, m_dirty.m_position, m_dirty.m_size);
    } else if (m_lastDirty.IsValid()) {
        dst->BlitDirtyRect(src, m_lastDirty.m_position, m_lastDirty.m_size);
    }
}

RVA(0x001508a0, 0x117)
void CSprite::BltDirtyRegions(CVirtPage* dst, CVirtPage* src, CVirtPage* restoreSrc) {
    if (m_dirty.IsValid() && m_lastDirty.IsValid()) {
        RECT ir;
        if (IntersectRect(&ir, &m_dirty.m_rect, &m_lastDirty.m_rect)) {
            UnionRect(&ir, &m_dirty.m_rect, &m_lastDirty.m_rect);
            CPoint pos(ir.left, ir.top);
            CSize size(ir.right - ir.left + 1, ir.bottom - ir.top + 1);
            dst->BlitDirtyRect(src, pos, size);
        } else {
            dst->BlitDirtyRect(src, m_dirty.m_position, m_dirty.m_size);
            dst->BlitDirtyRect(src, m_lastDirty.m_position, m_lastDirty.m_size);
        }
    } else if (m_dirty.IsValid()) {
        dst->BlitDirtyRect(src, m_dirty.m_position, m_dirty.m_size);
    } else if (m_lastDirty.IsValid()) {
        dst->BlitDirtyRect(src, m_lastDirty.m_position, m_lastDirty.m_size);
    }
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x001509c0, 0xab)
b32 CSprite::IntersectsViewport() {
    if (m_frameImage == NULL) {
        return false;
    }
    i32 left = m_screenX - m_frameImage->GetAnchorX();
    i32 right = m_screenX + m_frameImage->GetAnchorX();
    i32 top = m_screenY - m_frameImage->GetAnchorY();
    i32 bottom = m_screenY + m_frameImage->GetAnchorY();
    if (HasFlags(WWD_GAME_OBJECT_FLAG_WORLD_SPACE)) {
        RECT* r = GetWorld()->GetLevel()->m_mainPlane->GetPlaneViewRect();
        if (right < r->left) {
            return false;
        }
        if (left > r->right) {
            return false;
        }
        if (bottom < r->top) {
            return false;
        }
        return top <= r->bottom;
    } else {
        CFrontPage* g = GetWorld()->GetPageMgr()->GetFrontPage();

        i32 gw = g->GetWidth();
        i32 gh = g->GetHeight();
        if (right < 0) {
            return false;
        }
        if (left >= gw) {
            return false;
        }
        if (bottom < 0) {
            return false;
        }
        return top < gh;
    }
}

RVA(0x00150a70, 0x89)
b32 CSprite::Archive(CArchiver* ar, i32 mode, u32 typeId, long object) {
    if (ar == NULL) {
        return false;
    }
    if (!m_animationCursor.Archive(ar, mode, typeId, object)) {
        return false;
    }
    switch (mode) {
        case SERIAL_SAVE:
            if (!WriteSpriteState(ar)) {
                return false;
            }
            break;
        case SERIAL_LOAD:
            if (!ReadSpriteState(ar)) {
                return false;
            }
            break;
    }
    return CDynamic::Archive(ar, mode, typeId, object) != false;
}

RVA(0x00150b00, 0x12b)
b32 CSprite::WriteSpriteState(CArchiver* ar) {
    if (ar == NULL) {
        return false;
    }
    ar->Write(&m_unusedFrameIndex, sizeof(m_unusedFrameIndex));
    ar->Write(&m_frameIndex, sizeof(m_frameIndex));
    b32 hasFrameImage = false;
    if (m_frameImage != NULL) {
        hasFrameImage = true;
    }
    ar->Write(&hasFrameImage, sizeof(hasFrameImage));

    char tmp[0x100];
    memset(tmp, 0, SERIAL_NAME_LEN);
    if (m_imageSet != NULL) {
        strcpy(tmp, m_imageSet->GetName());
    }
    ar->Write(tmp, SERIAL_NAME_LEN);

    memset(tmp, 0, SERIAL_NAME_LEN);
    strcpy(tmp, GetWorld()->GetSoundMgr()->FindSoundKey(m_soundCue));
    ar->Write(tmp, SERIAL_NAME_LEN);
    return true;
}

RVA(0x00150c30, 0x130)
b32 CSprite::ReadSpriteState(CArchiver* ar) {
    if (ar == NULL) {
        return false;
    }
    ar->Read(&m_unusedFrameIndex, sizeof(m_unusedFrameIndex));
    ar->Read(&m_frameIndex, sizeof(m_frameIndex));
    b32 hasFrameImage;
    ar->Read(&hasFrameImage, sizeof(hasFrameImage));
    m_imageSet = NULL;

    char name[0x100];
    ar->Read(name, SERIAL_NAME_LEN);
    if (strlen(name) != 0) {
        m_imageSet = GetWorld()->FindImageSet(name);
        if (m_imageSet != NULL && hasFrameImage == true) {
            m_frameImage = m_imageSet->GetAt(m_frameIndex);
        }
    }

    m_soundCue = NULL;
    ar->Read(name, SERIAL_NAME_LEN);
    if (strlen(name) != 0) {
        m_soundCue = GetWorld()->GetSoundMgr()->GetSound(name);
    }
    return true;
}
