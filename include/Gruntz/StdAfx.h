#ifndef GRUNTZ_GRUNTZ_STDAFX_H
#define GRUNTZ_GRUNTZ_STDAFX_H

// The Gruntz project's prelude: every .cpp of the project includes it first,
// and the build precompiles it (config/units.toml [pch.gruntz]). A header
// stands here when retail has the inline bodies of its classes behind a
// unit's own functions, which cl 5.0 does only for classes inside the
// precompiled header. They stand there in the order of these headers: retail
// has CSprite's in front of CMotionMgr's, those in front of CUserLogic's, and
// CTimer::Archive behind them.

// afxext.h and afxdisp.h are the two lines of the MFC AppWizard of Visual C++ 5.0
// that <StdAfx.h> leaves out. With them the bodies in front of CSprite are as long
// as retail has them: CSprite::SetAni stands behind the last function of Grunt.cpp.
#include <StdAfx.h>
#include <afxext.h>
#include <afxdisp.h>

#include <ButeMgr/ButeMgr.h>
#include <Wap/Wap.h>
#include <Wap/Dynamic.h>
#include <Gruntz/MotionMgr.h>
#include <Gruntz/LogicTypeTableInline.h>
#include <Gruntz/MovingLogic.h>
#include <Gruntz/SoundMgr.h>
#include <Gruntz/UserLogic.h>
#include <Gruntz/SerialRecords.h>
#include <Gruntz/WapSerializationInline.h>
#include <RegMgr/RegMgr.h>
#include <Wap32/Wap32.h>

#endif // GRUNTZ_GRUNTZ_STDAFX_H
