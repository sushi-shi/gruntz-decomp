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
class CWap;

class CAniAdvanceCursor : public CWapObj {
public:
    CAniAdvanceCursor() {}

    CAniAdvanceCursor(CWap* owner, i32 id, i32 flags);
    virtual ~CAniAdvanceCursor() OVERRIDE;
    virtual b32 IsValid() OVERRIDE;

    virtual void Term() OVERRIDE;

    void BindSprite(CSprite* sprite);
    CAni* GetAnimation() const {
        return m_animation;
    }
    void SetConsumeAnimationEvents(b32 consume) {
        m_consumeEvents = consume;
    }
    void SetPendingEventCode(i32 code) {
        m_pendingEventCode = code;
    }
    inline b32 IsComplete() const;
    void SetAnimation(CAni* animation);
    void RestartAnimation(b32 resetElapsedTime);

    b32 CanSerialize(CArchiver* ar);
    b32 Serialize(CArchiver* ar);
    b32 Deserialize(CArchiver* ar);
    b32 CanDeserialize(CArchiver* ar);

    b32 Archive(CArchiver* ar, i32 mode, u32 typeId, long object);
    i32 Advance(u32 elapsedMs);
    inline void AdvanceToNextRecord();
    inline void RestartAtSecond();
    inline void StartTiming();

    CSprite* m_sprite;
    CAni* m_animation;

    CAniFrameRecord* m_currentRecord;
    i32 m_recordIndex;
    // Units follow m_useElapsedTime: milliseconds or animation updates.
    u32 m_recordDurationRemaining;
    b32 m_useElapsedTime;
    b32 m_finished;
    b32 m_consumeEvents;
    i32 m_pendingEventCode;
    i32 m_currentEventCode;

    float m_durationScale;
};

#endif // GRUNTZ_GRUNTZ_ANIADVANCECURSOR_H
