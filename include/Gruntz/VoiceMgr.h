#ifndef GRUNTZ_VOICEMGR_H
#define GRUNTZ_VOICEMGR_H

#include <rva.h>

#include <Enums.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/SetList.h>
#include <Ints.h>
#include <Logic/UserLogic.h>
#include <Wwd/DynamicMgr.h>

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

GZ_ENUM_CONST_BEGIN(VoiceMgrConstants)
    VOICE_GROUP_COUNT = 1200,
    VOICE_STREAM_BUFFER_BYTES = 0x5000,
    VOICE_STREAM_REFILL_BYTES = 0x1400,
    VOICE_GROUPS_PER_GRUNT = 20
GZ_ENUM_CONST_END(VoiceMgrConstants)

GZ_ENUM_CONST_BEGIN(GruntVoiceGroups)
    VOICES_BABYWALKER = 0 * VOICE_GROUPS_PER_GRUNT,
    VOICES_BEACHBALL = 1 * VOICE_GROUPS_PER_GRUNT,
    VOICES_BIGWHEEL = 2 * VOICE_GROUPS_PER_GRUNT,
    VOICES_BOMB = 3 * VOICE_GROUPS_PER_GRUNT,
    VOICES_BOOMERANG = 4 * VOICE_GROUPS_PER_GRUNT,
    VOICES_BRICK = 5 * VOICE_GROUPS_PER_GRUNT,
    VOICES_CLUB = 6 * VOICE_GROUPS_PER_GRUNT,
    VOICES_GAUNTLETZ = 7 * VOICE_GROUPS_PER_GRUNT,
    VOICES_GLOVEZ = 8 * VOICE_GROUPS_PER_GRUNT,
    VOICES_GOKART = 9 * VOICE_GROUPS_PER_GRUNT,
    VOICES_GOOBER = 10 * VOICE_GROUPS_PER_GRUNT,
    VOICES_GRAVITYBOOTZ = 11 * VOICE_GROUPS_PER_GRUNT,
    VOICES_GUNHAT = 12 * VOICE_GROUPS_PER_GRUNT,
    VOICES_HAREKRISHNA = 13 * VOICE_GROUPS_PER_GRUNT,
    VOICES_JACKINTHEBOX = 14 * VOICE_GROUPS_PER_GRUNT,
    VOICES_JUMPROPE = 15 * VOICE_GROUPS_PER_GRUNT,
    VOICES_NERFGUN = 16 * VOICE_GROUPS_PER_GRUNT,
    VOICES_NORMALGRUNT = 17 * VOICE_GROUPS_PER_GRUNT,
    VOICES_POGOSTICK = 18 * VOICE_GROUPS_PER_GRUNT,
    VOICES_REAPER = 19 * VOICE_GROUPS_PER_GRUNT,
    VOICES_ROCK = 20 * VOICE_GROUPS_PER_GRUNT,
    VOICES_SCROLL = 21 * VOICE_GROUPS_PER_GRUNT,
    VOICES_SHIELD = 22 * VOICE_GROUPS_PER_GRUNT,
    VOICES_SHOVEL = 23 * VOICE_GROUPS_PER_GRUNT,
    VOICES_SPRING = 24 * VOICE_GROUPS_PER_GRUNT,
    VOICES_SPY = 25 * VOICE_GROUPS_PER_GRUNT,
    VOICES_SQUEAKTOY = 26 * VOICE_GROUPS_PER_GRUNT,
    VOICES_SWORD = 27 * VOICE_GROUPS_PER_GRUNT,
    VOICES_TIMEBOMB = 28 * VOICE_GROUPS_PER_GRUNT,
    VOICES_TOOB = 29 * VOICE_GROUPS_PER_GRUNT,
    VOICES_TOOBWATER = 30 * VOICE_GROUPS_PER_GRUNT,
    VOICES_WAND = 31 * VOICE_GROUPS_PER_GRUNT,
    VOICES_WARPSTONE = 32 * VOICE_GROUPS_PER_GRUNT,
    VOICES_WELDER = 33 * VOICE_GROUPS_PER_GRUNT,
    VOICES_WINGZ = 34 * VOICE_GROUPS_PER_GRUNT,
    VOICES_YOYO = 35 * VOICE_GROUPS_PER_GRUNT
GZ_ENUM_CONST_END(GruntVoiceGroups)

class CVoiceMgr {
public:
    CVoiceMgr() {
        m_game = NULL;
        m_world = NULL;
        memset(m_voiceSprites, 0, sizeof(m_voiceSprites));
        memset(m_streamVoices, 0, sizeof(m_streamVoices));
    }

    i32 GetVolume() const {
        return m_voiceVolume;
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

private:
    b32 AddSetLists();

public:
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

private:
    CSetList* AddSetList(i32 voiceGroup);

public:
    b32 IsAnyVoicePlaying();
    b32 IsVoicePlaying(i32 slotIndex);
    void StopGruntTalking(i32 sourceObjectId);
    void StopAll();
    void Reset();
    b32 IsVoiceEnabled();
    RVA(0x00085df0, 0x4a)
    ~CVoiceMgr() {
        Term();
    }

    CGruntzMgr* m_game;

    CWap* m_world;
    CGruntVoice* m_voiceSprites[VOICE_SLOT_COUNT];

    StreamVoice* m_streamVoices[VOICE_SLOT_COUNT];

    CPtrArray m_voiceGroups;
    i32 m_voiceVolume;
};

#endif // GRUNTZ_VOICEMGR_H
