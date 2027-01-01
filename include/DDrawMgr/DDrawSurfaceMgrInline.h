#ifndef GRUNTZ_DDRAWMGR_DDRAWSURFACEMGRINLINE_H
#define GRUNTZ_DDRAWMGR_DDRAWSURFACEMGRINLINE_H

#include <rva.h>

#include <DDrawMgr/DDrawPaletteRegistry.h>
#include <DDrawMgr/DDrawPlacedWorker.h>
#include <DDrawMgr/DDrawSubMgrPages.h>
#include <DDrawMgr/DDrawSurfaceMgr.h>
#include <DDrawMgr/DDrawWorker.h>
#include <DDrawMgr/DDrawWorkerList.h>
#include <DDrawMgr/DDrawWorkerRegistry.h>
#include <DDrawMgr/DynamicMgr.h>
#include <DDrawMgr/LogicMgr.h>
#include <Gruntz/AniMgr.h>
#include <Gruntz/SoundMgr.h>
#include <Image/CImage.h>
#include <Ints.h>
#include <RezMgr/rezmgr.h>
#include <Utils/MapTyped.h>
#include <Wap32/WapObjInline.h>
#include <Wwd/WwdGameObjectFamilyInline.h>

RVA(0x00157060, 0x16)
inline b32 CTransientDrawItem::IsValid() {
    return CWapObj::IsValid();
}

RVA(0x00157080, 0x19)
inline b32 CTransientDrawItem::SetPosition(i32 x, i32 y) {
    m_renderPassesRemaining = 2;
    return CRenderState::SetPosition(x, y);
}

RVA(0x001570a0, 0x6)
inline unsigned long CTransientPixel::GetType() {
    return CLASSID_TRANSIENT_PIXEL;
}

inline CTransientPixel::CTransientPixel(CWap* owner) : CTransientDrawItem(owner) {
    m_pixelValue = 0;
}

RVA(0x001570d0, 0x39)
inline CTransientPixel::~CTransientPixel() {
    Unload();
}

RVA(0x00157110, 0x20)
inline b32 CTransientPixel::PlacePixel(i32 x, i32 y, i32 pixelValue) {
    m_pixelValue = static_cast<char>(pixelValue);
    return CTransientDrawItem::SetPosition(x, y);
}

RVA(0x00157130, 0x17)
inline void CTransientPixel::Unload() {
    m_pixelValue = 0;
    CRenderState::Unload();
}

RVA(0x00157200, 0xb)
inline b32 CTransientImage::IsValid() {
    return m_image != NULL;
}

RVA(0x00157210, 0x6)
inline unsigned long CTransientImage::GetType() {
    return CLASSID_TRANSIENT_DRAW_ITEM;
}

inline CTransientImage::CTransientImage(CWap* owner) : CTransientDrawItem(owner) {
    m_image = NULL;
}

RVA(0x00157240, 0x3c)
inline CTransientImage::~CTransientImage() {
    Unload();
}

RVA(0x00157280, 0x30)
inline b32 CTransientImage::PlaceImage(i32 x, i32 y, const char* imageSetName, i32 frameIndex) {
    SetImageByName(imageSetName, frameIndex);
    return CTransientDrawItem::SetPosition(x, y);
}

RVA(0x001572b0, 0x38)
inline b32 CTransientImage::PlaceImage(i32 x, i32 y, CImageSet* imageSet, i32 frameIndex) {
    m_image = imageSet->GetAt(frameIndex);
    return CTransientDrawItem::SetPosition(x, y);
}

RVA(0x001572f0, 0x20)
inline b32 CTransientImage::PlaceImage(i32 x, i32 y, CImage* image) {
    m_image = image;
    return CTransientDrawItem::SetPosition(x, y);
}

RVA(0x00157310, 0x1a)
inline void CTransientImage::Unload() {
    m_image = NULL;
    CRenderState::Unload();
}

RVA(0x00156cd0, 0x16)
inline b32 CDDrawPaletteRegistry::IsValid() {
    return CWapObj::IsValid();
}

RVA(0x00156cf0, 0x6)
inline unsigned long CDDrawPaletteRegistry::GetType() {
    return CLASSID_PALETTE_REGISTRY;
}

inline CDDrawPaletteRegistry::CDDrawPaletteRegistry(CWap* owner) : CWapObj(owner, 0, 0) {
    m_activePalette = NULL;
}

RVA(0x00156d20, 0x82)
inline CDDrawPaletteRegistry::~CDDrawPaletteRegistry() {
    Unload();
}

RVA(0x00156db0, 0x6)
inline b32 CDDrawPaletteRegistry::IsReady() {
    return true;
}

RVA(0x00156dc0, 0x16)
inline b32 CImageSetRegistry::IsValid() {
    return CWapObj::IsValid();
}

RVA(0x00156de0, 0x6)
inline unsigned long CImageSetRegistry::GetType() {
    return CLASSID_IMAGE_SET_REGISTRY;
}

inline CImageSetRegistry::CImageSetRegistry(CWap* owner) : CWapObj(owner, 0, 0) {}

RVA(0x00156e10, 0x68)
inline CImageSetRegistry::~CImageSetRegistry() {
    Unload();
}

RVA(0x00156e80, 0x38)
inline b32 CImageSetRegistry::LoadImageSetsFromDirectory(CRezMgr* parser, const char* key) {
    CRezDir* result = parser->GetRootDir()->GetDir(key);

    if (result != NULL) {
        return LoadImageSetsFromTree(result, "", "_");
    }
    return false;
}

RVA(0x00156ec0, 0x40)
inline void CImageSetRegistry::RemoveByKey(const char* key) {
    CImageSet* worker = MapFind<CImageSet>(m_imageSetsByName, key);
    if (worker != NULL) {
        m_imageSetsByName.RemoveKey(key);
        delete worker;
    }
}

RVA(0x00156f00, 0x16)
inline b32 CTransientDrawList::IsValid() {
    return CWapObj::IsValid();
}

RVA(0x00156f20, 0x6)
inline unsigned long CTransientDrawList::GetType() {
    return CLASSID_TRANSIENT_DRAW_LIST;
}

inline CTransientDrawList::CTransientDrawList(CWap* owner) : CWapObj(owner, 0, 0) {}

RVA(0x00156f50, 0x68)
inline CTransientDrawList::~CTransientDrawList() {
    Unload();
}

RVA(0x00156fc0, 0x6)
inline b32 CTransientDrawList::IsReady() {
    return true;
}

RVA(0x00156fd0, 0x8b)
inline CTransientPixel* CTransientDrawList::AddPixel(i32 x, i32 y, i32 pixelValue) {
    CTransientPixel* item = new CTransientPixel(GetWorld());
    if (!item->PlacePixel(x, y, pixelValue)) {
        if (item != NULL) {
            delete item;
        }
        return NULL;
    }
    m_items.AddTail(item);
    return item;
}

RVA(0x00157150, 0xa5)
inline CTransientImage*
CTransientDrawList::AddImage(i32 x, i32 y, const char* imageSetName, i32 frameIndex, i32 addHead) {
    CTransientImage* item = new CTransientImage(GetWorld());
    if (!item->PlaceImage(x, y, imageSetName, frameIndex)) {
        if (item != NULL) {
            delete item;
        }
        return NULL;
    }
    if (addHead & 1) {
        m_items.AddHead(item);
    } else {
        m_items.AddTail(item);
    }
    return item;
}

RVA(0x00157330, 0xa5)
inline CTransientImage*
CTransientDrawList::AddImage(i32 x, i32 y, CImageSet* imageSet, i32 frameIndex, i32 addHead) {
    CTransientImage* item = new CTransientImage(GetWorld());
    if (!item->PlaceImage(x, y, imageSet, frameIndex)) {
        if (item != NULL) {
            delete item;
        }
        return NULL;
    }
    if (addHead & 1) {
        m_items.AddHead(item);
    } else {
        m_items.AddTail(item);
    }
    return item;
}

RVA(0x001573e0, 0xa0)
inline CTransientImage* CTransientDrawList::AddImage(i32 x, i32 y, CImage* image, i32 addHead) {
    CTransientImage* item = new CTransientImage(GetWorld());
    if (!item->PlaceImage(x, y, image)) {
        if (item != NULL) {
            delete item;
        }
        return NULL;
    }
    if (addHead & 1) {
        m_items.AddHead(item);
    } else {
        m_items.AddTail(item);
    }
    return item;
}

RVA(0x00157480, 0x1e)
inline b32 CDisplayBuffers::IsValid() {
    return m_backBuffer != NULL && m_overlayBuffer != NULL && m_frontSurface != NULL;
}

RVA(0x001574a0, 0x6)
inline unsigned long CDisplayBuffers::GetType() {
    return CLASSID_DISPLAY_BUFFERS;
}

inline CDisplayBuffers::CDisplayBuffers(CWap* owner) : CWapObj(owner, 0, 0) {
    m_frontSurface = NULL;
    m_backBuffer = NULL;
    m_overlayBuffer = NULL;
}

RVA(0x001574d0, 0x5b)
inline CDisplayBuffers::~CDisplayBuffers() {
    Unload();
}

RVA(0x00157530, 0x17)
inline b32 CSoundMgr::IsValid() {
    return m_soundStream != NULL || m_silentMode != false;
}

inline CSoundMgr::CSoundMgr(CWap* owner) : CWapObj(owner, 0, 0) {
    m_soundStream = NULL;
    m_defaultReplayDelayMs = 0;
}

RVA(0x00157570, 0x68)
inline CSoundMgr::~CSoundMgr() {

    Unload();
}

RVA(0x001575e0, 0x16)
inline b32 CDynamicMgr::IsValid() {
    return CWapObj::IsValid();
}

RVA(0x00157600, 0x6)
inline unsigned long CDynamicMgr::GetType() {
    return CLASSID_CHILDGROUP;
}

inline CDynamicMgr::CDynamicMgr(CWap* owner) : CWapObj(owner, 0, 0) {
    m_walkCursor = NULL;
    m_spriteScanCursor = NULL;
}

RVA(0x00157630, 0x82)
inline CDynamicMgr::~CDynamicMgr() {
    Unload();
}

RVA(0x001576c0, 0x6)
inline b32 CDynamicMgr::IsReady() {
    return true;
}

RVA(0x001576d0, 0x16)
inline b32 CLogicMgr::IsValid() {
    return CWapObj::IsValid();
}

RVA(0x001576f0, 0x6)
inline unsigned long CLogicMgr::GetType() {
    return CLASSID_LOGICRECORDREGISTRY;
}

inline CLogicMgr::CLogicMgr(CWap* owner) : CWapObj(owner, 0, 0) {}

RVA(0x00157720, 0x68)
inline CLogicMgr::~CLogicMgr() {
    Unload();
}

RVA(0x00157790, 0x6)
inline b32 CLogicMgr::IsReady() {
    return true;
}

RVA(0x001577a0, 0x16)
inline b32 CAniMgr::IsValid() {
    return CWapObj::IsValid();
}

inline CAniMgr::CAniMgr(CWap* owner) : CWapObj(owner, 0, 0) {}

RVA(0x001577e0, 0x68)
inline CAniMgr::~CAniMgr() {
    Unload();
}

#endif // GRUNTZ_DDRAWMGR_DDRAWSURFACEMGRINLINE_H
