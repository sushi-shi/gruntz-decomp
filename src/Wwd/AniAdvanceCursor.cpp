#include <StdAfx.h>

#include <rva.h>

#include <DDrawMgr/AniAdvance.h>
#include <DDrawMgr/DDrawSurfaceMgr.h>
#include <DDrawMgr/DynamicMgr.h>
#include <DDrawMgr/Logic.h>
#include <Gruntz/AniAdvanceCursor.h>
#include <Gruntz/AniAdvanceCursorInline.h>
#include <Gruntz/AniElement.h>
#include <Gruntz/AniElementInline.h>
#include <Gruntz/AniMgr.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/GameRegMfcPtr.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/ResolveNode.h>
#include <Gruntz/SerialArchive.h>
#include <Gruntz/Sound.h>
#include <Gruntz/SoundState.h>
#include <Gruntz/Sprite.h>
#include <Gruntz/SpriteStateFlags.h>
#include <Gruntz/WwdGameObject.h>
#include <Image/CImage.h>
#include <Ints.h>
#include <Io/FileMem.h>
#include <Utils/MapTyped.h>
#include <Wap32/CoordUnset.h>
#include <Wap32/WapObj.h>
#include <Wwd/LogicRecordEvent.h>
#include <Wwd/WwdAniDrawValue.h>
#include <Wwd/WwdAnimStepMode.h>
#include <Wwd/WwdGameObjectFamily.h>
#include <Wwd/WwdObjMgr.h>

#include <string.h>

// @early-stop
RVA(0x0015c290, 0x2f)
void CAniAdvanceCursor::BindSprite(CSprite* sprite) {
    m_boundObject = sprite;
    m_finished = true;
    m_animation = NULL;
    m_durationScale = 1.0f;
    m_consumeEvents =
        HAS(static_cast<DDrawSurfaceMgrFlags>(sprite->GetWorld()->m_flags),
            SURFACEMGR_CONSUME_ANIMATION_EVENTS);
    m_useElapsedTime = true;
}

RVA(0x0015c2c0, 0xc)
void CAniAdvanceCursor::Unload() {
    m_boundObject = NULL;
    m_animation = NULL;
    m_currentRecord = NULL;
}

RVA(0x0015c2d0, 0x45)
void CAniAdvanceCursor::SetAnimation(CAni* animation) {
    CAniFrameRecord* firstRecord;
    i32 eventCode;
    m_animation = animation;
    if (!animation) {
        return;
    }
    m_recordIndex = 0;
    firstRecord = animation->RecordAt(0);
    m_currentRecord = firstRecord;
    m_recordDurationRemaining = 0;
    m_finished = false;
    eventCode = firstRecord->m_eventCode;
    m_pendingEventCode = eventCode;
    m_currentEventCode = eventCode;
    {
        float durationScale = animation->m_durationScale;
        m_durationScale = durationScale;
    }
}

RVA(0x0015c320, 0x40)

void CAniAdvanceCursor::RestartAnimation(i32 resetElapsedTime) {
    CAni* animation = m_animation;
    if (animation == NULL) {
        return;
    }
    m_recordIndex = 0;
    CAniFrameRecord* firstRecord;
    firstRecord = animation->RecordAt(0);
    m_currentRecord = firstRecord;
    m_finished = false;
    i32 eventCode = firstRecord->m_eventCode;
    m_durationScale = 1.0f;
    m_pendingEventCode = eventCode;
    m_currentEventCode = eventCode;
    if (resetElapsedTime != 0) {
        m_recordDurationRemaining = 0;
    }
}

inline void CAniAdvanceCursor::Restart() {
    if (m_animation != NULL) {
        m_recordIndex = 0;
        m_currentRecord = m_animation->RecordAt(0);
        m_finished = false;
        m_durationScale = 1.0f;
        m_currentEventCode = m_pendingEventCode = m_currentRecord->m_eventCode;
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
        m_pendingEventCode = m_currentRecord->m_eventCode;
    }
}

inline void CAniAdvanceCursor::StartTiming() {
    CAniFrameRecord* timingRecord = m_currentRecord;
    i32 recordDuration = timingRecord->m_duration;
    m_recordDurationRemaining = recordDuration;
    m_useElapsedTime = static_cast<u8>(!HAS(timingRecord->m_flags, ANI_RECORD_FLAG_FRAME_COUNT));

    if (m_durationScaleBits != ANI_DURATION_SCALE_ONE_BITS) {
        m_recordDurationRemaining = static_cast<i32>(
            (static_cast<double>(static_cast<u32>(recordDuration)) * m_durationScale)
        );
    }
}

inline void CAniAdvanceCursor::StepPosition() {
    m_boundObject->m_imageOffsetX = 0;
    m_boundObject->m_imageOffsetY = 0;
    switch (m_currentRecord->m_positionMode) {
        case WWDPOS_PLOT_OFFSET: {
            CAniFrameRecord* record = m_currentRecord;
            CSprite* sprite = m_boundObject;
            sprite->m_imageOffsetX = record->m_positionParameterX;
            sprite->m_imageOffsetY = record->m_positionParameterY;
            break;
        }
        case WWDPOS_MOVE_RELATIVE: {
            CAniFrameRecord* record = m_currentRecord;
            CSprite* sprite = m_boundObject;
            i32 x = sprite->m_screenX;
            i32 dy = record->m_positionParameterY;
            i32 dx = record->m_positionParameterX;
            if (HAS(sprite->m_stateFlags, SPRITE_STATE_MIRROR)) {
                sprite->m_screenX = x - dx;
            } else {
                sprite->m_screenX = x + dx;
            }
            sprite->m_screenY = sprite->m_screenY + dy;
            break;
        }
        case WWDPOS_MOVE_ABSOLUTE:
            m_boundObject->SetScreenX(m_currentRecord->m_positionParameterX);
            m_boundObject->SetScreenY(m_currentRecord->m_positionParameterY);
            break;
        default:
            break;
    }
}

inline void CAniAdvanceCursor::PlayCue() {
    CSprite* sprite = m_boundObject;
    b32 shouldPlayCue = true;
    if (HAS(static_cast<WwdGameObjectFlags>(sprite->m_flags),
            WWD_GAME_OBJECT_FLAG_CULL_SOUND_WHEN_NOT_DRAWN)
        || HAS(m_currentRecord->m_flags, ANI_RECORD_FLAG_CULL_CUE_WHEN_NOT_DRAWN)) {
        if (!sprite->m_dirty.IsValid()) {
            shouldPlayCue = false;
        }
    }
    if (shouldPlayCue) {
        CAniFrameRecord* cueRecord = m_currentRecord;
        if (HAS(cueRecord->m_flags, ANI_RECORD_FLAG_POSITIONAL_CUE)) {
            i32 sourceX = sprite->m_screenX;
            CSound* soundCue = cueRecord->PickCue();
            if (soundCue != NULL) {
                soundCue->PlaySpatialized(sourceX, 0, 0, 0);
            }
        } else {
            CSound* soundCue = cueRecord->PickCue();
            if (soundCue != NULL) {
                soundCue->Play(g_soundVolumePercent, 0, 0, false);
            }
        }
    }
}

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
                m_boundObject->NextFrame();
                break;
            case WWDSTEP_PREV:
                m_boundObject->PrevFrame();
                break;
            case WWDSTEP_SET:
                m_boundObject->SetFrame(stepRecord->GetFrameParameter());
                break;
            case WWDSTEP_FIRST:
                m_boundObject->ClampToFirstFrame();
                break;
            case WWDSTEP_LAST:
                m_boundObject->ClampToLastFrame();
                break;
            case WWDSTEP_FORWARD_BY:
                m_boundObject->AdvanceFrame(stepRecord->GetFrameParameter());
                break;
            case WWDSTEP_BACK_BY:
                m_boundObject->RewindFrame(stepRecord->GetFrameParameter());
                break;
            default:
                break;
        }

        StepPosition();
        PlayCue();

        StartTiming();
        CAniFrameRecord* timingRecord = m_currentRecord;
        i32 loopModeWord = IDX(timingRecord->m_loopMode);
        switch (static_cast<WwdAnimLoopMode>(loopModeWord & 0xffff)) {
            case WWDLOOP_FINISH:
                m_finished = true;
                break;
            case WWDLOOP_RESET_ANIMATION: {
                Restart();
                break;
            }
            case WWDLOOP_RESTART_AT_SECOND: {
                RestartAtSecond();
                break;
            }
            case WWDLOOP_AT_PARAM: {
                if (m_currentRecord->m_frameParameter == m_boundObject->m_frameIndex) {
                    if (timingRecord->m_loopMode != WWDLOOP_FINISH) {
                        AdvanceToNextRecord();
                    }
                }
                break;
            }
            case WWDLOOP_AT_FIRST: {
                CSprite* loopSprite = m_boundObject;
                CImageSet* imageSet = loopSprite->GetImageSet();
                if (loopSprite->m_frameIndex == imageSet->GetMinIndex()) {
                    if (timingRecord->m_loopMode != WWDLOOP_FINISH) {
                        AdvanceToNextRecord();
                    }
                }
                break;
            }
            case WWDLOOP_AT_LAST: {
                CSprite* loopSprite = m_boundObject;
                CImageSet* imageSet = loopSprite->GetImageSet();
                if (loopSprite->m_frameIndex == imageSet->GetMaxIndex()) {
                    if (timingRecord->m_loopMode != WWDLOOP_FINISH) {
                        AdvanceToNextRecord();
                    }
                }
                break;
            }
            case WWDLOOP_AFTER_FIRST: {
                CSprite* loopSprite = m_boundObject;
                CImageSet* imageSet = loopSprite->GetImageSet();
                if (loopSprite->m_frameIndex == imageSet->GetMinIndex() + 1) {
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
                CSprite* loopSprite = m_boundObject;
                CImageSet* imageSet = loopSprite->GetImageSet();
                if (loopSprite->m_frameIndex == imageSet->GetMaxIndex() - 1) {
                    if (timingRecord->m_loopMode != WWDLOOP_FINISH) {
                        AdvanceToNextRecord();
                    }
                }
                break;
            }
            default:
                break;
        }
    }

    if (m_consumeEvents != 0) {
        if (m_recordDurationRemaining > 0) {
            i32 eventCode = m_currentEventCode;
            m_currentEventCode = 0;
            return eventCode;
        }
        i32 eventCode = m_pendingEventCode;
        m_pendingEventCode = 0;
        return eventCode;
    }
    if (m_recordDurationRemaining > 0) {
        return m_currentEventCode;
    }
    return m_pendingEventCode;
}

RVA(0x0015c900, 0x5c)
i32 CAniAdvanceCursor::Archive(CArchiver* archive, i32 mode, u32 typeId, long object) {
    if (archive == NULL) {
        return 0;
    }
    switch (mode) {
        case SERIAL_PRESAVE:
            return 1;
        case SERIAL_SAVE:
            if (Serialize(archive) == 0) {
                return 0;
            }
            break;
        case SERIAL_POSTSAVE:
            return 1;
        case SERIAL_PRELOAD:
            return 1;
        case SERIAL_LOAD:
            if (Deserialize(archive) == 0) {
                return 0;
            }
            break;
        case SERIAL_POSTLOAD:
            return 1;
    }
    return 1;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0015c960, 0xe)
i32 CAniAdvanceCursor::CanSerialize(CArchiver* archive) {
    return archive != NULL;
}

RVA(0x0015c970, 0xfe)
i32 CAniAdvanceCursor::Serialize(CArchiver* archive) {
    if (archive == NULL) {
        return 0;
    }
    archive->Write(&m_recordIndex, sizeof(m_recordIndex));
    archive->Write(&m_recordDurationRemaining, sizeof(m_recordDurationRemaining));
    archive->Write(&m_useElapsedTime, sizeof(m_useElapsedTime));
    archive->Write(&m_finished, sizeof(m_finished));
    archive->Write(&m_consumeEvents, sizeof(m_consumeEvents));
    archive->Write(&m_pendingEventCode, sizeof(m_pendingEventCode));
    archive->Write(&m_currentEventCode, sizeof(m_currentEventCode));
    archive->Write(&m_durationScale, sizeof(m_durationScale));
    char animationKey[SERIAL_NAME_LEN];
    memset(animationKey, 0, sizeof(animationKey));
    if (m_animation != NULL) {

        strcpy(animationKey, GetWorld()->GetAnimationRegistry()->FindAnimationKey(m_animation));
    }
    archive->Write(animationKey, SERIAL_NAME_LEN);
    return 1;
}

// @early-stop
RVA(0x0015ca70, 0x15b)
i32 CAniAdvanceCursor::Deserialize(CArchiver* archive) {
    if (archive == NULL) {
        return 0;
    }
    archive->Read(&m_recordIndex, sizeof(m_recordIndex));
    archive->Read(&m_recordDurationRemaining, sizeof(m_recordDurationRemaining));
    archive->Read(&m_useElapsedTime, sizeof(m_useElapsedTime));
    archive->Read(&m_finished, sizeof(m_finished));
    archive->Read(&m_consumeEvents, sizeof(m_consumeEvents));
    archive->Read(&m_pendingEventCode, sizeof(m_pendingEventCode));
    archive->Read(&m_currentEventCode, sizeof(m_currentEventCode));
    archive->Read(&m_durationScale, sizeof(m_durationScale));
    char animationKey[SERIAL_NAME_LEN];
    archive->Read(animationKey, SERIAL_NAME_LEN);
    if (strlen(animationKey) == 0) {
        m_animation = NULL;
    } else {
        m_animation = MapFind<CAni>(GetWorld()->GetAnimationRegistry()->m_animations, animationKey);
    }
    CAni* animation = m_animation;
    if (animation != NULL) {
        CAniFrameRecord* record = animation->RecordAt(m_recordIndex);
        m_currentRecord = record;
        if (record == NULL) {
            m_recordIndex = 0;
            m_currentRecord = animation->RecordAt(0);
        }
        if (m_currentRecord != NULL) {
            m_finished = false;
            m_recordDurationRemaining = 0;
            m_currentEventCode = m_pendingEventCode;
            m_pendingEventCode = m_currentRecord->m_eventCode;
        }
    }
    return 1;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0015cbd0, 0xe)
i32 CAniAdvanceCursor::CanDeserialize(CArchiver* archive) {
    return archive != NULL;
}
