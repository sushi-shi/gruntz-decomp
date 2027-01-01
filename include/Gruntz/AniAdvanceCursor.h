#ifndef GRUNTZ_GRUNTZ_ANIADVANCECURSOR_H
#define GRUNTZ_GRUNTZ_ANIADVANCECURSOR_H

#include <rva.h>

#include <Gruntz/LogicTypeId.h>
#include <Gruntz/SerialArchive.h>
#include <Ints.h>
#include <Wap32/WapObj.h>

#include <stddef.h>

class CSprite;
class CDynamic;
class CAniFrameRecord;
class CAni;
class CArchiver;

GZ_ENUM_CONST_BEGIN(AniAdvanceValue)
    ANI_DURATION_SCALE_ONE_BITS = 0x3f800000
GZ_ENUM_CONST_END(AniAdvanceValue)

class CAniAdvanceCursor : public CWapObj {
public:
    inline i32 IsComplete() const;
    CAniAdvanceCursor() {}

    CAniAdvanceCursor(class CWap* owner, i32 id, i32 flags);
    virtual ~CAniAdvanceCursor() OVERRIDE;
    virtual i32 IsValid() OVERRIDE;

    virtual void Unload() OVERRIDE;

    void BindSprite(CSprite* sprite);
    CAni* GetAnimation() const {
        return m_animation;
    }
    void SetConsumeAnimationEvents(b32 consume) {
        m_consumeEvents = consume;
    }
    void SetAnimation(CAni* animation);
    void RestartAnimation(i32 resetElapsedTime);

    i32 CanSerialize(CArchiver* archive);
    i32 Serialize(CArchiver* archive);
    i32 Deserialize(CArchiver* archive);
    i32 CanDeserialize(CArchiver* archive);

    i32 Archive(CArchiver* archive, i32 mode, u32 typeId, long object);
    i32 Advance(u32 elapsedMs);
    inline void AdvanceToNextRecord();
    inline void StepPosition();
    inline void Restart();
    inline void RestartAtSecond();
    inline void StartTiming();
    inline void PlayCue();

    CSprite* m_boundObject;
    CAni* m_animation;

    CAniFrameRecord* m_currentRecord;
    i32 m_recordIndex;
    // Units follow m_useElapsedTime: milliseconds or animation updates.
    u32 m_recordDurationRemaining;
    b32 m_useElapsedTime;
    b32 m_finished;
    i32 m_consumeEvents;
    i32 m_pendingEventCode;
    i32 m_currentEventCode;

    union {
        float m_durationScale;
        i32 m_durationScaleBits;
    };
};

#endif // GRUNTZ_GRUNTZ_ANIADVANCECURSOR_H
