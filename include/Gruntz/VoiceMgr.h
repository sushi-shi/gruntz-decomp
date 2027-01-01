#ifndef GRUNTZ_VOICEMGR_H
#define GRUNTZ_VOICEMGR_H

#include <rva.h>

#include <DDrawMgr/DynamicMgr.h>
#include <Enums.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/SpawnList.h>
#include <Gruntz/UserLogic.h>
#include <Ints.h>

class CGrunt;
class CGruntVoice;
class CGruntzMgr;
class CRezItm;
class CWap;
struct StreamVoice;

GZ_ENUM_CONST_BEGIN(VoiceSlots)
    VOICE_SLOT_COUNT = 2
GZ_ENUM_CONST_END(VoiceSlots)

GZ_ENUM_CONST_BEGIN(VoiceDefaults)
    VOICE_ANY_VARIANT = -1,
    VOICE_DEFAULT_PRIORITY = -1,
    VOICE_DEFAULT_PERCENT = -1
GZ_ENUM_CONST_END(VoiceDefaults)

class CVoiceMgr {
public:
    CVoiceMgr() {
        m_game = NULL;
        m_world = NULL;
        memset(m_indicators, 0, sizeof(m_indicators));
        memset(m_streamVoices, 0, sizeof(m_streamVoices));
    }

    void SetVolume(i32 volume) {
        m_voiceVolume = volume;
    }

    b32 Init(CGruntzMgr* game);
    void Term();
    b32 AddVoiceSprites();
    void ClearVoiceSprites();
    i32 ResolveGruntVoiceGroup(CGrunt* grunt, i32 cueId);

    CRezItm* SelectVoiceVariant(i32 voiceGroup, i32 variantIndex);
    b32 UnusedVoiceQuery(i32 unused);
    b32 BuildVoiceGroups();

    CSetList* GetVoiceGroup(i32 index) const {
        return static_cast<CSetList*>(m_voiceGroups.GetAt(index));
    }

    b32 PlayGruntVoice(CGrunt* grunt, i32 cueId, i32 variantIndex, i32 priority, i32 percent);

    b32 PlayVoice(
        CGrunt* sourceGrunt,
        i32 voiceGroup,
        i32 variantIndex,
        b32 unpositioned,
        i32 priority,
        i32 percent
    );

    b32 PlayWarlordVoice(
        unsigned long sourceObjectId,
        i32 voiceGroup,
        i32 variantIndex,
        i32 priority,
        i32 percent
    );
    CSetList* BuildVoiceGroup(i32 voiceGroup);
    b32 IsAnyVoicePlaying();
    b32 IsVoicePlaying(i32 slotIndex);
    void StopVoice(i32 sourceObjectId);
    void StopAll();
    void Reset();
    b32 IsVoiceEnabled();
    RVA(0x00085df0, 0x4a)
    ~CVoiceMgr() {
        Term();
    }

    CGruntzMgr* m_game;

    CWap* m_world;
    CGruntVoice* m_indicators[VOICE_SLOT_COUNT];

    StreamVoice* m_streamVoices[VOICE_SLOT_COUNT];

    CPtrArray m_voiceGroups;
    i32 m_voiceVolume;
};

#endif // GRUNTZ_VOICEMGR_H
