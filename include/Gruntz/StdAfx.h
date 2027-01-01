#ifndef GRUNTZ_GRUNTZ_STDAFX_H
#define GRUNTZ_GRUNTZ_STDAFX_H

// The Gruntz project's prelude: every .cpp of the project includes it first,
// and the build precompiles it (config/units.toml [pch.gruntz]). A header
// stands here when retail has the inline bodies of its classes behind a
// unit's own functions, which cl 5.0 does only for classes inside the
// precompiled header. They stand there in the order of these headers: retail
// has CPlane's in front of CDynamicMgr's, CSprite's in front of CMotionMgr's, those
// in front of CUserLogic's, and CTimer::Archive behind them.

// The MFC lines are those of the stdafx.h that the AppWizard of Visual C++ 5.0
// wrote for Monolith's programs of the time; the servers of Shogo and Blood II and
// ModelEdit survive with them, in this order. afxtempl.h is the project's own.
#define VC_EXTRALEAN

#include <afxwin.h>
#include <afxext.h>
#include <afxdisp.h>
#include <afxcmn.h>
#include <afxtempl.h>

// Clang's header mirror qualifies VC5's implicit member-pointer addresses.
#ifdef __clang__
#define MFC_MESSAGE_MAP_CLASS(theClass) typedef theClass MfcMessageMapClass;
#else
#define MFC_MESSAGE_MAP_CLASS(theClass)
#endif

#include <ButeMgr/ButeMgr.h>
#include <Wwd/AniInline.h>
#include <Wap/Wap.h>
#include <Wwd/VirtPage.h>
#include <Gruntz/WorldMgr.h>
#include <Wap/Dynamic.h>
#include <DDrawMgr/DynamicMgrScanInline.h>
#include <Gruntz/MotionMgr.h>
#include <Gruntz/LogicTypeTableInline.h>
#include <Gruntz/MovingLogic.h>
#include <Gruntz/SoundMgr.h>
#include <Gruntz/UserLogic.h>
#include <Gruntz/SerialRecords.h>
#include <Globals.h>
#include <Gruntz/WapSerializationInline.h>
#include <RegMgr/RegMgr.h>
#include <Wap32/Wap32.h>

#endif // GRUNTZ_GRUNTZ_STDAFX_H
