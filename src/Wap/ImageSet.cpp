#include <Wap/StdAfx.h>

#include <rva.h>

#include <Wap/ImageSet.h>

#include <DDrawMgr/ColorDepth.h>
#include <DDrawMgr/DDSurface.h>
#include <Enums.h>
#include <Ints.h>
#include <RezMgr/rezmgr.h>
#include <SafeDelete.h>
#include <ShadeBlit/DDrawShadeBlit.h>
#include <Wap/CImage.h>
#include <Wap/Wap.h>
#include <Wap/WapFindInline.h>
#include <Wap32/WapObj.h>

#include <ddraw.h>
#include <string.h>

RVA(0x00151eb0, 0x43)
void CImageSet::Term() {
    for (i32 i = 0; i < m_frames.GetSize(); i++) {
        CImage* el = static_cast<CImage*>(m_frames.GetAt(i));
        if (el != NULL) {
            delete el;
        }
    }
    m_frames.RemoveAll();

    m_minIndex = 99999;
    m_maxIndex = 0;
}

RVA(0x00151f00, 0xa4)
CImage* CImageSet::InsertFrame(CRezItm* src, i32 n, b32 keyed) {
    if (n < m_frames.GetSize() && static_cast<CImage*>(m_frames.GetAt(n)) != NULL) {
        return NULL;
    }

    CImage* worker = new CImage(n, Owner());
    if (!worker->Resolve(src, keyed)) {
        if (worker) {
            delete worker;
        }
        return NULL;
    }
    AddFrameAt(worker, n);
    return worker;
}

RVA(0x00151fb0, 0xa4)
CImage* CImageSet::LoadFrame(char* path, i32 index, b32 keyed) {
    if (index < m_frames.GetSize() && static_cast<CImage*>(m_frames.GetAt(index)) != NULL) {
        return NULL;
    }

    CImage* nf = new CImage(index, Owner());

    if (nf->Create(path, keyed) == false) {
        if (nf != NULL) {
            delete nf;
        }
        return NULL;
    }

    AddFrameAt(nf, index);
    return nf;
}

RVA(0x00152060, 0xab)
CImage*
CImageSet::CreateDescriptorFrame(PidHeader* desc, FileImageFormat mode, i32 index, u32 size) {
    if (index < m_frames.GetSize() && static_cast<CImage*>(m_frames.GetAt(index)) != NULL) {
        return NULL;
    }

    CImage* nf = new CImage(index, Owner());

    if (nf->LoadDispatch(desc, mode, size, true) == false) {
        if (nf != NULL) {
            delete nf;
        }
        return NULL;
    }

    AddFrameAt(nf, index);
    return nf;
}

RVA(0x00152110, 0xa9)
CImage* CImageSet::CreateBlankFrame(i32 width, i32 height, i32 index, b32 keyed) {
    if (index < m_frames.GetSize() && static_cast<CImage*>(m_frames.GetAt(index)) != NULL) {
        return NULL;
    }

    CImage* nf = new CImage(index, Owner());

    if (nf->CreateBlankSurface(width, height, keyed) == false) {
        if (nf != NULL) {
            delete nf;
        }
        return NULL;
    }

    AddFrameAt(nf, index);
    return nf;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x001521c0, 0x2b)
void CImageSet::AddFrameAt(CObject* elem, i32 index) {
    m_frames.SetAtGrow(index, elem);
    if (index < m_minIndex) {
        m_minIndex = index;
    }
    if (index > m_maxIndex) {
        m_maxIndex = index;
    }
}

RVA(0x001521f0, 0xbc)
i32 CImageSet::LoadFramesFromDir(CRezDir* tab) {
    i32 count = 0;
    CRezTyp* sym = tab->GetFirstType();
    while (sym != NULL) {
        CRezItm* val = tab->GetFirstItem(sym);
        while (val != NULL) {
            char* p = val->GetName();
            while (*p != 0) {
                if (*p >= '0' && *p <= '9') {
                    break;
                }
                p++;
            }
            i32 fi = atoi(p);
            if (InsertFrame(val, fi, true) != NULL) {
                count++;
            }
            val = tab->GetNextItem(val);
            if ((GetWorld()->m_flags & WAP_SINGLE_FRAME_IMAGE_SETS) && count > 0) {
                val = NULL;
            }
        }
        sym = tab->GetNextType(sym);
        if ((GetWorld()->m_flags & WAP_SINGLE_FRAME_IMAGE_SETS) && count > 0) {
            sym = NULL;
        }
    }
    return count;
}

RVA(0x001522b0, 0xf7)
i32 CImageSet::ReloadFramesFromDir(CRezDir* tab) {

    i32 matched = 0;
    i32 liveFrames = 0;
    i32 n = m_frames.GetSize();
    for (i32 i = 0; i < n; i++) {
        if (GetAt(i) != NULL) {
            liveFrames++;
        }
    }
    CRezTyp* sym = tab->GetFirstType();
    while (sym != NULL) {
        CRezItm* val = tab->GetFirstItem(sym);
        while (val != NULL) {
            GZ_ENUM_RETURN(RezTypeTag, u32)
            tag = (static_cast<CRezItm*>(val))->GetType();
            if (tag == REZ_TAG_PCX || tag == REZ_TAG_BMP || tag == REZ_TAG_RID
                || tag == REZ_TAG_PID) {
                char* p = val->GetName();
                while (*p != 0) {
                    if (*p >= '0' && *p <= '9') {
                        break;
                    }
                    p++;
                }
                i32 fi = atoi(p);
                if (ReloadFrame(static_cast<CRezItm*>(val), fi, true) == false) {
                    return IMAGE_RELOAD_FAILED;
                }
                matched++;
            }
            val = tab->GetNextItem(val);
        }
        sym = tab->GetNextType(sym);
    }
    return (matched >= liveFrames) ? matched : IMAGE_RELOAD_FAILED;
}

RVA(0x001523b0, 0x3b)
b32 CImageSet::ReloadFrame(CRezItm* rec, i32 n, b32 keyed) {
    CImage* el = GetAt(n);
    if (el == NULL) {
        return false;
    }
    return el->Reload(rec, keyed) != false;
}

RVA(0x001523f0, 0x82)
i32 CImageSet::GetMemoryUsage(b32 raw) {
    i32 sum = 0;
    for (i32 i = m_minIndex; i <= m_maxIndex; i++) {
        CImage* frame = GetAt(i);
        if (frame) {
            i32 size = frame->GetHeight() * frame->GetWidth();
            if (frame->m_surface && frame->m_surface->GetBitDepth() == BPP_RGB_16) {
                size += size;
            }
            if (frame->m_surface && frame->m_surface->GetBitDepth() == BPP_RGB_24) {
                size = size * 3;
            }
            if (frame->GetShadeBlitter()) {
                size = frame->GetShadeBlitter()->m_rleLen;
            }
            if (raw == false) {
                size += 0x34;
            }
            sum += size;
        }
    }
    return sum;
}

RVA(0x00152480, 0x4e)
i32 CImageSet::SetAllShadeModes(ShadeMode mode) {
    i32 count = 0;
    for (i32 i = m_minIndex; i <= m_maxIndex; i++) {
        CImage* frame = GetAt(i);
        if (frame && frame->GetShadeBlitter()) {
            frame->GetShadeBlitter()->Select(mode, NULL);
            count++;
        }
    }
    return count;
}

RVA(0x001524d0, 0x41)
i32 CImageSet::SetAllLightLevels(i32 value) {
    i32 count = 0;
    for (i32 i = m_minIndex; i <= m_maxIndex; i++) {
        CImage* frame = GetAt(i);
        if (frame && frame->GetShadeBlitter()) {
            frame->GetShadeBlitter()->m_light = value;
            count++;
        }
    }
    return count;
}

RVA(0x00152520, 0x4b)
i32 CImageSet::SetAllShadeTables(CShadeTable* shadeTable) {
    if (!shadeTable) {
        return 0;
    }
    i32 count = 0;
    for (i32 i = m_minIndex; i <= m_maxIndex; i++) {
        CImage* frame = GetAt(i);
        if (frame && frame->GetShadeBlitter()) {
            frame->GetShadeBlitter()->m_shadeTable = shadeTable;
            count++;
        }
    }
    return count;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00152570, 0x24)
ShadeMode CImageSet::GetFirstFrameShadeMode() {
    CImage* frame = static_cast<CImage*>(m_frames.GetAt(m_minIndex));
    if (frame == NULL) {
        return SHADE_COPY;
    }
    CDDrawShadeBlit* fmt = frame->GetShadeBlitter();
    if (fmt == NULL) {
        return SHADE_COPY;
    }
    return fmt->m_shadeMode;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x001525a0, 0x1f)
i32 CImageSet::GetFirstFrameLightLevel() {
    CImage* frame = static_cast<CImage*>(m_frames.GetAt(m_minIndex));
    if (frame == NULL) {
        return 1;
    }
    CDDrawShadeBlit* fmt = frame->GetShadeBlitter();
    if (fmt == NULL) {
        return 0;
    }
    return fmt->m_light;
}

RVA(0x001525c0, 0x76)
b32 CImageSet::FindFrame(CImage* frame, char* outName, i32* outIndex) {
    if (frame) {
        for (i32 i = 0; i < m_frames.GetSize(); i++) {
            CImage* cur = static_cast<CImage*>(m_frames.GetAt(i));
            if (cur && cur == frame) {
                if (outName) {
                    strcpy(outName, m_name);
                }
                if (outIndex) {
                    *outIndex = i;
                }
                return true;
            }
        }
    }
    return false;
}
