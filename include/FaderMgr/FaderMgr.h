#ifndef GRUNTZ_GRUNTZ_CFADERMGR_H
#define GRUNTZ_GRUNTZ_CFADERMGR_H

#include <rva.h>

#include <FaderMgr/Fader.h>
#include <Ints.h>
#include <Wap32/Object.h>

GZ_ENUM_FORWARD(FaderType);

typedef CArray<CFader*, CFader*> CFaderArray;

class CFaderMgr {
public:
    CFaderMgr();
    ~CFaderMgr();
    b32 Init(
        class CDirectDrawSurface* target,
        class CDirectDrawSurface* source,
        class CDirectDrawMgr* manager
    );
    void Term();
    CFader* Add(FaderType nFaderType, class CFaderInit* pInit);

    void Remove(CFader* pFader);
    void DeleteAll();

    void SetTraceEnabled(b32 enabled);
    void Trace(CString s);

    class CDirectDrawSurface* m_defaultTarget;
    class CDirectDrawSurface* m_defaultSource;
    b32 m_initialized;
    b32 m_traceEnabled;
    CFaderArray m_faders;

    class CDirectDrawMgr* m_deviceManager;
};

#endif // GRUNTZ_GRUNTZ_CFADERMGR_H
