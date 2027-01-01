#ifndef GRUNTZ_DDRAWMGR_LEVELPLANEINLINE_H
#define GRUNTZ_DDRAWMGR_LEVELPLANEINLINE_H

#include <rva.h>

#include <DDrawMgr/DDrawWorkerHost.h>
#include <SafeDelete.h>
#include <Wwd/WwdSpatialMgr.h>

RVA(0x00163af0, 0xcd)
inline CLevelPlane::~CLevelPlane() {
    if (m_spatialMgr != NULL) {
        m_spatialMgr->PruneCount();
    }
    if (m_spatialMgr != NULL) {
        delete m_spatialMgr;
    }
    SAFE_DELETE_ARRAY(m_tileHandles);
    SAFE_DELETE_ARRAY(m_tileRowOffsets);
}

#endif // GRUNTZ_DDRAWMGR_LEVELPLANEINLINE_H
