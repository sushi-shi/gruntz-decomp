#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/ActionArea.h>

#include <Gruntz/ActionAreaOwner.h>
#include <Gruntz/ActNameRegistry.h>
#include <Gruntz/ActReg.h>
#include <Gruntz/ActRegistry.h>
#include <Gruntz/GameObjectLogicTypes.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/HaznColl.h>
#include <Gruntz/LogicRecordHandler.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/LogicTypeTableInline.h>
#include <Gruntz/ObjTypeRegistrars.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/SortKeyLayer.h>
#include <Gruntz/SpriteStateFlags.h>
#include <Gruntz/TypeKeyColl.h>
#include <Gruntz/UserLogic.h>
#include <Image/ImageSet.h>
#include <Io/FileMem.h>
#include <ZTools/BitSet.h>
#include <ZTools/ZDArray.h>

RVA(0x00007c60, 0xf1)
i32 DispatchActionAreaLogic(CGameObject* owner) {
    LOGIC_RECORD_DISPATCH(CActionArea)
}

RVA(0x00007da0, 0x17e)
CActionArea::CActionArea(CGameObject* obj) : CUserLogic(obj, CUserLogic::INLINE_BASE), CWapX(obj) {
    SetImageSetByName("GAME_ACTIONAREA_RED");
    SET_ANIMATION_ACT("A");
    CWwdSpriteObject* sprite = m_object;
    sprite->SetSortKey(SORTKEY_ACTION_AREA);
    m_dimming = 1;
    m_pulseTimer.m_intervalLo = 0;
    m_pulseTimer.m_intervalHi = 0;
    Hide();
}

RVA_COMPGEN(0x00007fa0, 0x1e, ??_GCActionArea@@UAEPAXI@Z)
RVA_COMPGEN(0x00007fd0, 0x44, ??1CActionArea@@UAE@XZ)

RVA_DYNINIT(0x00008040, 0xa, CActRegPool<CActionArea>::s_table)
RVA_DYNINIT(0x00008060, 0x15, CActRegPool<CActionArea>::s_table)
RVA_DYNINIT(0x00008090, 0xe, CActRegPool<CActionArea>::s_table)
RVA_DYNINIT(0x000080b0, 0x1f, CActRegPool<CActionArea>::s_table)
template<> DATA(0x00229388)
CActReg CActRegPool<CActionArea>::s_table(ACT_ID_FIRST, ACT_ID_LAST);

RVA(0x000080e0, 0x102)
void CActionArea::FireActivation(i32 coord) {
    DispatchRegisteredAct(this, coord);
}

RVA(0x00008240, 0x18d)
void CProjActObj::RegisterType() {
    ACT_NAME_ID(id, "A")

    CActRegPool<CActionArea>::s_table[id] =
        static_cast<CActHandler>(&CActionArea::UpdateLightPulse);
}

RVA(0x00008440, 0xfe)
i32 CActionArea::UpdateLightPulse() {
    ClockInterval* pulseTimer = &m_pulseTimer;
    i32* dimming = &m_dimming;
    if (pulseTimer->Expired()) {
        *dimming = (*dimming == 0);
        pulseTimer->Start(0x1f4);
    }
    if (*dimming != 0) {
        double elapsedMs = static_cast<double>(pulseTimer->Elapsed());
        m_wwdObject->GetImageSet()->SetAllLightLevels(
            static_cast<i32>(((1.0 - elapsedMs * 0.002) * 50.0 - (-155.0)))
        );
    } else {
        double elapsedMs = static_cast<double>(pulseTimer->Elapsed());
        m_wwdObject->GetImageSet()->SetAllLightLevels(
            static_cast<i32>((elapsedMs * 0.1 - (-155.0)))
        );
    }
    return 0;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00008580, 0x5e)
i32 CActionArea::ApplyColor(i32 owner) {
    switch (static_cast<ActionAreaOwner>(owner)) {
        case ACTION_AREA_BLUE_OWNER: {
            SetImageSetByName("GAME_ACTIONAREA_BLUE");

            CImageSet* imageSet = m_wwdObject->GetImageSet();
            imageSet->SetAllShadeModes(SHADE_ALPHA_16);
            break;
        }
        case ACTION_AREA_RED_OWNER: {
            SetImageSetByName("GAME_ACTIONAREA_RED");

            CImageSet* imageSet = m_wwdObject->GetImageSet();
            imageSet->SetAllShadeModes(SHADE_ALPHA_16);
            break;
        }
        default:
            return 0;
    }
    m_wwdObject->Show();
    return 1;
}

RVA(0x00008600, 0xcd)
i32 CActionArea::SerializeDispatch(
    CFileMemBase* ar,
    SerialMode mode,
    LogicTypeId typeId,
    CGameObject* object
) {
    if (ar == NULL) {
        return 0;
    }
    SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE_OR_RETURN(ar, mode, typeId, object)
    m_pulseTimer.Serialize(ar, mode, typeId, object);
    switch (mode) {
        case SERIAL_SAVE:
            ar->Write(&m_dimming, sizeof(m_dimming));
            break;
        case SERIAL_LOAD:
            ar->Read(&m_dimming, sizeof(m_dimming));
            break;
    }
    return 1;
}

RVA_COMPGEN(0x00008710, 0x2b, ??0?$zDArray@P8CUserLogic@@AEHXZ@@QAE@HH@Z)
RVA_COMPGEN(0x00008750, 0x15, ??1?$zDArray@P8CUserLogic@@AEHXZ@@UAE@XZ)
RVA_COMPGEN(0x00008780, 0x1e, ??_G?$zDArray@P8CUserLogic@@AEHXZ@@UAEPAXI@Z)

RVA_COMPGEN(0x000087b0, 0x7, ??1CUserBase@@UAE@XZ)
RVA_COMPGEN(0x00008810, 0x20, ??_GCUserBase@@UAEPAXI@Z)

RVA_COMPGEN(0x00008860, 0x44, ??1CUserLogic@@UAE@XZ)
RVA_COMPGEN(0x00008a10, 0x1e, ??_GCUserLogic@@UAEPAXI@Z)
