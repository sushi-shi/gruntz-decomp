#ifndef GRUNTZ_GRUNTZ_CFADERMGR_H
#define GRUNTZ_GRUNTZ_CFADERMGR_H

#include <rva.h>

#include <Gruntz/Fader.h>
#include <Ints.h>
#include <Wap32/Object.h>

GZ_ENUM_FORWARD(FaderKind);

typedef CArray<CFader*, CFader*> CFaderArray;

class CFaderMgr {
public:
    CFaderMgr();
    ~CFaderMgr();
    b32
    SetDefaults(class CDDSurface* target, class CDDSurface* source, class CDirectDrawMgr* manager);
    void Term();
    CFader* Add(FaderKind nFaderType, class CFaderConfig* pInit);

    void Remove(CFader* pFader);
    void DeleteAll();

    void SetTraceEnabled(b32 enabled);
    void Trace(CString s);

    class CDDSurface* m_defaultTarget;
    class CDDSurface* m_defaultSource;
    b32 m_initialized;
    b32 m_traceEnabled;
    CFaderArray m_faders;

    class CDirectDrawMgr* m_deviceManager;
};

#endif // GRUNTZ_GRUNTZ_CFADERMGR_H
