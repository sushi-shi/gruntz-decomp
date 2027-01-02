#include <FaderMgr/StdAfx.h>

#include <rva.h>

#include <FaderMgr/FaderMgr.h>

#include <FaderMgr/FaderInitType.h>
#include <FaderMgr/FaderShapeInit.h>
#include <FaderMgr/FaderSubtypes.h>
#include <FaderMgr/FaderType.h>

#include <string.h>

RVA(0x0017d8f0, 0x1e)
CFaderMgr::CFaderMgr() {
    m_initialized = false;
    m_traceEnabled = false;
}

RVA(0x0017d910, 0x65)
CFaderMgr::~CFaderMgr() {
    Term();
}

RVA(0x0017d980, 0x1f)
b32 CFaderMgr::Init(
    CDirectDrawSurface* target,
    CDirectDrawSurface* source,
    CDirectDrawMgr* manager
) {
    m_defaultTarget = target;
    m_defaultSource = source;
    m_deviceManager = manager;
    m_initialized = true;
    return true;
}

RVA(0x0017d9a0, 0x11)
void CFaderMgr::Term() {
    DeleteAll();
    m_initialized = false;
}

RVA(0x0017d9c0, 0x7a0)
CFader* CFaderMgr::Add(FaderType nFaderType, CFaderInit* pInit) {
    CFader* fader = NULL;

    switch (nFaderType) {
        case FADER_TYPE_SHAPE: {
            if (pInit != NULL && pInit->m_kind != FADER_INIT_SHAPE) {
                Trace(
                    "CFaderMgr::Add (..., pInit ) - pInit does not point to the correct derived "
                    "class"
                );
                return NULL;
            }
            CFaderShape* f = new CFaderShape;
            fader = f;
            f->SetDefaultSurfaces(m_defaultTarget, m_defaultSource);
            f->SetDeviceManager(m_deviceManager);
            if (pInit == NULL) {
                CFaderShapeInit init;
                if (!f->Init(&init)) {
                    Trace("CFaderMgr::Add (...) - Invalid init class");
                    delete fader;
                    return NULL;
                }
            } else {
                if (!f->Init(pInit)) {
                    Trace("CFaderMgr::Add (...) - Invalid init class");
                    delete fader;
                    return NULL;
                }
            }
            break;
        }
        case FADER_TYPE_LIGHT: {
            if (pInit != NULL && pInit->m_kind != FADER_INIT_LIGHT) {
                Trace(
                    "CFaderMgr::Add (..., pInit ) - pInit does not point to the correct derived "
                    "class"
                );
                return NULL;
            }
            CFaderLight* f = new CFaderLight;
            fader = f;
            f->SetDefaultSurfaces(m_defaultTarget, m_defaultSource);
            f->SetDeviceManager(m_deviceManager);
            if (pInit == NULL) {
                CFaderLightInit init;
                if (!f->Init(&init)) {
                    Trace("CFaderMgr::Add (...) - Invalid init class");
                    delete fader;
                    return NULL;
                }
            } else {
                if (!f->Init(pInit)) {
                    Trace("CFaderMgr::Add (...) - Invalid init class");
                    delete fader;
                    return NULL;
                }
            }
            break;
        }
        case FADER_TYPE_SINE: {
            if (pInit != NULL && pInit->m_kind != FADER_INIT_SINE) {
                Trace(
                    "CFaderMgr::Add (..., pInit ) - pInit does not point to the correct derived "
                    "class"
                );
                return NULL;
            }
            CFaderSine* f = new CFaderSine;
            fader = f;
            f->SetDefaultSurfaces(m_defaultTarget, m_defaultSource);
            f->SetDeviceManager(m_deviceManager);
            if (pInit == NULL) {
                CFaderSineInit init;
                if (!f->Init(&init)) {
                    Trace("CFaderMgr::Add (...) - Invalid init class");
                    delete fader;
                    return NULL;
                }
            } else {
                if (!f->Init(pInit)) {
                    Trace("CFaderMgr::Add (...) - Invalid init class");
                    delete fader;
                    return NULL;
                }
            }
            break;
        }
        case FADER_TYPE_RADIAL: {
            if (pInit != NULL && pInit->m_kind != FADER_INIT_RADIAL) {
                Trace(
                    "CFaderMgr::Add (..., pInit ) - pInit does not point to the correct derived "
                    "class"
                );
                return NULL;
            }
            CFaderRadial* f = new CFaderRadial;
            fader = f;
            f->SetDefaultSurfaces(m_defaultTarget, m_defaultSource);
            f->SetDeviceManager(m_deviceManager);
            if (pInit == NULL) {
                CFaderRadialInit init;
                if (!f->Init(&init)) {
                    Trace("CFaderMgr::Add (...) - Invalid init class");
                    delete fader;
                    return NULL;
                }
            } else {
                if (!f->Init(pInit)) {
                    Trace("CFaderMgr::Add (...) - Invalid init class");
                    delete fader;
                    return NULL;
                }
            }
            break;
        }
        case FADER_TYPE_FLAT: {
            if (pInit != NULL && pInit->m_kind != FADER_INIT_FLAT) {
                Trace(
                    "CFaderMgr::Add (..., pInit ) - pInit does not point to the correct derived "
                    "class"
                );
                return NULL;
            }
            CFaderFlat* f = new CFaderFlat;
            fader = f;
            f->SetDefaultSurfaces(m_defaultTarget, m_defaultSource);
            f->SetDeviceManager(m_deviceManager);
            if (pInit == NULL) {
                CFaderFlatInit init;
                if (!f->Init(&init)) {
                    Trace("CFaderMgr::Add (...) - Invalid init class");
                    delete fader;
                    return NULL;
                }
            } else {
                if (!f->Init(pInit)) {
                    Trace("CFaderMgr::Add (...) - Invalid init class");
                    delete fader;
                    return NULL;
                }
            }
            break;
        }
        case FADER_TYPE_MESH: {
            if (pInit != NULL && pInit->m_kind != FADER_INIT_MESH) {
                Trace(
                    "CFaderMgr::Add (..., pInit ) - pInit does not point to the correct derived "
                    "class"
                );
                return NULL;
            }
            CFaderMesh* f = new CFaderMesh;
            fader = f;
            f->SetDefaultSurfaces(m_defaultTarget, m_defaultSource);
            f->SetDeviceManager(m_deviceManager);
            if (pInit == NULL) {
                CFaderMeshInit init;
                if (!f->Init(&init)) {
                    Trace("CFaderMgr::Add (...) - Invalid init class");
                    delete fader;
                    return NULL;
                }
            } else {
                if (!f->Init(pInit)) {
                    Trace("CFaderMgr::Add (...) - Invalid init class");
                    delete fader;
                    return NULL;
                }
            }
            break;
        }
        default:
            Trace("CFaderMgr::Add (...) - nFaderType is invalid");
            break;
    }

    if (fader != NULL) {
        m_faders.Add(fader);
    }
    return fader;
}

RVA_COMPGEN(0x0017e160, 0x8, ??1CFaderShapeInit@@QAE@XZ)

RVA(0x0017e170, 0x5b)
void CFaderMgr::Remove(CFader* pFader) {
    for (i32 i = 0; i <= m_faders.GetUpperBound(); i++) {
        if (m_faders[i] == pFader) {
            m_faders.RemoveAt(i);
            delete pFader;
            return;
        }
    }
}

RVA(0x0017e1d0, 0x4d)
void CFaderMgr::DeleteAll() {
    for (i32 i = 0; i <= m_faders.GetUpperBound(); i++) {
        delete m_faders[i];
    }
    m_faders.RemoveAll();
}

// @identity-TODO: our name, for its place in front of Trace. Nothing calls it or reads the
// member; a library object has no jump that could test a name.
// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0017e220, 0xa)
void CFaderMgr::SetTraceEnabled(b32 enabled) {
    m_traceEnabled = enabled;
}

RVA(0x0017e230, 0xc)
void CFaderMgr::Trace(CString s) {}

RVA_COMPGEN(0x0017e240, 0x51, ??1?$CArray@PAVCFader@@PAV1@@@UAE@XZ)
RVA_COMPGEN(0x0017e2a0, 0x188, ?Serialize@?$CArray@PAVCFader@@PAV1@@@UAEXAAVCArchive@@@Z)
RVA_COMPGEN(0x0017e430, 0x1e, ??_G?$CArray@PAVCFader@@PAV1@@@UAEPAXI@Z)
