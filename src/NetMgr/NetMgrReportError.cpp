#include <StdAfx.h>

#include <rva.h>

#include <NetMgr/NetMgrReportError.h>

#include <Enums.h>
#include <NetMgr/NetMgr.h>

#include <dplay.h>
#include <stdio.h>
#include <string.h>

DATA(0x002bf6e8)
static b32 s_logEnabled = false;
DATA(0x002bf6ec)
static b32 s_msgBoxEnabled = false;
DATA(0x002bf6f0)
static b32 s_beepEnabled = false;
DATA(0x002bf6f4)
static b32 s_traceEnabled = false;
DATA(0x002bf6f8)
static HRESULT s_hr = DP_OK;
DATA(0x002bf6fc)
i32 g_netErrorCode = 0;
DATA(0x002bf700)
char g_szNetErrorName[64] = "";
DATA(0x002bf740)
static char s_szMsg[256] = "";

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x00177670, 0x27)
void CNetMgr::SetReportMode(b32 log, b32 msgBox, b32 beep, b32 trace) {
    s_logEnabled = log;
    s_msgBoxEnabled = msgBox;
    s_beepEnabled = beep;
    s_traceEnabled = trace;
}

RVA(0x001776a0, 0xa01)
void CNetMgr::ReportError(const char* file, i32 line, HRESULT hr, HWND hWnd) {
    char szLine[512];

    g_netErrorCode = HRESULT_CODE(hr);
    s_hr = hr;

    if (s_beepEnabled) {
        MessageBeep(MB_ICONEXCLAMATION);
    }

    strcpy(s_szMsg, "Unknown Error Message");
    sprintf(g_szNetErrorName, "Unknown Error Code");
    strcpy(szLine, "");

    switch (hr) {
        case DP_OK:
            strcpy(g_szNetErrorName, "DP_OK");
            strcpy(s_szMsg, "No error");
            break;
        case DPERR_ALREADYINITIALIZED:
            strcpy(g_szNetErrorName, "DPERR_ALREADYINITIALIZED");
            strcpy(s_szMsg, "This object is already initialized.");
            break;
        case DPERR_ACCESSDENIED:
            strcpy(g_szNetErrorName, "DPERR_ACCESSDENIED");
            strcpy(s_szMsg, "The session is full or an incorrect password was supplied.");
            break;
        case DPERR_ACTIVEPLAYERS:
            strcpy(g_szNetErrorName, "DPERR_ACTIVEPLAYERS");
            strcpy(
                s_szMsg,
                "The requested operation cannot be performed because there are existing active "
                "players."
            );
            break;
        case DPERR_BUFFERTOOSMALL:
            strcpy(g_szNetErrorName, "DPERR_BUFFERTOOSMALL");
            strcpy(
                s_szMsg,
                "The supplied buffer is not large enough to contain the requested data."
            );
            break;
        case DPERR_CANTADDPLAYER:
            strcpy(g_szNetErrorName, "DPERR_CANTADDPLAYER");
            strcpy(s_szMsg, "The player cannot be added to the session.");
            break;
        case DPERR_CANTCREATEGROUP:
            strcpy(g_szNetErrorName, "DPERR_CANTCREATEGROUP");
            strcpy(s_szMsg, "A new group cannot be created.");
            break;
        case DPERR_CANTCREATEPLAYER:
            strcpy(g_szNetErrorName, "DPERR_CANTCREATEPLAYER");
            strcpy(s_szMsg, "A new player cannot be created.");
            break;
        case DPERR_CANTCREATESESSION:
            strcpy(g_szNetErrorName, "DPERR_CANTCREATESESSION");
            strcpy(s_szMsg, "A new session cannot be created.");
            break;
        case DPERR_CAPSNOTAVAILABLEYET:
            strcpy(g_szNetErrorName, "DPERR_CAPSNOTAVAILABLEYET");
            strcpy(
                s_szMsg,
                "The capabilities of the DirectPlay object have not been determined yet."
            );
            break;
        case DPERR_EXCEPTION:
            strcpy(g_szNetErrorName, "DPERR_EXCEPTION");
            strcpy(s_szMsg, "An exception occurred when processing the request.");
            break;
        case DPERR_GENERIC:
            strcpy(g_szNetErrorName, "DPERR_GENERIC");
            strcpy(s_szMsg, "An undefined error condition occurred.");
            break;
        case DPERR_INVALIDFLAGS:
            strcpy(g_szNetErrorName, "DPERR_INVALIDFLAGS");
            strcpy(s_szMsg, "The flags passed to this function are invalid.");
            break;
        case DPERR_INVALIDOBJECT:
            strcpy(g_szNetErrorName, "DPERR_INVALIDOBJECT");
            strcpy(s_szMsg, "The DirectPlay object pointer is invalid.");
            break;
        case DPERR_INVALIDPARAMS:
            strcpy(g_szNetErrorName, "DPERR_INVALIDPARAMS");
            strcpy(s_szMsg, "One or more of the parameters passed to the function are invalid.");
            break;
        case DPERR_INVALIDPLAYER:
            strcpy(g_szNetErrorName, "DPERR_INVALIDPLAYER");
            strcpy(
                s_szMsg,
                "The player ID is not recognized as a valid player ID for this game session."
            );
            break;
        case DPERR_NOCAPS:
            strcpy(g_szNetErrorName, "DPERR_NOCAPS");
            strcpy(
                s_szMsg,
                "The communication link underneath DirectPlay is not capable of this function."
            );
            break;
        case DPERR_NOCONNECTION:
            strcpy(g_szNetErrorName, "DPERR_NOCONNECTION");
            strcpy(s_szMsg, "No communication link was established.");
            break;
        case DPERR_OUTOFMEMORY:
            strcpy(g_szNetErrorName, "DPERR_OUTOFMEMORY");
            strcpy(s_szMsg, "There is insufficient memory to perform the requested operation.");
            break;
        case DPERR_NOMESSAGES:
            strcpy(g_szNetErrorName, "DPERR_NOMESSAGES");
            strcpy(s_szMsg, "There are no messages to be received.");
            break;
        case DPERR_NONAMESERVERFOUND:
            strcpy(g_szNetErrorName, "DPERR_NONAMESERVERFOUND");
            strcpy(
                s_szMsg,
                "No name server (host) could be found or created. A host must exist in order to "
                "create a player."
            );
            break;
        case DPERR_NOPLAYERS:
            strcpy(g_szNetErrorName, "DPERR_NOPLAYERS");
            strcpy(s_szMsg, "There are no active players in the session.");
            break;
        case DPERR_NOSESSIONS:
            strcpy(g_szNetErrorName, "DPERR_NOSESSIONS");
            strcpy(s_szMsg, "There are no existing sessions for this game.");
            break;
        case DPERR_SENDTOOBIG:
            strcpy(g_szNetErrorName, "DPERR_SENDTOOBIG");
            strcpy(
                s_szMsg,
                "The message buffer passed to the IDirectPlay2::Send method is larger than allowed."
            );
            break;
        case DPERR_TIMEOUT:
            strcpy(g_szNetErrorName, "DPERR_TIMEOUT");
            strcpy(s_szMsg, "The operation could not be completed in the specified time.");
            break;
        case DPERR_UNAVAILABLE:
            strcpy(g_szNetErrorName, "DPERR_UNAVAILABLE");
            strcpy(s_szMsg, "The requested function is not available at this time.");
            break;
        case DPERR_UNSUPPORTED:
            strcpy(g_szNetErrorName, "DPERR_UNSUPPORTED");
            strcpy(s_szMsg, "The function is not available in this implementation.");
            break;
        case DPERR_BUSY:
            strcpy(g_szNetErrorName, "DPERR_BUSY");
            strcpy(s_szMsg, "The DirectPlay message queue is full.");
            break;
        case DPERR_USERCANCEL:
            strcpy(g_szNetErrorName, "DPERR_USERCANCEL");
            strcpy(
                s_szMsg,
                "The user canceled the connection process during a call to the IDirectPlay2::Open "
                "method."
            );
            break;
        case DPERR_PLAYERLOST:
            strcpy(g_szNetErrorName, "DPERR_PLAYERLOST");
            strcpy(s_szMsg, "A player has lost the connection to the session.");
            break;
        case DPERR_SESSIONLOST:
            strcpy(g_szNetErrorName, "DPERR_SESSIONLOST");
            strcpy(s_szMsg, "The connection to the session has been lost.");
            break;
        case DPERR_BUFFERTOOLARGE:
            strcpy(g_szNetErrorName, "DPERR_BUFFERTOOLARGE");
            strcpy(s_szMsg, "The data buffer is too large to store.");
            break;
        case DPERR_CANTCREATEPROCESS:
            strcpy(g_szNetErrorName, "DPERR_CANTCREATEPROCESS");
            strcpy(s_szMsg, "Can't launch the application.");
            break;
        case DPERR_APPNOTSTARTED:
            strcpy(g_szNetErrorName, "DPERR_APPNOTSTARTED");
            strcpy(s_szMsg, "The application has not been started yet.");
            break;
        case DPERR_INVALIDINTERFACE:
            strcpy(g_szNetErrorName, "DPERR_INVALIDINTERFACE");
            strcpy(s_szMsg, "The interface parameter is invalid.");
            break;
        case DPERR_UNKNOWNAPPLICATION:
            strcpy(g_szNetErrorName, "DPERR_UNKNOWNAPPLICATION");
            strcpy(s_szMsg, "An unknown application was specified.");
            break;
        case DPERR_NOTLOBBIED:
            strcpy(g_szNetErrorName, "DPERR_NOTLOBBIED");
            strcpy(
                s_szMsg,
                "Returned by IDirectPlayLobby::Connect if the application was not launched using "
                "IDirectPlayLobby::RunApplication"
            );
            break;
    }

    if (!s_logEnabled && !s_msgBoxEnabled && !s_traceEnabled) {
        return;
    }

    if (s_logEnabled) {
        if (file != NULL && line > 0) {
            sprintf(
                szLine,
                "%s, line %i: %s (%i) - %s\n",
                file,
                line,
                g_szNetErrorName,
                g_netErrorCode,
                s_szMsg
            );
        } else {
            sprintf(szLine, "%s (%i) - %s\n", g_szNetErrorName, g_netErrorCode, s_szMsg);
        }
    }

    if (s_msgBoxEnabled) {
        if (file != NULL && line > 0) {
            sprintf(
                szLine,
                "%s, line %i\n\n%s (%i)\n\n%s",
                file,
                line,
                g_szNetErrorName,
                g_netErrorCode,
                s_szMsg
            );
        } else {
            sprintf(szLine, "%s (%i)\n\n%s", g_szNetErrorName, g_netErrorCode, s_szMsg);
        }

        MessageBoxA(hWnd, szLine, "Net Manager", MB_ICONEXCLAMATION);
    }
}
