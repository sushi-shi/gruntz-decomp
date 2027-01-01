#ifndef DSNDMGR_DSNDERR_H
#define DSNDMGR_DSNDERR_H

#include <Ints.h>

// <dsound.h> needs the multimedia types declared before it.
#include <mmsystem.h>

void SetDSoundReportModes(BOOL log, BOOL msgBox, BOOL beep, BOOL trace);

// Every caller passes the __FILE__ and __LINE__ of its own source line; the
// line arguments in this library are those original line numbers.
void ReportSoundError(char* file, i32 line, HRESULT hr);

#endif // DSNDMGR_DSNDERR_H
