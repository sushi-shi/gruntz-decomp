#ifndef GRUNTZ_WWD_STDAFX_H
#define GRUNTZ_WWD_STDAFX_H

// The prelude of the world framework's second library. Its stdafx.h does not survive; this
// one is inferred from those that do. dibmgr, RegMgr, RezMgr and stdlith read
// afxwin.h and afxext.h and define no VC_EXTRALEAN. This library's headers hold
// templates of MFC as well.
#include <afxwin.h>
#include <afxext.h>
#include <afxtempl.h>

#endif // GRUNTZ_WWD_STDAFX_H
