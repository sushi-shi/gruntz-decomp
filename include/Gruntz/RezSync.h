#ifndef GRUNTZ_REZ_REZSYNC_H_H
#define GRUNTZ_REZ_REZSYNC_H_H

#include <Ints.h>

class CVoiceMgr;

void ButeParseErrorSink(const char* msg);

extern i32 g_attractStateCount;

extern i32 g_localVersion;
extern i32 g_remoteVersion;
extern i32 g_cfgWord;
extern GUID g_dplayAppGuid;

extern b32 g_disableAudio;
extern b32 g_disableSound;
extern b32 g_disableMusic;
extern b32 g_disableJoystick;
extern b32 g_disableSoundFonts;
extern b32 g_disableDirectVideo;
extern b32 g_enableHqMovie;
extern b32 g_enableTriple;
extern b32 g_enableHiColor;
extern b32 g_enableTrueColor;
extern b32 g_enableEmulation;

#endif // GRUNTZ_REZ_REZSYNC_H_H
