#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/VoiceMgr.h>

#include <ButeMgr/ButeMgr.h>
#include <Dsndmgr/SoundStream.h>
#include <Dsndmgr/StreamFeeder.h>
#include <Dsndmgr/StreamVoice.h>
#include <Dsndmgr/VolumeScale.h>
#include <Enums.h>
#include <Gruntz/GameRand.h>
#include <Gruntz/GameRegistry.h>
#include <Gruntz/Grunt.h>
#include <Gruntz/GruntDirStatics.h>
#include <Gruntz/GruntVoice.h>
#include <Gruntz/GruntzMgr.h>
#include <Gruntz/PickupType.h>
#include <Gruntz/SortKeyLayer.h>
#include <Gruntz/SpawnList.h>
#include <Gruntz/SpawnListInline.h>
#include <RezMgr/rezmgr.h>
#include <RezMgr/RezTypeTag.h>

#include <dsound.h>

RVA(0x0011adc0, 0x44)
b32 CVoiceMgr::Init(CGruntzMgr* game) {
    if (game == NULL) {
        return false;
    }
    m_world = NULL;
    memset(m_voiceSprites, 0, sizeof(m_voiceSprites));
    memset(m_streamVoices, 0, sizeof(m_streamVoices));
    m_game = game;
    m_world = game->World();
    m_voiceVolume = VOLUME_PCT_MAX;
    return BuildVoiceGroups() != false;
}

RVA(0x0011ae30, 0x95)
void CVoiceMgr::Term() {
    for (i32 i = 0; i < m_voiceGroups.GetSize(); i++) {
        CSetList* group = GetVoiceGroup(i);

        delete group;
    }
    m_voiceGroups.RemoveAll();
    if (m_world != NULL && m_world->GetSoundStream() != NULL) {
        for (i32 k = 0; k < VOICE_SLOT_COUNT; k++) {
            if (m_streamVoices[k] != NULL) {
                m_world->GetSoundStream()->DestroyVoice(m_streamVoices[k]);
                m_streamVoices[k] = NULL;
            }
        }
    }
    m_game = NULL;
    m_world = NULL;
    memset(m_voiceSprites, 0, sizeof(m_voiceSprites));
    memset(m_streamVoices, 0, sizeof(m_streamVoices));
}

RVA(0x0011af00, 0x62)
b32 CVoiceMgr::AddVoiceSprites() {
    ClearVoiceSprites();
    for (i32 i = 0; i < VOICE_SLOT_COUNT; i++) {
        CDynamic* spr = m_world->ChildGroup()->CreateSprite(
            0,
            0,
            0,
            IDX(SORTKEY_GRUNT_VOICE),
            "GruntVoice",
            WWD_GAME_OBJECT_FLAGS_SKIP_SERIALIZATION_WORLD_SPRITE
        );
        spr->GetLogicRecord()->Dispatch(spr);
        m_voiceSprites[i] = static_cast<CGruntVoice*>(spr->GetLogicRecord()->UserLogic());
        if (m_voiceSprites[i] == NULL) {
            return false;
        }
    }
    return true;
}

RVA(0x0011af90, 0xb)
void CVoiceMgr::ClearVoiceSprites() {
    memset(m_voiceSprites, 0, sizeof(m_voiceSprites));
}

RVA(0x0011afb0, 0x321)
b32 CVoiceMgr::PlayGruntVoice(
    CGrunt* grunt,
    i32 cueId,
    i32 variantIndex,
    i32 priority,
    i32 percent
) {
    if (m_voiceSprites[0] == NULL && !AddVoiceSprites()) {
        return false;
    }
    if (grunt == NULL) {
        return false;
    }
    if (!IsVoiceEnabled()) {
        return false;
    }
    i32 voiceGroup = ResolveGruntVoiceGroup(grunt, cueId);
    CString voiceSection;
    CString cueKey;
    voiceSection.Format("SG%i", voiceGroup);
    cueKey.Format("G%i", cueId);
    if (percent == VOICE_DEFAULT_PERCENT) {
        percent = g_buteMgr.GetInt(voiceSection, "Per", VOICE_DEFAULT_PERCENT);
        if (percent == VOICE_DEFAULT_PERCENT) {
            percent = g_buteMgr.GetInt("GruntPercent", cueKey, 0);
        }
    }
    if (percent < 100 && g_gameReg->GetRandomNumber() % 0x65 > percent) {
        return false;
    }
    if (priority == VOICE_DEFAULT_PRIORITY) {
        priority = g_buteMgr.GetInt(voiceSection, "Pri", VOICE_DEFAULT_PRIORITY);
        if (priority == VOICE_DEFAULT_PRIORITY) {
            priority = g_buteMgr.GetInt("GruntPriority", cueKey, 1);
        }
    }
    for (i32 i = 0; i < VOICE_SLOT_COUNT; i++) {
        if (m_voiceSprites[i]->m_priority >= priority) {
            return false;
        }
    }
    CRezItm* source = SelectVoiceVariant(voiceGroup, variantIndex);
    if (source == NULL) {
        return false;
    }
    if (m_world->GetSoundStream() == NULL) {
        return false;
    }
    i32 firstPriority = m_voiceSprites[0]->m_priority;
    i32 secondPriority = m_voiceSprites[1]->m_priority;
    i32 firstSourceObjectId = m_voiceSprites[0]->m_sourceObjectId;
    i32 secondSourceObjectId = m_voiceSprites[1]->m_sourceObjectId;
    i32 slotIndex;
    if (firstPriority <= secondPriority) {
        slotIndex = 0;
        if (secondSourceObjectId == grunt->GetSpriteObject()->GetObjectId()) {
            slotIndex = 1;
            if (firstPriority != 0 && m_streamVoices[0] != NULL) {
                m_streamVoices[0]->SetVolumePercent(g_gameReg->GetVoiceVolume() / 2);
            }
        } else if (secondPriority != 0 && m_streamVoices[1] != NULL) {
            m_streamVoices[1]->SetVolumePercent(g_gameReg->GetVoiceVolume() / 2);
        }
    } else {
        slotIndex = 1;
        if (firstSourceObjectId == grunt->GetSpriteObject()->GetObjectId()) {
            slotIndex = 0;
            if (secondPriority != 0 && m_streamVoices[1] != NULL) {
                m_streamVoices[1]->SetVolumePercent(g_gameReg->GetVoiceVolume() / 2);
            }
        } else if (firstPriority != 0 && m_streamVoices[0] != NULL) {
            m_streamVoices[0]->SetVolumePercent(g_gameReg->GetVoiceVolume() / 2);
        }
    }
    if (m_streamVoices[slotIndex] == NULL) {
        m_streamVoices[slotIndex] = m_world->GetSoundStream()->OpenStream(
            source,
            VOICE_STREAM_BUFFER_BYTES,
            VOICE_STREAM_REFILL_BYTES,
            DSBCAPS_GETCURRENTPOSITION2 | DSBCAPS_CTRLDEFAULT,
            0,
            0
        );
        if (m_streamVoices[slotIndex] == NULL) {
            return false;
        }
    }
    if (m_streamVoices[slotIndex]->PlaySource(source, m_voiceVolume, 0, 0, false) == 0) {
        return false;
    }
    if (!m_voiceSprites[slotIndex]->BeginPlayback(
            grunt->GetSpriteObject()->GetObjectId(),
            m_streamVoices[slotIndex],
            priority,
            VOICE_INDICATOR_AT_LOGIC_OBJECT
        )) {
        return false;
    }
    return true;
}

RVA(0x0011b3b0, 0x338)
b32 CVoiceMgr::PlayVoice(
    CGrunt* sourceGrunt,
    i32 voiceGroup,
    i32 variantIndex,
    b32 unpositioned,
    i32 priority,
    i32 percent
) {
    if (m_voiceSprites[0] == NULL && !AddVoiceSprites()) {
        return false;
    }
    if (sourceGrunt == NULL && unpositioned == false) {
        return false;
    }
    if (!IsVoiceEnabled()) {
        return false;
    }
    CString voiceSection;
    voiceSection.Format("SG%i", voiceGroup);
    if (percent == VOICE_DEFAULT_PERCENT) {
        percent = g_buteMgr.GetInt(voiceSection, "Per", 100);
    }
    if (percent < 100 && GetRandomNumber() % 0x65 > percent) {
        return false;
    }
    if (priority == VOICE_DEFAULT_PRIORITY) {
        priority = g_buteMgr.GetInt(voiceSection, "Pri", 1);
    }
    for (i32 i = 0; i < VOICE_SLOT_COUNT; i++) {
        if (m_voiceSprites[i]->m_priority >= priority) {
            return false;
        }
    }
    i32 sourceObjectId = 0;
    if (unpositioned == false && sourceGrunt != NULL) {
        sourceObjectId = sourceGrunt->GetSpriteObject()->GetObjectId();
    }
    CRezItm* source = SelectVoiceVariant(voiceGroup, variantIndex);
    if (source == NULL) {
        return false;
    }
    if (m_world->GetSoundStream() == NULL) {
        return false;
    }
    i32 firstPriority = m_voiceSprites[0]->m_priority;
    i32 secondPriority = m_voiceSprites[1]->m_priority;
    i32 firstSourceObjectId = m_voiceSprites[0]->m_sourceObjectId;
    i32 secondSourceObjectId = m_voiceSprites[1]->m_sourceObjectId;
    i32 slotIndex;
    if (firstPriority <= secondPriority) {
        slotIndex = 0;
        if (secondSourceObjectId == sourceObjectId) {
            slotIndex = 1;
            if (firstPriority != 0 && m_streamVoices[0] != NULL) {
                m_streamVoices[0]->SetVolumePercent(g_gameReg->GetVoiceVolume() / 2);
            }
        } else if (secondPriority != 0 && sourceObjectId != 0) {
            m_streamVoices[1]->SetVolumePercent(g_gameReg->GetVoiceVolume() / 2);
        }
    } else {
        slotIndex = 1;
        if (firstSourceObjectId == sourceObjectId) {
            slotIndex = 0;
            if (secondPriority != 0 && m_streamVoices[1] != NULL) {
                m_streamVoices[1]->SetVolumePercent(g_gameReg->GetVoiceVolume() / 2);
            }
        } else if (firstPriority != 0 && m_streamVoices[0] != NULL) {
            m_streamVoices[0]->SetVolumePercent(g_gameReg->GetVoiceVolume() / 2);
        }
    }
    if (m_streamVoices[slotIndex] == NULL) {
        m_streamVoices[slotIndex] = m_world->GetSoundStream()->OpenStream(
            source,
            VOICE_STREAM_BUFFER_BYTES,
            VOICE_STREAM_REFILL_BYTES,
            DSBCAPS_GETCURRENTPOSITION2 | DSBCAPS_CTRLDEFAULT,
            0,
            0
        );
        if (m_streamVoices[slotIndex] == NULL) {
            return false;
        }
    }
    if (m_streamVoices[slotIndex]->PlaySource(source, m_voiceVolume, 0, 0, false) == 0) {
        return false;
    }
    if (m_voiceSprites[slotIndex]->BeginPlayback(
            sourceObjectId,
            m_streamVoices[slotIndex],
            priority,
            VOICE_INDICATOR_AT_LOGIC_OBJECT
        )
        == false) {
        return false;
    }
    return true;
}

RVA(0x0011b7c0, 0x304)
b32 CVoiceMgr::PlayWarlordVoice(
    unsigned long sourceObjectId,
    i32 voiceGroup,
    i32 variantIndex,
    i32 priority,
    i32 percent
) {
    if (m_voiceSprites[0] == NULL && !AddVoiceSprites()) {
        return false;
    }
    if (sourceObjectId == 0) {
        return false;
    }
    if (!IsVoiceEnabled()) {
        return false;
    }
    CString voiceSection;
    voiceSection.Format("SG%i", voiceGroup);
    if (percent == VOICE_DEFAULT_PERCENT) {
        percent = g_buteMgr.GetInt(voiceSection, "Per", 100);
    }
    if (percent < 100 && GetRandomNumber() % 0x65 > percent) {
        return false;
    }
    if (priority == VOICE_DEFAULT_PRIORITY) {
        priority = g_buteMgr.GetInt(voiceSection, "Pri", 1);
    }
    for (i32 i = 0; i < VOICE_SLOT_COUNT; i++) {
        if (m_voiceSprites[i]->m_priority >= priority) {
            return false;
        }
    }
    CRezItm* source = SelectVoiceVariant(voiceGroup, variantIndex);
    if (source == NULL) {
        return false;
    }
    if (m_world->GetSoundStream() == NULL) {
        return false;
    }
    i32 firstPriority = m_voiceSprites[0]->m_priority;
    i32 secondPriority = m_voiceSprites[1]->m_priority;
    i32 firstSourceObjectId = m_voiceSprites[0]->m_sourceObjectId;
    i32 secondSourceObjectId = m_voiceSprites[1]->m_sourceObjectId;
    i32 slotIndex;
    if (firstPriority <= secondPriority) {
        slotIndex = 0;
        if (secondSourceObjectId == sourceObjectId) {
            slotIndex = 1;
            if (firstPriority != 0 && m_streamVoices[0] != NULL) {
                m_streamVoices[0]->SetVolumePercent(g_gameReg->GetVoiceVolume() / 2);
            }
        } else if (secondPriority != 0 && m_streamVoices[1] != NULL) {
            m_streamVoices[1]->SetVolumePercent(g_gameReg->GetVoiceVolume() / 2);
        }
    } else {
        slotIndex = 1;
        if (firstSourceObjectId == sourceObjectId) {
            slotIndex = 0;
            if (secondPriority != 0 && m_streamVoices[1] != NULL) {
                m_streamVoices[1]->SetVolumePercent(g_gameReg->GetVoiceVolume() / 2);
            }
        } else if (firstPriority != 0 && m_streamVoices[0] != NULL) {
            m_streamVoices[0]->SetVolumePercent(g_gameReg->GetVoiceVolume() / 2);
        }
    }
    if (m_streamVoices[slotIndex] == NULL) {
        m_streamVoices[slotIndex] = m_world->GetSoundStream()->OpenStream(
            source,
            VOICE_STREAM_BUFFER_BYTES,
            VOICE_STREAM_REFILL_BYTES,
            DSBCAPS_GETCURRENTPOSITION2 | DSBCAPS_CTRLDEFAULT,
            0,
            0
        );
        if (m_streamVoices[slotIndex] == NULL) {
            return false;
        }
    }
    if (m_streamVoices[slotIndex]->PlaySource(source, m_voiceVolume, 0, 0, false) == 0) {
        return false;
    }
    if (m_voiceSprites[slotIndex]->BeginPlayback(
            sourceObjectId,
            m_streamVoices[slotIndex],
            priority,
            VOICE_INDICATOR_AT_IMAGE_ORIGIN
        )
        == false) {
        return false;
    }
    return true;
}

RVA(0x0011bba0, 0x280)
i32 CVoiceMgr::ResolveGruntVoiceGroup(CGrunt* grunt, i32 cueId) {
    if (grunt == NULL) {
        return 0;
    }
    if (grunt->GetPowerupType() == GRUNT_DEATHTOUCH) {
        return VOICES_REAPER + cueId;
    }
    if (grunt->GetPowerupType() == GRUNT_CONVERSION) {
        return VOICES_HAREKRISHNA + cueId;
    }
    switch (static_cast<u32>(IDX(grunt->GetActivePickupType()))) {
        case IDX(PICKUP_NONE):
            return VOICES_NORMALGRUNT + cueId;
        case IDX(PICKUP_BOMB):
            return VOICES_BOMB + cueId;
        case IDX(PICKUP_BOOMERANG):
            return VOICES_BOOMERANG + cueId;
        case IDX(PICKUP_BRICK):
            return VOICES_BRICK + cueId;
        case IDX(PICKUP_CLUB):
            return VOICES_CLUB + cueId;
        case IDX(PICKUP_GAUNTLETZ):
            return VOICES_GAUNTLETZ + cueId;
        case IDX(PICKUP_GLOVEZ):
            return VOICES_GLOVEZ + cueId;
        case IDX(PICKUP_GOOBER):
            return VOICES_GOOBER + cueId;
        case IDX(PICKUP_GRAVITYBOOTZ):
            return VOICES_GRAVITYBOOTZ + cueId;
        case IDX(PICKUP_GUNHAT):
            return VOICES_GUNHAT + cueId;
        case IDX(PICKUP_NERFGUN):
            return VOICES_NERFGUN + cueId;
        case IDX(PICKUP_ROCK):
            return VOICES_ROCK + cueId;
        case IDX(PICKUP_SHIELD):
            return VOICES_SHIELD + cueId;
        case IDX(PICKUP_SHOVEL):
            return VOICES_SHOVEL + cueId;
        case IDX(PICKUP_SPRING):
            return VOICES_SPRING + cueId;
        case IDX(PICKUP_SPY):
            return VOICES_SPY + cueId;
        case IDX(PICKUP_SWORD):
            return VOICES_SWORD + cueId;
        case IDX(PICKUP_TIMEBOMB):
            return VOICES_TIMEBOMB + cueId;
        case IDX(PICKUP_TOOB):
            if (grunt->m_toobWaterMode != false) {
                return VOICES_TOOBWATER + cueId;
            }
            return VOICES_TOOB + cueId;
        case IDX(PICKUP_WAND):
            return VOICES_WAND + cueId;
        case IDX(PICKUP_WARPSTONE):
            return VOICES_WARPSTONE + cueId;
        case IDX(PICKUP_WELDER):
            return VOICES_WELDER + cueId;
        case IDX(PICKUP_WINGZ):
            return VOICES_WINGZ + cueId;
        case IDX(PICKUP_BABYWALKER):
            return VOICES_BABYWALKER + cueId;
        case IDX(PICKUP_BEACHBALL):
            return VOICES_BEACHBALL + cueId;
        case IDX(PICKUP_BIGWHEEL):
            return VOICES_BIGWHEEL + cueId;
        case IDX(PICKUP_GOKART):
            return VOICES_GOKART + cueId;
        case IDX(PICKUP_JACKINTHEBOX):
            return VOICES_JACKINTHEBOX + cueId;
        case IDX(PICKUP_JUMPROPE):
            return VOICES_JUMPROPE + cueId;
        case IDX(PICKUP_POGOSTICK):
            return VOICES_POGOSTICK + cueId;
        case IDX(PICKUP_SCROLL):
            return VOICES_SCROLL + cueId;
        case IDX(PICKUP_SQUEAKTOY):
            return VOICES_SQUEAKTOY + cueId;
        case IDX(PICKUP_YOYO):
            return VOICES_YOYO + cueId;
        default:
            return 0;
    }
}

// @identity-TODO: only the one argument and the zero are known.
// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0011bec0, 0x5)
b32 CVoiceMgr::UnusedVoiceQuery(i32 unused) {
    return false;
}

RVA(0x0011bee0, 0x230)
CRezItm* CVoiceMgr::SelectVoiceVariant(i32 voiceGroup, i32 variantIndex) {
    if (voiceGroup < 0) {
        return NULL;
    }
    if (voiceGroup == 0) {
        return NULL;
    }
    if (voiceGroup >= m_voiceGroups.GetSize()) {
        return NULL;
    }
    CSetList* group = GetVoiceGroup(voiceGroup);
    if (group == NULL) {
        return NULL;
    }

    i32 selectedIndex = variantIndex;
    if (selectedIndex == VOICE_ANY_VARIANT || selectedIndex >= group->GetCount()) {
        i32 lastIndex = group->GetCount() - 1;

        CGruntzMgr* game = g_gameReg;
        i32 variantCount = lastIndex + 1;
        if (variantCount == 0) {
            const i32 rnd = GetRandomNumber();
            selectedIndex = ((rnd & 1)) ? 0 : lastIndex;
        } else {
            selectedIndex = game->GetRandomNumber() % variantCount;
        }
        if (group->GetCount() > 1) {
            i32 tries = 5;
            while (selectedIndex == group->GetLastPicked() && tries > 0) {
                selectedIndex = RandRange(0, group->GetCount() - 1);
                tries--;
            }
        }
    }

    group->SetLastPicked(selectedIndex);
    CSetInfo* variant = group->GetEntry(selectedIndex);
    if (variant == NULL) {
        return NULL;
    }
    return m_game->ResourceArchive()->GetRezFromPath(variant->GetSetString(), REZ_TAG_WAV);
}

RVA(0x0011c1a0, 0x46)
b32 CVoiceMgr::BuildVoiceGroups() {
    m_voiceGroups.RemoveAll();
    m_voiceGroups.SetAtGrow(0, NULL);
    for (i32 i = 1; i < VOICE_GROUP_COUNT; i++) {
        m_voiceGroups.SetAtGrow(i, BuildVoiceGroup(i));
    }
    return true;
}

RVA(0x0011c210, 0x29d)
CSetList* CVoiceMgr::BuildVoiceGroup(i32 voiceGroup) {
    if (voiceGroup <= 0) {
        return NULL;
    }
    if (voiceGroup >= VOICE_GROUP_COUNT) {
        return NULL;
    }

    CSetList* group = NULL;
    CString fallback, section, key, resourceName;
    section.Format("SG%i", voiceGroup);
    CString directory = g_buteMgr.GetString(section, "DIR", fallback);
    key.Format("S%i", 1);
    CString soundName = g_buteMgr.GetString(section, key, fallback);
    b32 missing = false;
    if (!soundName.IsEmpty()) {
        group = new CSetList;
        if (!soundName.IsEmpty()) {
            i32 i = 1;
            while (!soundName.IsEmpty() && missing == false) {
                i++;
                if (directory.IsEmpty()) {
                    resourceName.Format("VOICES_%s", static_cast<LPCTSTR>(soundName));
                } else {
                    resourceName.Format(
                        "VOICES_%s_%s",
                        static_cast<LPCTSTR>(directory),
                        static_cast<LPCTSTR>(soundName)
                    );
                }
                CRezItm* source =
                    m_game->ResourceArchive()->GetRezFromPath(resourceName, REZ_TAG_WAV);
                if (source != NULL) {
                    group->AddSetInfo(resourceName, 0);
                    key.Format("S%i", i);
                    soundName = g_buteMgr.GetString(section, key, fallback);
                } else {
                    missing = true;
                }
            }
        }
    }
    return group;
}

RVA(0x0011c560, 0x91)
void CSetList::AddSetInfo(CString resourceName, i32 data) {
    CSetInfo* node = new CSetInfo(resourceName, data);
    if (node != NULL) {
        m_entries.AddTail(node);
    }
}

RVA(0x0011c630, 0x6e)
CSetInfo::CSetInfo(CString name, unsigned long data) {
    m_name = name;
    m_resourcePresent = false;
    m_data = data;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0011c6c0, 0x27)
b32 CVoiceMgr::IsAnyVoicePlaying() {
    for (i32 i = 0; i < VOICE_SLOT_COUNT; i++) {
        if (m_voiceSprites[i] != NULL && m_voiceSprites[i]->m_priority != 0) {
            return true;
        }
    }
    return false;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0011c700, 0x20)
b32 CVoiceMgr::IsVoicePlaying(i32 slotIndex) {
    if (m_voiceSprites[slotIndex] != NULL && m_voiceSprites[slotIndex]->m_priority != 0) {
        return true;
    }
    return false;
}

RVA(0x0011c730, 0x5c)
void CVoiceMgr::StopVoice(i32 sourceObjectId) {
    i32 firstSourceObjectId = m_voiceSprites[0]->m_sourceObjectId;
    i32 secondSourceObjectId = m_voiceSprites[1]->m_sourceObjectId;
    if (firstSourceObjectId == sourceObjectId) {
        if (m_streamVoices[0] != NULL) {
            m_streamVoices[0]->m_feeder.Pause();
        }
        if (m_voiceSprites[0] != NULL) {
            m_voiceSprites[0]->ResetPlayback();
        }
    } else if (secondSourceObjectId == sourceObjectId) {
        if (m_streamVoices[1] != NULL) {
            m_streamVoices[1]->m_feeder.Pause();
        }
        if (m_voiceSprites[1] != NULL) {
            m_voiceSprites[1]->ResetPlayback();
        }
    }
}

RVA(0x0011c7b0, 0x2d)
void CVoiceMgr::StopAll() {

    for (i32 k = 0; k < VOICE_SLOT_COUNT; k++) {
        if (m_streamVoices[k] != NULL) {
            m_streamVoices[k]->m_feeder.Pause();
        }
        if (m_voiceSprites[k] != NULL) {
            m_voiceSprites[k]->ResetPlayback();
        }
    }
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0011c7f0, 0x2b)
void CVoiceMgr::Reset() {
    StopAll();
    for (i32 i = 0; i < m_voiceGroups.GetSize(); i++) {
        CSetList* group = GetVoiceGroup(i);
        if (group != NULL) {
            group->SetLastPicked(-1);
        }
    }
}

RVA(0x0011c830, 0x12)
b32 CVoiceMgr::IsVoiceEnabled() {
    return m_game->IsVoiceEnabled() != false;
}
