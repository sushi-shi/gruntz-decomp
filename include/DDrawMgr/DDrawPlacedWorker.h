#ifndef GRUNTZ_DDRAWMGR_DDRAWPLACEDWORKER_H
#define GRUNTZ_DDRAWMGR_DDRAWPLACEDWORKER_H

#include <rva.h>

#include <Gruntz/ResolveNode.h>
#include <Ints.h>
#include <Wap32/CoordUnset.h>
#include <Wap32/WapObj.h>

#include <stddef.h>

class CWap;

class CImage;
class CImageSet;

class CVirtPage;

// @identity-TODO: original class spelling is unavailable; runtime class is inherited.
class CTransientDrawItem : public CRenderState {
public:
    CTransientDrawItem(CWap* owner) : CRenderState(owner, 0, 0) {}
    virtual ~CTransientDrawItem() OVERRIDE {
        Unload();
    }

    virtual i32 IsValid() OVERRIDE;

    virtual i32 SetPosition(i32 x, i32 y) OVERRIDE;

    virtual void Render(CVirtPage* backBuffer, CVirtPage* overlay);

    i32 m_renderPassesRemaining;
};

// @identity-TODO: original class spelling is unavailable; runtime class is inherited.
struct CTransientPixel : public CTransientDrawItem {
    CTransientPixel(CWap* owner);
    virtual ~CTransientPixel() OVERRIDE;

    virtual void Unload() OVERRIDE;
    virtual unsigned long GetType() OVERRIDE;

    virtual void Render(CVirtPage* backBuffer, CVirtPage* overlay) OVERRIDE;
    virtual i32 PlacePixel(i32 x, i32 y, i32 pixelValue);

    char m_pixelValue;
};

// @identity-TODO: original class spelling is unavailable; runtime class is inherited.
struct CTransientImage : public CTransientDrawItem {
    CTransientImage(CWap* owner);
    virtual ~CTransientImage() OVERRIDE;

    virtual i32 IsValid() OVERRIDE;
    virtual void Unload() OVERRIDE;
    virtual unsigned long GetType() OVERRIDE;

    virtual void Render(CVirtPage* backBuffer, CVirtPage* overlay) OVERRIDE;
    virtual i32 PlaceImage(i32 x, i32 y, const char* imageSetName, i32 frameIndex);
    virtual i32 PlaceImage(i32 x, i32 y, CImageSet* imageSet, i32 frameIndex);
    virtual i32 PlaceImage(i32 x, i32 y, CImage* image);

    i32 SetImageByName(const char* imageSetName, i32 frameIndex);

    CImage* m_image;
};

#endif // GRUNTZ_DDRAWMGR_DDRAWPLACEDWORKER_H
