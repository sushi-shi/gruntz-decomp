#include <rva.h>

#include <Enums.h>
#include <Gruntz/PickupType.h>

GZ_ENUM_BEGIN(ActionOptionButtonState)
    ACTIONOPTION_HIDDEN = 0,
    ACTIONOPTION_NORMAL = 1,
    ACTIONOPTION_SELECTED = 2,
    ACTIONOPTION_DISABLED = 3
GZ_ENUM_END(ActionOptionButtonState)

GZ_ENUM_BEGIN(ActionOptionHit)
    ACTIONOPTION_HIT_NONE = 0,
    ACTIONOPTION_HIT_TOOL = 2,
    ACTIONOPTION_HIT_TOY = 3
GZ_ENUM_END(ActionOptionHit)

class CArchiver;

class CImage;
class CImageSet;

class CActionOptions {
public:
    CActionOptions();
    b32 Init(
        ActionOptionButtonState primaryState,
        ActionOptionButtonState secondaryState,
        i32 x,
        i32 y,
        i32 playerIndex,
        i32 unitIndex
    );
    void Term();
    b32 Update(unsigned long unusedDeltaMs);
    b32 Refresh();
    b32 Draw();
    b32 OnMouseMove(i32 mx, i32 my);
    i32 GetAction(i32 mx, i32 my);
    void TurnOff();
    b32 Save(CArchiver* ar);
    b32 Init();

    int Load(CArchiver* s);

    b32 IsActive() const {
        return m_active;
    }

    CPoint GetUnitId() const {
        return m_unitId;
    }

    CPoint m_unitId;
    i32 m_screenX;
    i32 m_screenY;
    CImage* m_menuBarImage;

    ActionOptionButtonState m_buttonState[2];
    CImage* m_buttonFrame[2];
    PickupType m_buttonIcon[2];
    b32 m_active;
    CImageSet* m_normChipz;
    CImageSet* m_highChipz;
    CImageSet* m_greyChipz;
    b32 m_loaded;
};
