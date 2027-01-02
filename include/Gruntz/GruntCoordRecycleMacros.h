#ifndef GRUNTZ_GRUNTCOORDRECYCLEMACROS_H
#define GRUNTZ_GRUNTCOORDRECYCLEMACROS_H

// A macro: as an inline function its nested calls stay calls in RouteUnitTo
// and RepathAroundBlockedTiles, where retail expands them.
#define RECYCLE_HEAD_COORD(list)                                                                   \
    {                                                                                              \
        CPoint* head = static_cast<CPoint*>((list).RemoveHead());                                  \
        if (head != NULL) {                                                                        \
            g_coordPool.Push(head);                                                                \
        }                                                                                          \
    }

#endif // GRUNTZ_GRUNTCOORDRECYCLEMACROS_H
