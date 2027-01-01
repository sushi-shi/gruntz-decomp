#ifndef GRUNTZ_COORDPOOL_H
#define GRUNTZ_COORDPOOL_H

#include <Gruntz/CoordNode.h>
#include <Utils/FreeNodePool.h>

typedef FreeNodePool<CPoint>::Node CoordPoolNode;
extern FreeNodePool<CPoint> g_coordPool;

// Return payloads to the pool; the caller still owns the list nodes.
inline void RecycleCoordList(CPtrList& list) {
    POSITION node = list.GetHeadPosition();
    while (node != NULL) {
        g_coordPool.Push(static_cast<CPoint*>(list.GetNext(node)));
    }
}

#endif // GRUNTZ_COORDPOOL_H
