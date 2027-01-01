#ifndef GRUNTZ_WWD_OBJECTACTIVATIONGRID_H
#define GRUNTZ_WWD_OBJECTACTIVATIONGRID_H

#include <rva.h>

#include <Gruntz/WwdGrid.h>
#include <Ints.h>

struct WwdRegion;

struct CObjectActivationGrid : public CWwdGrid {
    virtual void OnFound(WwdRegion* r) OVERRIDE;
};

#endif // GRUNTZ_WWD_OBJECTACTIVATIONGRID_H
