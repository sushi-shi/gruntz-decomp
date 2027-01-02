#ifndef DSNDMGR_SOUNDTASK_H
#define DSNDMGR_SOUNDTASK_H

#include <rva.h>

#include <Enums.h>
#include <Lith/TypedList.h>

GZ_ENUM_CONST_BEGIN(SoundTaskTag)
    SOUND_TASK_TAG_VOLUME_RAMP = 1,
    SOUND_TASK_TAG_ALL = 0xffff
GZ_ENUM_CONST_END(SoundTaskTag)

// A time argument that stands for timeGetTime().
GZ_ENUM_CONST_BEGIN(SoundTime)
    SOUND_TIME_NOW = -1
GZ_ENUM_CONST_END(SoundTime)

class CDirectSoundBuffer;

struct SoundTask : public CBaseListItem {
    virtual i32 Tick(u32 timestampMs) = 0;
    virtual i32 Stop() = 0;

    SoundTask* Next() {
        return static_cast<SoundTask*>(CBaseListItem::Next());
    }
    u32 GetTag() const {
        return m_tag;
    }
    CDirectSoundBuffer* GetBuffer() const {
        return m_buffer;
    }
    b32 GetStopAndRewind() const {
        return m_stopAndRewind;
    }

    u32 m_tag;
    CDirectSoundBuffer* m_buffer;
    b32 m_stopAndRewind;

    SoundTask(u32 tag, CDirectSoundBuffer* buffer, b32 stopAndRewind)
        : m_tag(tag), m_buffer(buffer), m_stopAndRewind(stopAndRewind) {}

    RVA(0x00137330, 0x7)
    ~SoundTask() {}
};

struct SoundTaskList : public CLTList<SoundTask> {
    void RemoveMatching(CDirectSoundBuffer* buffer, u32 tag);
};

#endif // DSNDMGR_SOUNDTASK_H
