#ifndef GRUNTZ_VOICEMGR_H
#define GRUNTZ_VOICEMGR_H

#include <rva.h>

#include <DDrawMgr/DynamicMgr.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/SpawnList.h>
#include <Gruntz/UserLogic.h>
#include <Ints.h>

class CGruntVoice;
struct StreamVoice;

class CGruntzMgr;
class CWap;

enum {
    VOICE_CUES_PER_BAND = 20
};

class CGrunt;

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

    BOOL Init(CGruntzMgr* game);
    void Term();
    BOOL AddVoiceSprites();
    void ClearVoiceSprites();
    i32 ResolveGruntVoiceGroup(CGrunt* grunt, i32 cueId);

    class CRezItm* SelectVoiceVariant(i32 voiceGroup, i32 variantIndex);
    class CRezItm* SelectVoiceVariant(i32 voiceGroup);
    BOOL BuildVoiceGroups();

    CSetList* GetVoiceGroup(i32 index) const {
        return static_cast<CSetList*>(m_voiceGroups.GetAt(index));
    }

    BOOL
    PlayGruntVoice(class CGrunt* grunt, i32 cueId, i32 variantIndex, i32 priority, i32 percent);

    i32 PlayVoice(
        CGrunt* sourceGrunt,
        i32 voiceGroup,
        i32 variantIndex,
        i32 unpositioned,
        i32 priority,
        i32 percent
    );

    i32 PlayVoice(i32 sourceObjectId, i32 voiceGroup, i32 variantIndex, i32 priority, i32 percent);
    CSetList* BuildVoiceGroup(i32 voiceGroup);
    i32 IsAnyVoicePlaying();
    i32 IsVoicePlaying(i32 slotIndex);
    void StopVoice(i32 sourceObjectId);
    void StopAll();
    void Reset();
    BOOL IsVoiceEnabled();
    RVA(0x00085df0, 0x4a)
    ~CVoiceMgr() {
        Term();
    }

    CGruntzMgr* m_game;

    CWap* m_world;
    CGruntVoice* m_indicators[2];

    StreamVoice* m_streamVoices[2];

    CPtrArray m_voiceGroups;
    i32 m_voiceVolume;
};

#define CLEAR_VOICE_INDICATORS memset(m_indicators, 0, sizeof(m_indicators))

#endif // GRUNTZ_VOICEMGR_H
