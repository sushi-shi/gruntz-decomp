#include <Wwd/StdAfx.h>

#include <rva.h>

#include <Gruntz/AniAdvanceCursor.h>
#include <Wwd/Ani.h>
#include <DDrawMgr/AniAdvance.h>
#include <DDrawMgr/DynamicMgr.h>
#include <DDrawMgr/Logic.h>
#include <Gruntz/AniAdvanceCursorInline.h>
#include <Gruntz/AniMgr.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/Sound.h>
#include <Gruntz/SoundState.h>
#include <Gruntz/Sprite.h>
#include <Gruntz/SpriteStateFlags.h>
#include <Image/CImage.h>
#include <Ints.h>
#include <Io/FileMem.h>
#include <Utils/MapTyped.h>
#include <Wap/CallbackObject.h>
#include <Wap/Dynamic.h>
#include <Wap/Wap.h>
#include <Wap32/CoordUnset.h>
#include <Wap32/WapObj.h>
#include <Wwd/AniInline.h>
#include <Wwd/AnimationEventCode.h>
#include <Wwd/LogicRecordEvent.h>
#include <Wwd/RenderState.h>
#include <Wwd/WwdAnimStepMode.h>

#include <string.h>

RVA(0x0015c290, 0x2f)
b32 CAniAdvanceCursor::BindSprite(CSprite* sprite) {
    m_sprite = sprite;
    m_finished = true;
    m_animation = NULL;
    m_durationScale = 1.0f;
    m_consumeEvents = sprite->GetWorld()->m_flags & WAP_CONSUME_ANIMATION_EVENTS;
    m_useElapsedTime = true;
    return true;
}

RVA(0x0015c2c0, 0xc)
void CAniAdvanceCursor::Term() {
    m_sprite = NULL;
    m_animation = NULL;
    m_currentRecord = NULL;
}

RVA(0x0015c2d0, 0x45)
void CAniAdvanceCursor::SetAnimation(CAni* animation) {
    m_animation = animation;
    if (animation == NULL) {
        return;
    }
    m_recordIndex = 0;
    m_currentRecord = animation->RecordAt(0);
    m_recordDurationRemaining = 0;
    m_finished = false;
    // Retail bug: an animation without records gives NULL above, and this goes through it.
    // RestartAtSecond asks.
    i32 eventCode = m_currentRecord->m_eventCode;
    m_pendingEventCode = eventCode;
    m_currentEventCode = eventCode;
    float durationScale = animation->m_durationScale;
    m_durationScale = durationScale;
}

RVA(0x0015c320, 0x40)
void CAniAdvanceCursor::RestartAnimation(b32 resetElapsedTime) {
    if (m_animation == NULL) {
        return;
    }
    m_recordIndex = 0;
    m_currentRecord = m_animation->RecordAt(0);
    m_finished = false;
    i32 eventCode = m_currentRecord->m_eventCode;
    m_durationScale = 1.0f;
    m_pendingEventCode = eventCode;
    m_currentEventCode = eventCode;
    if (resetElapsedTime) {
        m_recordDurationRemaining = 0;
    }
}

inline void CAniAdvanceCursor::RestartAtSecond() {
    m_recordIndex = 1;
    m_currentRecord = m_animation->RecordAt(1);
    if (m_currentRecord == NULL) {
        m_recordIndex = 0;
        m_currentRecord = m_animation->RecordAt(0);
    }
    if (m_currentRecord != NULL) {
        m_finished = false;
        m_recordDurationRemaining = 0;
        m_currentEventCode = m_pendingEventCode;
        SetPendingEventCode(m_currentRecord->m_eventCode);
    }
}

inline void CAniAdvanceCursor::StartTiming() {
    u32 duration = m_currentRecord->m_duration;
    m_recordDurationRemaining = duration;
    m_useElapsedTime = !HAS(m_currentRecord->m_flags, ANI_RECORD_FLAG_FRAME_COUNT);

    if (m_durationScale != 1.0f) {
        m_recordDurationRemaining = static_cast<i32>((duration * m_durationScale));
    }
}

// @early-stop
RVA(0x0015c360, 0x59c)
i32 CAniAdvanceCursor::Advance(u32 elapsedMs) {
    if (m_animation == NULL) {
        return IDX(ANIM_EVENT_NO_ANIMATION);
    }

    if (m_recordDurationRemaining > 0) {
        if (m_useElapsedTime != false) {
            if (elapsedMs >= m_recordDurationRemaining) {
                m_recordDurationRemaining = 0;
                m_currentEventCode = m_pendingEventCode;
            } else {
                m_recordDurationRemaining -= elapsedMs;
                return m_currentEventCode;
            }
        } else {
            m_recordDurationRemaining -= 1;
            return m_currentEventCode;
        }
    } else {
        m_currentEventCode = m_pendingEventCode;
    }

    if (m_finished == false) {
        CAniFrameRecord* stepRecord = m_currentRecord;
        switch (stepRecord->m_stepMode) {
            case WWDSTEP_NEXT:
                m_sprite->NextFrame();
                break;
            case WWDSTEP_PREV:
                m_sprite->PrevFrame();
                break;
            case WWDSTEP_SET:
                m_sprite->SetFrame(stepRecord->GetFrameParameter());
                break;
            case WWDSTEP_FIRST:
                m_sprite->ClampToFirstFrame();
                break;
            case WWDSTEP_LAST:
                m_sprite->ClampToLastFrame();
                break;
            case WWDSTEP_FORWARD_BY:
                m_sprite->AdvanceFrame(stepRecord->GetFrameParameter());
                break;
            case WWDSTEP_BACK_BY:
                m_sprite->RewindFrame(stepRecord->GetFrameParameter());
                break;
        }

        m_sprite->SetImageOffset(0, 0);
        switch (m_currentRecord->m_positionMode) {
            case WWDPOS_PLOT_OFFSET:
                m_sprite->SetImageOffset(
                    m_currentRecord->m_positionParameterX,
                    m_currentRecord->m_positionParameterY
                );
                break;
            case WWDPOS_MOVE_RELATIVE:
                if (HAS(m_sprite->m_stateFlags, SPRITE_STATE_MIRROR)) {
                    m_sprite->MoveByMirrored(
                        m_currentRecord->m_positionParameterX,
                        m_currentRecord->m_positionParameterY
                    );
                } else {
                    m_sprite->MoveBy(
                        m_currentRecord->m_positionParameterX,
                        m_currentRecord->m_positionParameterY
                    );
                }
                break;
            case WWDPOS_MOVE_ABSOLUTE:
                m_sprite->SetScreenX(m_currentRecord->m_positionParameterX);
                m_sprite->SetScreenY(m_currentRecord->m_positionParameterY);
                break;
        }
        CSprite* sprite = m_sprite;
        b32 shouldPlayCue = true;
        if (sprite->HasFlags(WWD_GAME_OBJECT_FLAG_CULL_SOUND_WHEN_NOT_DRAWN)
            || HAS(m_currentRecord->m_flags, ANI_RECORD_FLAG_CULL_CUE_WHEN_NOT_DRAWN)) {
            if (!sprite->m_dirty.IsValid()) {
                shouldPlayCue = false;
            }
        }
        if (shouldPlayCue) {
            CAniFrameRecord* cueRecord = m_currentRecord;
            if (HAS(cueRecord->m_flags, ANI_RECORD_FLAG_POSITIONAL_CUE)) {
                cueRecord->PlayCueAt(sprite->m_screenX);
            } else {
                cueRecord->PlayCue();
            }
        }

        StartTiming();
        CAniFrameRecord* timingRecord = m_currentRecord;
        i32 loopModeWord = IDX(timingRecord->m_loopMode);
        switch (static_cast<WwdAnimLoopMode>(loopModeWord & 0xffff)) {
            case WWDLOOP_FINISH:
                m_finished = true;
                break;
            case WWDLOOP_RESET_ANIMATION:
                RestartAnimation(false);
                break;
            case WWDLOOP_RESTART_AT_SECOND:
                RestartAtSecond();
                break;
            case WWDLOOP_AT_PARAM: {
                if (m_sprite->GetFrameIndex() == m_currentRecord->GetFrameParameter()) {
                    if (timingRecord->m_loopMode != WWDLOOP_FINISH) {
                        AdvanceToNextRecord();
                    }
                }
                break;
            }
            case WWDLOOP_AT_FIRST: {
                CSprite* loopSprite = m_sprite;
                if (loopSprite->GetImageSet()->GetMinIndex() == loopSprite->GetFrameIndex()) {
                    if (timingRecord->m_loopMode != WWDLOOP_FINISH) {
                        AdvanceToNextRecord();
                    }
                }
                break;
            }
            case WWDLOOP_AT_LAST: {
                CSprite* loopSprite = m_sprite;
                if (loopSprite->GetFrameIndex() == loopSprite->GetImageSet()->GetMaxIndex()) {
                    if (timingRecord->m_loopMode != WWDLOOP_FINISH) {
                        AdvanceToNextRecord();
                    }
                }
                break;
            }
            case WWDLOOP_AFTER_FIRST: {
                CSprite* loopSprite = m_sprite;
                if (loopSprite->GetFrameIndex() == loopSprite->GetImageSet()->GetMinIndex() + 1) {
                    if (timingRecord->m_loopMode != WWDLOOP_FINISH) {
                        AdvanceToNextRecord();
                    }
                }
                break;
            }
            case WWDLOOP_NEXT:
                if (timingRecord->m_loopMode != WWDLOOP_FINISH) {
                    AdvanceToNextRecord();
                }
                break;
            case WWDLOOP_BEFORE_LAST: {
                CSprite* loopSprite = m_sprite;
                if (loopSprite->GetFrameIndex() == loopSprite->GetImageSet()->GetMaxIndex() - 1) {
                    if (timingRecord->m_loopMode != WWDLOOP_FINISH) {
                        AdvanceToNextRecord();
                    }
                }
                break;
            }
        }
    }

    if (m_consumeEvents != false) {
        i32 eventCode;
        if (m_recordDurationRemaining > 0) {
            eventCode = m_currentEventCode;
            m_currentEventCode = IDX(ANIM_EVENT_NONE);
        } else {
            eventCode = m_pendingEventCode;
            m_pendingEventCode = IDX(ANIM_EVENT_NONE);
        }
        return eventCode;
    }
    if (m_recordDurationRemaining > 0) {
        return m_currentEventCode;
    }
    return m_pendingEventCode;
}

RVA(0x0015c900, 0x5c)
b32 CAniAdvanceCursor::Archive(CArchiver* ar, i32 mode, u32 typeId, long object) {
    if (ar == NULL) {
        return false;
    }
    switch (mode) {
        case SERIAL_PRESAVE:
            return true;
        case SERIAL_SAVE:
            if (!Serialize(ar)) {
                return false;
            }
            break;
        case SERIAL_POSTSAVE:
            return true;
        case SERIAL_PRELOAD:
            return true;
        case SERIAL_LOAD:
            if (!Deserialize(ar)) {
                return false;
            }
            break;
        case SERIAL_POSTLOAD:
            return true;
    }
    return true;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0015c960, 0xe)
b32 CAniAdvanceCursor::CanSerialize(CArchiver* ar) {
    return ar != NULL;
}

RVA(0x0015c970, 0xfe)
b32 CAniAdvanceCursor::Serialize(CArchiver* ar) {
    if (ar == NULL) {
        return false;
    }
    ar->Write(&m_recordIndex, sizeof(m_recordIndex));
    ar->Write(&m_recordDurationRemaining, sizeof(m_recordDurationRemaining));
    ar->Write(&m_useElapsedTime, sizeof(m_useElapsedTime));
    ar->Write(&m_finished, sizeof(m_finished));
    ar->Write(&m_consumeEvents, sizeof(m_consumeEvents));
    ar->Write(&m_pendingEventCode, sizeof(m_pendingEventCode));
    ar->Write(&m_currentEventCode, sizeof(m_currentEventCode));
    ar->Write(&m_durationScale, sizeof(m_durationScale));
    char animationKey[SERIAL_NAME_LEN];
    memset(animationKey, 0, sizeof(animationKey));
    if (m_animation != NULL) {
        strcpy(animationKey, GetWorld()->GetAniMgr()->FindAnimationKey(m_animation));
    }
    ar->Write(animationKey, SERIAL_NAME_LEN);
    return true;
}

RVA(0x0015ca70, 0x15b)
b32 CAniAdvanceCursor::Deserialize(CArchiver* ar) {
    if (ar == NULL) {
        return false;
    }
    ar->Read(&m_recordIndex, sizeof(m_recordIndex));
    ar->Read(&m_recordDurationRemaining, sizeof(m_recordDurationRemaining));
    ar->Read(&m_useElapsedTime, sizeof(m_useElapsedTime));
    ar->Read(&m_finished, sizeof(m_finished));
    ar->Read(&m_consumeEvents, sizeof(m_consumeEvents));
    ar->Read(&m_pendingEventCode, sizeof(m_pendingEventCode));
    ar->Read(&m_currentEventCode, sizeof(m_currentEventCode));
    ar->Read(&m_durationScale, sizeof(m_durationScale));
    char animationKey[SERIAL_NAME_LEN];
    ar->Read(animationKey, SERIAL_NAME_LEN);
    if (strlen(animationKey) == 0) {
        m_animation = NULL;
    } else {
        m_animation = MapFind<CAni>(GetWorld()->GetAniMgr()->m_animations, animationKey);
    }
    if (m_animation != NULL) {
        m_currentRecord = m_animation->RecordAt(m_recordIndex);
        if (m_currentRecord == NULL) {
            m_recordIndex = 0;
            m_currentRecord = m_animation->RecordAt(0);
        }
        if (m_currentRecord != NULL) {
            // Retail bug: this undoes what has just been read. An animation that had finished, or
            // stood in the middle of a record, runs that record once more after a game is loaded,
            // with its sound.
            m_finished = false;
            m_recordDurationRemaining = 0;
            m_currentEventCode = m_pendingEventCode;
            SetPendingEventCode(m_currentRecord->m_eventCode);
        }
    }
    return true;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0015cbd0, 0xe)
b32 CAniAdvanceCursor::CanDeserialize(CArchiver* ar) {
    return ar != NULL;
}
