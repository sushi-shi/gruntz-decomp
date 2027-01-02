#ifndef GRUNTZ_SHADETABLE_STDAFX_H
#define GRUNTZ_SHADETABLE_STDAFX_H

// The prelude of the shade tables. Its stdafx.h does not survive; this
// one is inferred from those that do. dibmgr, RegMgr, RezMgr and stdlith read
// afxwin.h and afxext.h and define no VC_EXTRALEAN. This library's headers hold
// templates of MFC as well. afxcmn.h stands third, as in the prelude of ButeMgr: the sort
// keys of the cache need the names that it declares.
#include <afxwin.h>
#include <afxext.h>
#include <afxcmn.h>
#include <afxtempl.h>

#endif // GRUNTZ_SHADETABLE_STDAFX_H
