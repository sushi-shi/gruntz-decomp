#include <StdAfx.h>

#include <rva.h>

#include <Dsndmgr/DSndErr.h>

#include <dsound.h>
#include <stdio.h>
#include <string.h>

DATA(0x00253c4c)
static BOOL s_logEnabled = FALSE;
DATA(0x00253c50)
static BOOL s_msgBoxEnabled = FALSE;
DATA(0x00253c54)
static BOOL s_beepEnabled = FALSE;
DATA(0x00253c58)
static BOOL s_traceEnabled = FALSE;

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00138120, 0x27)
void SetDSoundReportModes(BOOL log, BOOL msgBox, BOOL beep, BOOL trace) {
    s_logEnabled = log;
    s_msgBoxEnabled = msgBox;
    s_beepEnabled = beep;
    s_traceEnabled = trace;
}

RVA(0x00138150, 0x33b)
void ReportSoundError(char* file, i32 line, HRESULT hr) {
    char szCode[64];
    char szMsg[256];
    char szLine[512];

    if (s_beepEnabled) {
        MessageBeep(MB_ICONEXCLAMATION);
    }
    if (!s_logEnabled && !s_msgBoxEnabled && !s_traceEnabled) {
        return;
    }

    i32 code = HRESULT_CODE(hr);

    strcpy(szMsg, "Unknown Error Message");
    sprintf(szCode, "Unknown Error Code");
    strcpy(szLine, "");

    switch (hr) {
        case DS_OK:
            strcpy(szCode, "DS_OK");
            strcpy(szMsg, "No error");
            break;
        case DSERR_ALLOCATED:
            strcpy(szCode, "DSERR_ALLOCATED");
            strcpy(szMsg, "No message");
            break;
        case DSERR_CONTROLUNAVAIL:
            strcpy(szCode, "DSERR_CONTROLUNAVAIL");
            strcpy(szMsg, "No message");
            break;
        case DSERR_INVALIDPARAM:
            strcpy(szCode, "DSERR_INVALIDPARAM");
            strcpy(szMsg, "No message");
            break;
        case DSERR_INVALIDCALL:
            strcpy(szCode, "DSERR_INVALIDCALL");
            strcpy(szMsg, "No message");
            break;
        case DSERR_GENERIC:
            strcpy(szCode, "DSERR_GENERIC");
            strcpy(szMsg, "No message");
            break;
        case DSERR_PRIOLEVELNEEDED:
            strcpy(szCode, "DSERR_PRIOLEVELNEEDED");
            strcpy(szMsg, "No message");
            break;
        case DSERR_OUTOFMEMORY:
            strcpy(szCode, "DSERR_OUTOFMEMORY");
            strcpy(szMsg, "No message");
            break;
        case DSERR_BADFORMAT:
            strcpy(szCode, "DSERR_BADFORMAT");
            strcpy(szMsg, "No message");
            break;
        case DSERR_UNSUPPORTED:
            strcpy(szCode, "DSERR_UNSUPPORTED");
            strcpy(szMsg, "No message");
            break;
        case DSERR_NODRIVER:
            strcpy(szCode, "DSERR_NODRIVER");
            strcpy(szMsg, "No message");
            break;
        case DSERR_NOAGGREGATION:
            strcpy(szCode, "DSERR_NOAGGREGATION");
            strcpy(szMsg, "No message");
            break;
        case DSERR_BUFFERLOST:
            strcpy(szCode, "DSERR_BUFFERLOST");
            strcpy(szMsg, "No message");
            break;
        case DSERR_OTHERAPPHASPRIO:
            strcpy(szCode, "DSERR_OTHERAPPHASPRIO");
            strcpy(szMsg, "No message");
            break;
    }

    if (s_logEnabled) {
        if (file != NULL && line > 0) {
            sprintf(szLine, "%s, line %i: %s (%i) - %s\n", file, line, szCode, code, szMsg);
        } else {
            sprintf(szLine, "%s (%i) - %s\n", szCode, code, szMsg);
        }
        OutputDebugStringA(szLine);
    }
    if (s_msgBoxEnabled) {
        if (file != NULL && line > 0) {
            sprintf(szLine, "%s, line %i\n\n%s (%i)\n\n%s", file, line, szCode, code, szMsg);
        } else {
            sprintf(szLine, "%s (%i)\n\n%s", szCode, code, szMsg);
        }
        MessageBoxA(NULL, szLine, "DirectSoundMgr", MB_ICONEXCLAMATION);
    }
}
