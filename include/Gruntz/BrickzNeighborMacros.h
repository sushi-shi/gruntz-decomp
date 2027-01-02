#ifndef GRUNTZ_GRUNTZ_BRICKZNEIGHBORMACROS_H
#define GRUNTZ_GRUNTZ_BRICKZNEIGHBORMACROS_H

#define DECLARE_CELL_NEIGHBORS(cell, x, y)                                                         \
    MapCell* up = NULL;                                                                            \
    MapCell* down = NULL;                                                                          \
    MapCell* right = NULL;                                                                         \
    MapCell* left = NULL;                                                                          \
    MapCell* ur = NULL;                                                                            \
    MapCell* dr = NULL;                                                                            \
    MapCell* dl = NULL;                                                                            \
    MapCell* ul = NULL;                                                                            \
    if ((y) > 0) {                                                                                 \
        up = (cell) - m_width;                                                                     \
    }                                                                                              \
    if (static_cast<u32>(y) < m_height - 1) {                                                      \
        down = (cell) + m_width;                                                                   \
    }                                                                                              \
    if (static_cast<u32>(x) < m_width - 1) {                                                       \
        right = (cell) + 1;                                                                        \
    }                                                                                              \
    if ((x) > 0) {                                                                                 \
        left = (cell) - 1;                                                                         \
    }                                                                                              \
    if (up && right) {                                                                             \
        ur = up + 1;                                                                               \
    }                                                                                              \
    if (up && left) {                                                                              \
        ul = up - 1;                                                                               \
    }                                                                                              \
    if (down && right) {                                                                           \
        dr = down + 1;                                                                             \
    }                                                                                              \
    if (down && left) {                                                                            \
        dl = down - 1;                                                                             \
    }

#define CELL_NEIGHBORS_OPEN(first, second)                                                         \
    ((first) && (second) && !((first)->m_flags & BLOCKED_MASK_TERRAIN)                             \
     && !((second)->m_flags & BLOCKED_MASK_TERRAIN))

#endif // GRUNTZ_GRUNTZ_BRICKZNEIGHBORMACROS_H
