#ifndef GRUNTZ_GRUNTCOORDRECYCLEMACROS_H
#define GRUNTZ_GRUNTCOORDRECYCLEMACROS_H

// These macros preserve nested call boundaries in Update, UpdateUnits
// and ApplyPickup.
#define DELETE_GRUNT_PATH_LIST(grunt)                                                              \
    {                                                                                              \
        POSITION node = (grunt)->CoordHead();                                                      \
        while (node != NULL) {                                                                     \
            POSITION current = node;                                                               \
            (grunt)->GetNextCoord(node);                                                           \
            if ((grunt)->GetCoordAt(current) != NULL) {                                            \
                g_coordPool.Push((grunt)->GetCoordAt(current));                                    \
            }                                                                                      \
        }                                                                                          \
        (grunt)->m_coordList.RemoveAll();                                                          \
    }

#define RECYCLE_HEAD_COORD(list)                                                                   \
    {                                                                                              \
        CPoint* head = static_cast<CPoint*>((list).RemoveHead());                                  \
        if (head != NULL) {                                                                        \
            g_coordPool.Push(head);                                                                \
        }                                                                                          \
    }

#endif // GRUNTZ_GRUNTCOORDRECYCLEMACROS_H
