#include <StdAfx.h>

#include <rva.h>

#include <DDrawMgr/ddrawmgr.h>
#include <DDrawMgr/DirectDrawMgr.h>

#include <ddraw.h>
#include <stdio.h>
#include <string.h>

DATA(0x00283eb8)
static b32 s_logEnabled = false;
DATA(0x00283ebc)
static b32 s_msgBoxEnabled = false;
DATA(0x00283ec0)
static b32 s_beepEnabled = false;
DATA(0x00283ec4)
static b32 s_traceEnabled = false;

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x001413d0, 0x27)
void SetDDrawReportModes(b32 log, b32 msgBox, b32 beep, b32 trace) {
    s_logEnabled = log;
    s_msgBoxEnabled = msgBox;
    s_beepEnabled = beep;
    s_traceEnabled = trace;
}

RVA(0x00141400, 0x870)
void CDirectDrawMgr::ReportError(char* file, i32 line, HRESULT hr) {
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
        case DDERR_UNSUPPORTED:
            strcpy(szCode, "DDERR_UNSUPPORTED");
            strcpy(szMsg, "Action not supported");
            break;
        case DDERR_GENERIC:
            strcpy(szCode, "DDERR_GENERIC");
            strcpy(szMsg, "Generic failure");
            break;
        case DDERR_OUTOFMEMORY:
            strcpy(szCode, "DDERR_OUTOFMEMORY");
            strcpy(szMsg, "No message");
            break;
        case DDERR_INVALIDPARAMS:
            strcpy(szCode, "DDERR_INVALIDPARAMS");
            strcpy(szMsg, "No message");
            break;
        case DDERR_INVALIDCAPS:
            strcpy(szCode, "DDERR_INVALIDCAPS");
            strcpy(szMsg, "One or more of the caps bits passed to the callback are incorrect");
            break;
        case DDERR_INVALIDMODE:
            strcpy(szCode, "DDERR_INVALIDMODE");
            strcpy(szMsg, "No message");
            break;
        case DDERR_INVALIDOBJECT:
            strcpy(szCode, "DDERR_INVALIDOBJECT");
            strcpy(szMsg, "No message");
            break;
        case DDERR_INVALIDPIXELFORMAT:
            strcpy(szCode, "DDERR_INVALIDPIXELFORMAT");
            strcpy(szMsg, "Pixel format was invalid as specified.");
            break;
        case DDERR_INVALIDRECT:
            strcpy(szCode, "DDERR_INVALIDRECT");
            strcpy(szMsg, "No message");
            break;
        case DDERR_LOCKEDSURFACES:
            strcpy(szCode, "DDERR_LOCKEDSURFACES");
            strcpy(szMsg, "No message");
            break;
        case DDERR_NO3D:
            strcpy(szCode, "DDERR_NO3D");
            strcpy(szMsg, "No message");
            break;
        case DDERR_NOALPHAHW:
            strcpy(szCode, "DDERR_NOALPHAHW");
            strcpy(szMsg, "No message");
            break;
        case DDERR_NOCOLORCONVHW:
            strcpy(szCode, "DDERR_NOCOLORCONVHW");
            strcpy(szMsg, "No message");
            break;
        case DDERR_NOCOOPERATIVELEVELSET:
            strcpy(szCode, "DDERR_NOCOOPERATIVELEVELSET");
            strcpy(
                szMsg,
                "Create function called without DirectDraw object method SetCooperativeLevel being "
                "called"
            );
            break;
        case DDERR_NOEXCLUSIVEMODE:
            strcpy(szCode, "DDERR_NOEXCLUSIVEMODE");
            strcpy(szMsg, "No message");
            break;
        case DDERR_NOGDI:
            strcpy(szCode, "DDERR_NOGDI");
            strcpy(szMsg, "There is no GDI present");
            break;
        case DDERR_NOMIRRORHW:
            strcpy(szCode, "DDERR_NOMIRRORHW");
            strcpy(
                szMsg,
                "Operation could not be carried out because there is no hardware present or "
                "available."
            );
            break;
        case DDERR_NOTFOUND:
            strcpy(szCode, "DDERR_NOTFOUND");
            strcpy(szMsg, "Request item was not found");
            break;
        case DDERR_NOOVERLAYHW:
            strcpy(szCode, "DDERR_NOOVERLAYHW");
            strcpy(szMsg, "No message");
            break;
        case DDERR_NORASTEROPHW:
            strcpy(szCode, "DDERR_NORASTEROPHW");
            strcpy(szMsg, "No message");
            break;
        case DDERR_NOROTATIONHW:
            strcpy(szCode, "DDERR_NOROTATEHW");
            strcpy(szMsg, "No message");
            break;
        case DDERR_NOSTRETCHHW:
            strcpy(szCode, "DDERR_NOSTRETCHHW");
            strcpy(szMsg, "No message");
            break;
        case DDERR_NOT8BITCOLOR:
            strcpy(szCode, "DDERR_NOT8BITCOLOR");
            strcpy(szMsg, "No message");
            break;
        case DDERR_NOTEXTUREHW:
            strcpy(szCode, "DDERR_NOTEXTUREHW");
            strcpy(szMsg, "No message");
            break;
        case DDERR_NOVSYNCHW:
            strcpy(szCode, "DDERR_NOVSYNCHW");
            strcpy(szMsg, "No message");
            break;
        case DDERR_NOZBUFFERHW:
            strcpy(szCode, "DDERR_NOZBUFFERHW");
            strcpy(szMsg, "No message");
            break;
        case DDERR_OUTOFCAPS:
            strcpy(szCode, "DDERR_OUTOFCAPS");
            strcpy(szMsg, "No message");
            break;
        case DDERR_OUTOFVIDEOMEMORY:
            strcpy(szCode, "DDERR_OUTOFVIDEOMEMORY");
            strcpy(szMsg, "No message");
            break;
        case DDERR_PALETTEBUSY:
            strcpy(szCode, "DDERR_PALETTEBUSY");
            strcpy(szMsg, "No message");
            break;
        case DDERR_SURFACEBUSY:
            strcpy(szCode, "DDERR_SURFACEBUSY");
            strcpy(szMsg, "No message");
            break;
        case DDERR_SURFACEISOBSCURED:
            strcpy(szCode, "DDERR_SURFACEISOBSCURED");
            strcpy(szMsg, "No message");
            break;
        case DDERR_SURFACELOST:
            strcpy(szCode, "DDERR_SURFACELOST");
            strcpy(szMsg, "No message");
            break;
        case DDERR_SURFACENOTATTACHED:
            strcpy(szCode, "DDERR_SURFACENOTATTACHED");
            strcpy(szMsg, "The requested surface is not attached");
            break;
        case DDERR_TOOBIGSIZE:
            strcpy(szCode, "DDERR_TOOBIGSIZE");
            strcpy(szMsg, "No message");
            break;
        case DDERR_TOOBIGWIDTH:
            strcpy(szCode, "DDERR_TOOBIGWIDTH");
            strcpy(szMsg, "No message");
            break;
        case DDERR_VERTICALBLANKINPROGRESS:
            strcpy(szCode, "DDERR_VERTICALBLANKINPROGRESS");
            strcpy(szMsg, "No message");
            break;
        case DDERR_WASSTILLDRAWING:
            strcpy(szCode, "DDERR_WASTILLDRAWING");
            strcpy(
                szMsg,
                "The previous Blt which is transfering information to or from this Surface is "
                "incomplete"
            );
            break;
        case DDERR_NODIRECTDRAWHW:
            strcpy(szCode, "DDERR_NODIRECTDRAWHW");
            strcpy(szMsg, "No message");
            break;
        case DDERR_DIRECTDRAWALREADYCREATED:
            strcpy(szCode, "DDERR_DIRECTDRAWALREADYCREATED");
            strcpy(szMsg, "No message");
            break;
        case DDERR_XALIGN:
            strcpy(szCode, "DDERR_XALIGN");
            strcpy(szMsg, "Rectangle provided was not horizontally aligned on a DWORD boundary");
            break;
        case DDERR_HWNDSUBCLASSED:
            strcpy(szCode, "DDERR_HWNDSUBCLASSED");
            strcpy(szMsg, "No message");
            break;
        case DDERR_HWNDALREADYSET:
            strcpy(szCode, "DDERR_HWNDALREADYSET");
            strcpy(szMsg, "No message");
            break;
        case DDERR_NOPALETTEHW:
            strcpy(szCode, "DDERR_NOPALETTEHW");
            strcpy(szMsg, "No hardware support for 16 or 256 color palettes");
            break;
        case DDERR_PRIMARYSURFACEALREADYEXISTS:
            strcpy(szCode, "DDERR_PRIMARYSURFACEALREADYEXISTS");
            strcpy(szMsg, "This process already has created a primary surface");
            break;
        case DDERR_EXCLUSIVEMODEALREADYSET:
            strcpy(szCode, "DDERR_EXCLUSIVEMODEALREADYSET");
            strcpy(szMsg, "No message");
            break;
        case DDERR_NOTLOCKED:
            // Retail bug: this is the name of another error; the code is DDERR_NOTLOCKED.
            strcpy(szCode, "DDERR_LOCKEDSURFACES");
            strcpy(szMsg, "No message");
            break;
        case DD_OK:
            strcpy(szCode, "DD_OK");
            strcpy(szMsg, "No error");
            break;
    }

    if (s_logEnabled) {
        if (file != NULL && line > 0) {
            sprintf(szLine, "%s, line %i: %s (%i) - %s\n", file, line, szCode, code, szMsg);
        } else {
            sprintf(szLine, "%s (%i) - %s\n", szCode, code, szMsg);
        }
        DDrawLogLine(szLine);
    }
    if (s_msgBoxEnabled) {
        if (file != NULL && line > 0) {
            sprintf(szLine, "%s, line %i\n\n%s (%i)\n\n%s", file, line, szCode, code, szMsg);
        } else {
            sprintf(szLine, "%s (%i)\n\n%s", szCode, code, szMsg);
        }
        MessageBoxA(NULL, szLine, "DirectDrawMgr", MB_ICONEXCLAMATION);
    }
}
