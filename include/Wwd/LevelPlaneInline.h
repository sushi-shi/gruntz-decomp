#ifndef GRUNTZ_WWD_LEVELPLANEINLINE_H
#define GRUNTZ_WWD_LEVELPLANEINLINE_H

#include <rva.h>

#include <SafeDelete.h>
#include <Wwd/LevelPlane.h>
#include <Wwd/WwdSpatialMgr.h>

RVA(0x00163af0, 0xcd)
inline CLevelPlane::~CLevelPlane() {
    if (m_spatialMgr != NULL) {
        m_spatialMgr->Clear();
    }
    if (m_spatialMgr != NULL) {
        delete m_spatialMgr;
    }
    SAFE_DELETE_ARRAY(m_tileHandles);
    SAFE_DELETE_ARRAY(m_tileRowOffsets);
}

#endif // GRUNTZ_WWD_LEVELPLANEINLINE_H
