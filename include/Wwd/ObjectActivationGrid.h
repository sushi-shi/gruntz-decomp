#ifndef GRUNTZ_WWD_OBJECTACTIVATIONGRID_H
#define GRUNTZ_WWD_OBJECTACTIVATIONGRID_H

#include <rva.h>

#include <Ints.h>
#include <Wap/WwdGrid.h>

struct WwdRegion;

struct CObjectActivationGrid : public CWwdGrid {
    virtual void OnFound(WwdRegion* r) OVERRIDE;
};

#endif // GRUNTZ_WWD_OBJECTACTIVATIONGRID_H
