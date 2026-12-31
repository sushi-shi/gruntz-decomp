#ifndef DSNDMGR_DSNDERR_H
#define DSNDMGR_DSNDERR_H

#include <Ints.h>

// <dsound.h> needs the multimedia types declared before it.
#include <mmsystem.h>

void ConfigureSoundErrorReporting(b32 debugLog, b32 errorDialogs, b32 errorBeeps, b32 formatErrors);

// Every caller passes the __FILE__ and __LINE__ of its own source line; the
// line arguments in this library are those original line numbers.
void ReportSoundError(char* file, i32 line, i32 hr);

extern b32 g_dsoundDebugLog;
extern b32 g_dsoundErrorDialogs;
extern b32 g_dsoundErrorBeeps;
extern b32 g_dsoundFormatErrors;

#endif // DSNDMGR_DSNDERR_H
