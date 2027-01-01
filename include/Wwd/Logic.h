#ifndef GRUNTZ_DDRAWMGR_LOGIC_H
#define GRUNTZ_DDRAWMGR_LOGIC_H

#include <rva.h>

#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Ints.h>
#include <Wap32/WapObj.h>
#include <Wwd/LogicFlags.h>
#include <Wwd/LogicState.h>

#include <stddef.h>

class CUserLogic;
class CArchiver;
class CAmbientPosSound;

class CDynamic;

typedef i32(__cdecl* LogicDispatchFn)(CDynamic* obj);

class CWap;

class CLogic : public CWapObj {
public:
    virtual ~CLogic() OVERRIDE;
    virtual i32 IsValid() OVERRIDE;

    virtual void Term() OVERRIDE;
    virtual unsigned long GetType() OVERRIDE;

    virtual i32 Init(LogicDispatchFn dispatch, i32 flags);

    CLogic() {}

    CLogic(CWap* owner, i32 id, i32 logicFlags);

    CLogic(CWap* owner, i32 id) : CWapObj(owner, id, 0, CWapObj::NO_SEED) {
        ResetLogicFields();
    }

    void ResetLogicFields() {
        m_dispatch = NULL;
        m_payload = NULL;
        m_userLogic = NULL;
        m_target = NULL;
        m_state = 0;
        m_targetId = 0;
        m_payloadSize = 0;
    }

    b32 Consume(u32 elapsedMs);
    void Update(CDynamic* object, u32 elapsedMs);

    i32 Archive(CArchiver* ar, i32 mode, u32 typeId, long object);
    i32 CacheTargetId(void* context);
    i32 Save(CArchiver* archive);
    i32 Load(CArchiver* archive);

    i32 ResolveTarget(void* context);

    const RECT& GetUserRect1() const {
        return m_userRect1;
    }

    const RECT& GetUserRect2() const {
        return m_userRect2;
    }

    LogicDispatchFn GetDispatch() const {
        return m_dispatch;
    }

    i32 Dispatch(CDynamic* object) const {
        return m_dispatch(object);
    }

    LogicDispatchFn m_dispatch;
    u8* m_payload;
    CUserLogic* m_userLogic;

    CUserLogic* const& UserLogic() const {
        return m_userLogic;
    }

    i32 GetMinX() const {
        return m_minX;
    }
    i32 GetMinY() const {
        return m_minY;
    }
    i32 GetMaxX() const {
        return m_maxX;
    }
    i32 GetMaxY() const {
        return m_maxY;
    }
    i32 GetScrollTargetX() const {
        return m_scrollTargetX;
    }
    void SetScrollTargetX(i32 scrollTargetX) {
        m_scrollTargetX = scrollTargetX;
    }
    i32 GetScrollTargetY() const {
        return m_scrollTargetY;
    }
    void SetScrollTargetY(i32 scrollTargetY) {
        m_scrollTargetY = scrollTargetY;
    }
    CAmbientPosSound* GetPositionedSound() const {
        return m_positionedSound;
    }
    void SetPositionedSound(CAmbientPosSound* positionedSound) {
        m_positionedSound = positionedSound;
    }
    i32 GetSparkleDelay() const {
        return m_sparkleDelay;
    }
    void SetSparkleDelay(i32 sparkleDelay) {
        m_sparkleDelay = sparkleDelay;
    }
    void SetTimeDelay(u32 timeDelay) {
        m_timeDelay = timeDelay;
    }

    i32 GetSpeed() const {
        return m_speed;
    }
    void SetSpeed(i32 speed) {
        m_speed = speed;
    }

    i32 GetState() const {
        return m_state;
    }
    void SetState(i32 id) {
        m_state = id;
    }
    GZ_ENUM_RETURN(LogicState, u32) GetLogicState() const {
        return static_cast<LogicState>(m_state);
    }
    void SetLogicState(LogicState act) {
        m_state = IDX(act);
    }
    i32 m_state;

    u32 m_timeDelay;
    i32 m_frameDelay;
    i32 m_userFlags;
    i32 m_minX;
    i32 m_maxX;
    i32 m_minY;
    i32 m_maxY;
    i32 m_minZ;
    i32 m_maxZ;
    i32 m_tweakX;
    i32 m_tweakY;
    i32 m_scrollTargetX;
    i32 m_scrollTargetY;
    i32 m_sortKeyOffset;
    i32 m_offsetX;
    i32 m_offsetY;
    i32 m_offsetZ;
    i32 m_user1;
    i32 m_user2;
    i32 m_user3;
    i32 m_user4;
    i32 m_user5;
    i32 m_user6;
    i32 m_user7;
    i32 m_user8;

    // The m_scratch members are storage for the logic procedures. Gruntz saves and
    // loads them, and its own procedures leave them alone.
    i32 m_scratch1;
    i32 m_scratch2;
    i32 m_scratch3;
    i32 m_scratch4;
    i32 m_scratch5;
    i32 m_scratch6;
    i32 m_scratch7;
    i32 m_scratch8;
    i32 m_scratch9;
    i32 m_scratch10;
    i32 m_scratch11;
    i32 m_scratch12;
    i32 m_scratch13;
    i32 m_counter;
    i32 m_speed;
    i32 m_scratch14;
    i32 m_scratch15;
    i32 m_width;
    i32 m_height;
    RECT m_scratchRect1;
    RECT m_scratchRect2;
    RECT m_userRect1;
    RECT m_userRect2;
    RECT m_scratchRect3;
    RECT m_scratchRect4;
    i32 m_countdown;
    i32 m_scratchDelay1;
    i32 m_scratchDelay2;
    i32 m_scratchDelay3;
    float m_scratchFloat1;
    float m_scratchFloat2;
    float m_scratchFloat3;
    float m_scratchFloat4;
    float m_scratchFloat5;
    float m_scratchFloat6;
    float m_scratchFloat7;
    float m_scratchFloat8;
    float m_scratchFloat9;
    float m_scratchFloat10;
    CAmbientPosSound* m_positionedSound;
    void* m_scratchPointer;
    CDynamic* m_target;
    i32 m_targetId;
    u32 m_payloadSize;
};

#endif // GRUNTZ_DDRAWMGR_LOGIC_H
