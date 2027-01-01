#ifndef GRUNTZ_SMACKMGR_STDAFX_H
#define GRUNTZ_SMACKMGR_STDAFX_H

// The prelude of the coder and the Smacker manager. Its stdafx.h does not survive; this
// one is inferred from those that do. dibmgr, RegMgr, RezMgr and stdlith read
// afxwin.h and afxext.h and define no VC_EXTRALEAN. This library's headers hold
// templates of MFC as well.
#include <afxwin.h>
#include <afxext.h>
#include <afxtempl.h>

#endif // GRUNTZ_SMACKMGR_STDAFX_H
