#include <StdAfx.h>

#include <rva.h>

#include <Dsndmgr/VolumeScale.h>
#include <Gruntz/GameLevel.h>
#include <Gruntz/Sound.h>
#include <Gruntz/SoundMgr.h>
#include <Gruntz/SoundState.h>
#include <Pix16.h>
#include <RezMgr/rezmgr.h>
#include <Wap/Wap.h>
#include <Wwd/PageMgr.h>
#include <Wwd/VirtPage.h>

#include <dsound.h>

#define SAMPLE_BUFFER_CAPS                                                                         \
    (DSBCAPS_GETCURRENTPOSITION2 | DSBCAPS_CTRLDEFAULT | DSBCAPS_LOCSOFTWARE | DSBCAPS_STATIC)

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x001586e0, 0x34)
b32 CSound::LoadFromWave(RiffWaveHeader* riff) {
    CDirectSoundMgr* dev = GetWorld()->GetSoundStream();
    if (!dev) {
        return false;
    }
    m_sound = dev->LoadSample(riff, SAMPLE_BUFFER_CAPS, 0);
    return m_sound != NULL;
}

RVA(0x00158720, 0x34)
b32 CSound::LoadFromFile(char* path) {
    CDirectSoundMgr* dev = GetWorld()->GetSoundStream();
    if (!dev) {
        return false;
    }
    m_sound = dev->LoadSampleFile(path, SAMPLE_BUFFER_CAPS, 0);
    return m_sound != NULL;
}

RVA(0x00158760, 0x59)
b32 CSound::LoadFromSource(CRezItm* source) {
    u8* blob = source->Load();
    if (blob == NULL) {
        return false;
    }
    RecordBytes<RiffWaveHeader> riff;
    riff.m_bytes = blob;
    b32 loaded = LoadFromWave(riff.m_rec);
    source->UnLoad();
    return loaded;
}

RVA(0x001587c0, 0x23)
void CSound::Unload() {
    if (m_sound != NULL) {
        CDirectSoundMgr* dev = GetWorld()->GetSoundStream();
        if (dev != NULL) {
            dev->DestroyBuffer(m_sound);
            m_sound = NULL;
        }
    }
}

RVA(0x001587f0, 0xf1)
b32 CSound::PlaySpatialized(i32 sourceX, i32 listenerX, i32 maxPanOffsetPx, i32 fullPanOffsetPx) {
    if (!g_soundEnabled) {
        return false;
    }
    if (listenerX <= 0) {
        listenerX = GetWorld()->GetLevel()->m_mainPlane->GetScrollPixelX();
    }
    if (maxPanOffsetPx <= 0) {
        maxPanOffsetPx = GetWorld()->GetDisplayBuffers()->GetFrontSurface()->GetWidth() * 4;
    }
    if (fullPanOffsetPx <= 0) {
        fullPanOffsetPx = GetWorld()->GetDisplayBuffers()->GetFrontSurface()->GetWidth() / 3;
    }

    i32 panOffsetPx = sourceX - listenerX;
    if (panOffsetPx >= 0) {
        if (panOffsetPx >= maxPanOffsetPx || panOffsetPx >= fullPanOffsetPx) {
            panOffsetPx = min(maxPanOffsetPx, fullPanOffsetPx);
        }
    } else {
        i32 absPanOffsetPx = abs(panOffsetPx);
        if (absPanOffsetPx >= maxPanOffsetPx || absPanOffsetPx >= fullPanOffsetPx) {
            panOffsetPx = -min(maxPanOffsetPx, fullPanOffsetPx);
        }
    }
    i32 panPercent = (panOffsetPx * VOLUME_PCT_MAX) / fullPanOffsetPx;

    i32 volumePercent = abs(VOLUME_PCT_MAX);
    if (g_soundVolumePercent != VOLUME_PCT_MAX) {
        volumePercent = static_cast<i32>(volumePercent * (g_soundVolumePercent * 0.01f));
    }
    return m_sound->AcquireAndPlay(volumePercent, panPercent, 0, false);
}
