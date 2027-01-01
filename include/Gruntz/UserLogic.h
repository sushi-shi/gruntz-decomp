#ifndef GRUNTZ_USERLOGIC_H
#define GRUNTZ_USERLOGIC_H

#include <rva.h>

#include <ButeMgr/ButeMgr.h>
#include <DDrawMgr/Logic.h>
#include <Enums.h>
#include <Gruntz/AniAdvanceCursor.h>
#include <Gruntz/AniMgr.h>
#include <Gruntz/CoordNode.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/SoundMgr.h>
#include <Gruntz/TypeKeyColl.h>
#include <Gruntz/WwdGridIter.h>
#include <Wap/Dynamic.h>
#include <Wap/Wap.h>
#include <Wap32/TileGeometry.h>
#include <Wwd/WwdGameObjectFlags.h>
#include <ZTools/BitSet.h>

template<class T> class zDArray;
class CDynamic;
class CSound;
class CVirtPage;
class CUserLogic;

class CImageSet;

class CImage;

extern b32 g_logicTypesRegistered;

class CArchiver;

class CUserBase {
public:
    virtual ~CUserBase() {}
    RVA(0x000087d0, 0x8)
    virtual i32 Archive(CArchiver*, i32, u32, long) {
        return 1;
    }
    RVA(0x000087f0, 0x3)
    virtual unsigned long GetUserClassType() {
        return LOGIC_UNSET;
    }
};

inline void ScreenTile(Coord* pos) {
    pos->m_x >>= TILE_SHIFT_PX;
    pos->m_y >>= TILE_SHIFT_PX;
}

class CUserLogic : public CUserBase {
public:
    RVA(0x000138d0, 0x4b)
    CUserLogic() {}
    CUserLogic(CDynamic* obj);
    virtual i32 Archive(CArchiver*, i32, u32, long) OVERRIDE;
    RVA(0x00008840, 0x4)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_NONE;
    }
    virtual ~CUserLogic() OVERRIDE {}

    virtual void StepBehavior(char* animationActName);

    virtual void ProcessState(u32 id);

    virtual void FinalizeStep(char* name);

    RVA(0x000088d0, 0x1)
    virtual void Create() {}
    RVA(0x000088f0, 0x6)
    virtual i32 Hit() {
        return 1;
    }
    RVA(0x00008910, 0x6)
    virtual i32 Bump() {
        return 1;
    }

    RVA(0x00008930, 0x6)
    virtual i32 Attack() {
        return 1;
    }

    RVA(0x00008950, 0x1)
    virtual void Deactivate() {}
    RVA(0x00008970, 0x1)
    virtual void Term() {}
    RVA(0x00008990, 0x1)
    virtual void ArchiveLoad() {}
    RVA(0x000089b0, 0x1)
    virtual void ArchiveSave() {}
    RVA(0x000089d0, 0x1)
    virtual void ArchivePreSave() {}
    RVA(0x000089f0, 0x1)
    virtual void ArchivePostLoad() {}

    CSprite* const& GetSpriteObject() const {
        return m_object;
    }

    CSprite* GetOwnObject() const {
        if (m_object == NULL) {
            return NULL;
        }
        return m_object;
    }

    RVA(0x00029a50, 0x15)
    void GetScreenPos(Coord* out) {
        POINT pos;
        pos.x = m_object->GetScreenX();
        pos.y = m_object->GetScreenY();
        out->m_x = pos.x;
        out->m_y = pos.y;
    }

    void GetScreenTile(Coord* out) {
        GetScreenPos(out);
        ScreenTile(out);
    }

    i32 GetTileX() {
        Coord pos;
        GetScreenPos(&pos);
        return pos.m_x >> TILE_SHIFT_PX;
    }

    i32 GetTileY() {
        Coord pos;
        GetScreenPos(&pos);
        return pos.m_y >> TILE_SHIFT_PX;
    }

    RVA(0x00031c70, 0x1d)
    Coord GetScreenTile() {
        Coord tile;
        GetScreenTile(&tile);
        return tile;
    }

    void BuildLogicTypeTable(CDynamic* obj);

    void LoadGruntTuningConstants(i32);

    const CString& GetAnimationActName() const {
        return ::GetAnimationActName(m_logicRecord->EventCode());
    }

    bool IsAnimationAct(const char* name) const {
        return GetAnimationActName() == name;
    }

    bool IsNotAnimationAct(const char* name) const {
        return GetAnimationActName() != name;
    }

    typedef i32 (CUserLogic::*ActCallback)();
    ActCallback m_deferredCallback;
    ActCallback m_gatedCallback;
    CDynamic* m_logicObject;

    CSprite* m_object;

    CLogic* m_logicRecord;
    zBitSet m_actBits;
    i32 m_gatedCallbackCode;
    // @identity-TODO: initialized to 2 and save-streamed; callback dispatch does
    // not read it, so the neighboring callback state does not establish its role.
    i32 m_reserved2c;

    i32 m_previousAnimationActId;
};

typedef i32 (CUserLogic::*CActHandler)();

#define SET_ANIMATION_ACT(key)                                                                     \
    m_previousAnimationActId = m_logicRecord->m_eventCode;                                         \
    m_logicRecord->m_eventCode = ActFindId(key)

#define APPLY_NAME_INLINE(name) m_wwdObject->SetImageSetByName(name)

#define APPLY_LOOKUP_SPRITE_INLINE(name, frame) m_wwdObject->SetImageFrameByName(name, frame)

#define ADVANCE_CURRENT_ANIMATION_CURSOR(cursor, elapsed)                                          \
    m_wwdObject->GetAnimationCursor().Advance(elapsed);                                            \
    CAniAdvanceCursor* cursor = &m_wwdObject->GetAnimationCursor();

#define DECLARE_FIRST_ANIMATION_FRAME(frame, animation, record)                                    \
    CAni* animation = m_wwdObject->m_animationCursor.m_animation;                                  \
    CAniFrameRecord* record = animation->RecordAt(0);                                              \
    i32 frame = record->m_frameParameter;

#define SET_OBJECT_FLAGS_INLINE(bits) m_wwdObject->AddFlags(bits)

#define HIDE_OBJECT_INLINE() m_wwdObject->Hide()

#define INITIALIZE_DEFAULT_CYCLE_ANIMATION                                                         \
    SET_ANIMATION_ACT("A");                                                                        \
    if (m_wwdObject->GetAnimationCursor().GetAnimation() == NULL) {                                \
        SwitchAnimationByName("GAME_CYCLE100", 0);                                                 \
    }

#define MARK_OBJECT_COMPLETE_IF(condition)                                                         \
    if (condition) {                                                                               \
        SET_OBJECT_FLAGS_INLINE(0x10000);                                                          \
    }

#define APPLY_FIRST_ANIMATION_FRAME_SPRITE(name, animation, record)                                \
    CAni* animation = m_wwdObject->m_animationCursor.GetAnimation();                               \
    CAniFrameRecord* record = animation->RecordAt(0);                                              \
    APPLY_LOOKUP_SPRITE_INLINE(name, record->m_frameParameter);

#define SET_OBJECT_AREA(value)                                                                     \
    m_object->m_hitRect.left = value;                                                              \
    m_object->m_hitRect.right = value;                                                             \
    m_object->m_hitRect.top = value;                                                               \
    m_object->m_hitRect.bottom = value;

#define CLEAR_OBJECT_AREA                                                                          \
    m_object->m_hitRect.left = 0;                                                                  \
    m_object->m_hitRect.right = 0;                                                                 \
    m_object->m_hitRect.top = 0;                                                                   \
    m_object->m_hitRect.bottom = 0;

#define SERIALIZE_USER_LOGIC_OR_RETURN(ar, mode, typeId, object)                                   \
    if (!CUserLogic::Archive(ar, mode, typeId, object)) {                                          \
        return 0;                                                                                  \
    }

#define SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE(ar, mode, typeId, object)                         \
    SERIALIZE_USER_LOGIC_OR_RETURN(ar, mode, typeId, object)                                       \
    return CWapX::Archive(ar, mode, typeId, object) != 0;

#define SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE_OR_RETURN(ar, mode, typeId, object)               \
    SERIALIZE_USER_LOGIC_OR_RETURN(ar, mode, typeId, object)                                       \
    if (!CWapX::Archive(ar, mode, typeId, object)) {                                               \
        return 0;                                                                                  \
    }

#define SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE_FROM(baseAr, stateAr, mode, typeId, object)       \
    if (!CUserLogic::Archive(baseAr, mode, typeId, object)) {                                      \
        return 0;                                                                                  \
    }                                                                                              \
    return CWapX::Archive(stateAr, mode, typeId, object) != 0;

#define SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE_FROM_OR_RETURN(                                   \
    baseAr,                                                                                        \
    stateAr,                                                                                       \
    mode,                                                                                          \
    typeId,                                                                                        \
    object                                                                                         \
)                                                                                                  \
    if (!CUserLogic::Archive(baseAr, mode, typeId, object)) {                                      \
        return 0;                                                                                  \
    }                                                                                              \
    if (!CWapX::Archive(stateAr, mode, typeId, object)) {                                          \
        return 0;                                                                                  \
    }

#define USERLOGIC_ATTACH_TO_OBJECT(obj)                                                            \
    m_logicObject = (obj);                                                                         \
    m_object = static_cast<CSprite*>(obj);                                                         \
    m_logicRecord = (obj)->GetLogicRecord();                                                       \
    {                                                                                              \
        zBitSet tmp("", 0);                                                                        \
        m_actBits = tmp;                                                                           \
    }                                                                                              \
    if (!g_logicTypesRegistered) {                                                                 \
        BuildLogicTypeTable(m_logicObject);                                                        \
        g_logicTypesRegistered = true;                                                             \
    }                                                                                              \
    m_object->AddLogicHit("LogicHit");                                                             \
    m_object->AddLogicAttack("LogicAttack");                                                       \
    m_object->AddLogicBump("LogicBump");                                                           \
    m_deferredCallback = 0;                                                                        \
    m_gatedCallback = 0;                                                                           \
    m_gatedCallbackCode = IDX(ACT_NONE);                                                           \
    m_reserved2c = 2;

RVA(0x00058cd0, 0x195)
inline CUserLogic::CUserLogic(CDynamic* obj) {
    USERLOGIC_ATTACH_TO_OBJECT(obj);
}

class CWapX {
public:
    CWapX() {}
    CWapX(CDynamic* obj) {
        m_gameObject = obj;
        m_wwdObject = static_cast<CSprite*>(obj);
        m_ownerLogicRecord = obj->GetLogicRecord();
    }
    ~CWapX();

    i32 Archive(CArchiver* archive, i32 mode, u32 unusedTypeId, long object);

    CDynamic* m_gameObject;
    CSprite* m_wwdObject;

    CLogic* m_ownerLogicRecord;

    class CAni* m_previousAnimation;
    char m_blob[0x10];

    void Hide() {
        m_wwdObject->Hide();
    }

    void Show() {
        m_wwdObject->Show();
    }

    void SetObjectFlags(i32 bits) {
        m_wwdObject->AddFlags(bits);
    }

    void SetImageFrameByName(const char* name, i32 flag) {
        m_wwdObject->SetImageFrameByName(name, flag);
    }

    void SetImageSetByName(const char* name) {
        m_wwdObject->SetImageSetByName(name);
    }

    RVA(0x0006b2e0, 0x39)
    void SetAni(CAni* animation, b32 advanceImmediately) {
        m_previousAnimation = m_wwdObject->GetAnimationCursor().GetAnimation();
        m_wwdObject->SetAni(animation, advanceImmediately);
    }

    i32 SwitchAnimationByName(const char* key, i32 advanceImmediately) {
        m_previousAnimation = m_wwdObject->GetAnimationCursor().GetAnimation();
        return m_wwdObject->SetAnimationByName(key, advanceImmediately);
    }

    CAni* FindAnimation(const char* key) const {
        return m_wwdObject->GetWorld()->GetAniMgr()->GetAni(key);
    }

    CSound* GetSound(const char* key) const {
        return m_wwdObject->GetWorld()->GetSoundMgr()->GetSound(key);
    }

    b32 PlaySound(const char* key) {
        CSound* sound = GetSound(key);
        if (sound == NULL) {
            return false;
        }
        return sound->Play(g_soundVolumePercent, 0, 0, false);
    }
};

class CTileTrigger : public CUserLogic, public CWapX {
public:
    static zDArray<CActHandler> m_stateMap;
    RVA(0x000111d0, 0x6)
    virtual unsigned long GetUserClassType() OVERRIDE {
        return LOGIC_TILETRIGGER;
    }
    RVA(0x000111f0, 0x47)
    virtual i32 Archive(CArchiver* ar, i32 mode, u32 typeId, long object) OVERRIDE {
        SERIALIZE_USER_LOGIC_AND_ANIMATION_STATE(ar, mode, typeId, object)
    }

public:
    RVA(0x00011160, 0x4b)
    CTileTrigger() {}
    CTileTrigger(CDynamic* obj);
    virtual void ProcessState(u32 id) OVERRIDE;
    static void BuildStateMap();
    i32 Idle();
};

#endif // GRUNTZ_USERLOGIC_H
