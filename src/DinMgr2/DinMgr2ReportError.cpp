#include <StdAfx.h>

#include <rva.h>

#include <DinMgr2/DirectInputMgr.h>

#include <stdio.h>
#include <string.h>

DATA(0x00253aa4)
static b32 s_logEnabled = false;
DATA(0x00253aa8)
static b32 s_msgBoxEnabled = false;
DATA(0x00253aac)
static b32 s_beepEnabled = false;
DATA(0x00253ab0)
static b32 s_traceEnabled = false;

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00133560, 0x27)
void SetDInputReportModes(b32 log, b32 msgBox, b32 beep, b32 trace) {
    s_logEnabled = log;
    s_msgBoxEnabled = msgBox;
    s_beepEnabled = beep;
    s_traceEnabled = trace;
}

RVA(0x00133590, 0x5be)
void CDirectInputMgr::ReportError(char* file, i32 line, HRESULT hr) {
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
        case DI_OK:
            // Retail bug: this is DirectDraw's name; the code is DI_OK.
            strcpy(szCode, "DD_OK");
            strcpy(szMsg, "No error");
            break;
        case DIERR_OLDDIRECTINPUTVERSION:
            strcpy(szCode, "DIERR_OLDDIRECTINPUTVERSION");
            strcpy(szMsg, "The application requires a newer version of DirectInput.");
            break;
        case DIERR_BADDRIVERVER:
            strcpy(szCode, "DIERR_BADDRIVERVER");
            strcpy(
                szMsg,
                "The object could not be created due to an incompatible driver version or "
                "mismatched or incomplete driver components."
            );
            break;
        case DIERR_DEVICENOTREG:
            strcpy(szCode, "DIERR_DEVICENOTREG");
            strcpy(
                szMsg,
                "The device or device instance or effect is not registered with DirectInput."
            );
            break;
        case DIERR_NOTFOUND:
            strcpy(szCode, "DIERR_NOTFOUND");
            strcpy(szMsg, "The requested object does not exist.");
            break;
        case DIERR_INVALIDPARAM:
            strcpy(szCode, "DIERR_INVALIDPARAM");
            strcpy(szMsg, "No message");
            break;
        case DIERR_NOINTERFACE:
            strcpy(szCode, "DIERR_NOINTERFACE");
            strcpy(szMsg, "The specified interface is not supported by the object.");
            break;
        case DIERR_GENERIC:
            strcpy(szCode, "DIERR_GENERIC");
            strcpy(szMsg, "An undetermined error occured inside the DInput subsystem.");
            break;
        case DIERR_OUTOFMEMORY:
            strcpy(szCode, "DIERR_OUTOFMEMORY");
            strcpy(szMsg, "No message");
            break;
        case DIERR_UNSUPPORTED:
            strcpy(szCode, "DIERR_UNSUPPORTED");
            strcpy(szMsg, "The function called is not supported at this time.");
            break;
        case DIERR_NOTINITIALIZED:
            strcpy(szCode, "DIERR_NOTINITIALIZED");
            strcpy(szMsg, "This object has not been initialized.");
            break;
        case DIERR_ALREADYINITIALIZED:
            strcpy(szCode, "DIERR_ALREADYINITIALIZED");
            strcpy(szMsg, "This object is already initialized.");
            break;
        case DIERR_INPUTLOST:
            strcpy(szCode, "DIERR_INPUTLOST");
            strcpy(szMsg, "Access to the device has been lost.  It must be re-acquired.");
            break;
        case DIERR_ACQUIRED:
            strcpy(szCode, "DIERR_ACQUIRED");
            strcpy(szMsg, "The operation cannot be performed while the device is acquired.");
            break;
        case DIERR_NOTACQUIRED:
            strcpy(szCode, "DIERR_NOTACQUIRED");
            strcpy(szMsg, "The operation cannot be performed unless the device is acquired.");
            break;
        case DIERR_READONLY:
            strcpy(szCode, "DIERR_READONLY");
            strcpy(szMsg, "The specified property cannot be changed.");
            break;
        case DIERR_INSUFFICIENTPRIVS:
            strcpy(szCode, "DIERR_INSUFFICIENTPRIVS");
            strcpy(szMsg, "No message");
            break;
    }

    if (s_logEnabled) {
        if (file != NULL && line > 0) {
            sprintf(szLine, "%s, line %i: %s (%i) - %s\n", file, line, szCode, code, szMsg);
        } else {
            sprintf(szLine, "%s (%i) - %s\n", szCode, code, szMsg);
        }
    }
    if (s_msgBoxEnabled) {
        if (file != NULL && line > 0) {
            sprintf(szLine, "%s, line %i\n\n%s (%i)\n\n%s", file, line, szCode, code, szMsg);
        } else {
            sprintf(szLine, "%s (%i)\n\n%s", szCode, code, szMsg);
        }
        MessageBoxA(NULL, szLine, "DirectInputMgr2", MB_ICONEXCLAMATION);
    }
}
