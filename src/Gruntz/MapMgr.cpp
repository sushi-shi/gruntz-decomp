#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/MapMgr.h>

#include <Globals.h>
#include <Gruntz/Brickz.h>
#include <Gruntz/CoordPool.h>
#include <Gruntz/LogicTypeId.h>
#include <Gruntz/MapCellInline.h>
#include <Gruntz/MapClipInline.h>
#include <Gruntz/SerialArchive.h>
#include <Io/FileMem.h>
#include <RectMacros.h>

#include <stdlib.h>
#include <string.h>

GZ_ENUM_CONST_BEGIN(PathCost)
    PATH_COST_STRAIGHT = 2,
    PATH_COST_DIAGONAL = 3
GZ_ENUM_CONST_END(PathCost)

GZ_ENUM_CONST_BEGIN(PathNodeCount)
    PATH_NODES_PER_CELL = 5
GZ_ENUM_CONST_END(PathNodeCount)

RVA(0x0009e700, 0xd)
CPathList::CPathList() {
    m_storage = NULL;
    m_freeList = NULL;
    m_count = 0;
}

RVA(0x0009e720, 0x5)
CPathList::~CPathList() {
    Term();
}

// @early-stop
RVA(0x0009e740, 0x76)
b32 CPathList::Init(unsigned long count) {
    m_storage = new BrickzNode[count];
    if (m_storage == NULL) {
        return false;
    }

    m_freeList = m_storage;
    BrickzNode* node = m_storage;
    m_count = count;
    node->m_openPrev = NULL;

    u32 i = 0;
    if (i < m_count) {
        BrickzNode* next = node + 1;
        do {
            if (node == m_freeList) {
                node->m_openPrev = NULL;
            } else {
                node->m_openPrev = node - 1;
            }
            node->m_openNext = next;
            ++node;
            ++next;
            ++i;
        } while (i < m_count);
    }
    m_freeList[m_count - 1].m_openNext = NULL;
    return true;
}

RVA(0x0009e7e0, 0x29)
void CPathList::Term() {
    if (m_storage) {
        delete[] m_storage;
    }
    m_storage = NULL;
    m_freeList = NULL;
    m_count = 0;
}

RVA(0x0009e820, 0xd)
CClosedList::CClosedList() {
    m_storage = NULL;
    m_freeList = NULL;
    m_count = 0;
}

RVA(0x0009e840, 0x5)
CClosedList::~CClosedList() {
    Term();
}

// @early-stop
RVA(0x0009e860, 0x7a)
b32 CClosedList::Init(unsigned long count) {
    m_storage = new BrickzCellNode[count];
    if (m_storage == NULL) {
        return false;
    }

    m_freeList = m_storage;
    BrickzCellNode* node = m_storage;
    m_count = count;
    node->m_cellPrev = NULL;

    u32 i = 0;
    if (i < m_count) {
        BrickzCellNode* next = node + 1;
        do {
            if (node == m_freeList) {
                node->m_cellPrev = NULL;
            } else {
                node->m_cellPrev = node - 1;
            }
            node->m_searchNode = NULL;
            node->m_cellNext = next;
            ++node;
            ++next;
            ++i;
        } while (i < m_count);
    }
    m_freeList[m_count - 1].m_cellNext = NULL;
    return true;
}

RVA(0x0009e900, 0x28)
void CClosedList::Term() {
    if (m_storage) {
        delete[] m_storage;
    }
    m_storage = NULL;
    m_freeList = NULL;
    m_count = 0;
}

RVA(0x0009e940, 0x73)
CMapMgr::CMapMgr() {
    m_cellPool = NULL;
    m_rows = NULL;
    m_width = 0;
    m_height = 0;
    m_openList = NULL;
    m_unused = 0;
    m_edgeMask = 0;
    m_diagonalMask = 0;
    m_blockedMask = -1;
    m_dirty = true;
}

RVA(0x0009e9e0, 0x5d)
CMapMgr::~CMapMgr() {
    Term();
}

// @early-stop
RVA(0x0009ea60, 0x168)
b32 CMapMgr::AllocGrid(unsigned long width, unsigned long height, void (*callback)()) {
    i32 count = height * width;
    m_width = width;
    m_height = height;
    m_cellCount = count;
    m_cellPool = new BrickzCell[count];
    if (m_cellPool == NULL) {
        return false;
    }
    m_rows = new BrickzCell*[height];
    if (m_rows == NULL) {
        return false;
    }
    memset(m_cellPool, 0, count * sizeof(BrickzCell));
    for (u32 i = 0; i < height; i++) {
        m_rows[i] = &m_cellPool[i * width];
    }
    if (!m_pathList.Init(count * PATH_NODES_PER_CELL)) {
        return false;
    }
    if (!m_closedList.Init(count * PATH_NODES_PER_CELL)) {
        return false;
    }
    m_doneCallback = callback;

    Clip(NULL);
    return true;
}

RVA(0x0009ec30, 0x4b)
void CMapMgr::Term() {
    if (m_cellPool) {
        delete[] m_cellPool;
    }
    if (m_rows) {
        delete[] m_rows;
    }

    m_pathList.Term();
    m_closedList.Term();

    m_cellPool = NULL;
    m_rows = NULL;
    m_width = 0;
    m_height = 0;
    m_openList = NULL;
    m_unused = 0;
}

RVA(0x0009eca0, 0x2bd)
b32 CMapMgr::FindPath(
    i32 startX,
    i32 startY,
    i32 goalX,
    i32 goalY,
    CPtrList* outPath,
    i32 blockedMask,
    i32 diagonalMask,
    i32 passableMask
) {
    if (!InSearchBounds(startX, startY)) {
        return false;
    }
    if (!InSearchBounds(goalX, goalY)) {
        return false;
    }
    m_passableMask = passableMask;
    m_diagonalMask = diagonalMask;
    m_blockedMask = blockedMask;
    i32 goalFlags = m_rows[goalY][goalX].m_flags;
    if ((blockedMask & goalFlags) != 0 && (passableMask & goalFlags) == 0) {
        return false;
    }

    for (u32 i = 0; i < m_cellCount; i++) {
        m_cellPool[i].m_count = 0;
    }
    if (startX == goalX && startY == goalY) {
        return true;
    }
    m_goal.m_x = goalX;
    m_start.m_x = startX;
    m_goal.m_y = goalY;
    m_start.m_y = startY;

    BrickzNode* seed = m_pathList.Pop();
    if (seed == NULL) {
        return false;
    }
    seed->m_col = startX;
    seed->m_row = startY;
    seed->m_gCost = 0;
    i32 h = (abs(m_goal.m_x - startX) + abs(m_goal.m_y - startY)) * PATH_COST_STRAIGHT;
    seed->m_hCost = h;
    seed->m_fCost = h;
    seed->m_openNext = NULL;
    seed->m_openPrev = NULL;
    seed->m_parent = NULL;
    PushOpen(seed);
    m_rows[startY][startX].m_count++;
    while (m_openList != NULL) {
        BrickzNode* node = PopOpen();
        BrickzCell* cell = &m_rows[node->m_row][node->m_col];
        cell->m_count--;
        if (node->m_col == m_goal.m_x && node->m_row == m_goal.m_y) {
            BrickzNode* p = node;
            while (p != NULL) {
                Coord position;
                Coord* slot = g_coordPool.PopCopy(*position.Set(p->m_col, p->m_row));

                outPath->AddHead(slot);
                p = p->m_parent;
            }
            if (m_doneCallback != NULL) {
                m_doneCallback();
            }
            m_pathList.Push(node);
            DeleteOpen();
            DeleteClosed();
            return true;
        }
        ExpandNeighbor(node, 0, 1, PATH_COST_STRAIGHT, false);
        ExpandNeighbor(node, 1, 0, PATH_COST_STRAIGHT, false);
        ExpandNeighbor(node, 0, -1, PATH_COST_STRAIGHT, false);
        ExpandNeighbor(node, -1, 0, PATH_COST_STRAIGHT, false);
        ExpandNeighbor(node, 1, 1, PATH_COST_DIAGONAL, true);
        ExpandNeighbor(node, 1, -1, PATH_COST_DIAGONAL, true);
        ExpandNeighbor(node, -1, -1, PATH_COST_DIAGONAL, true);
        ExpandNeighbor(node, -1, 1, PATH_COST_DIAGONAL, true);
        AddToClosed(node);
    }
    DeleteOpen();
    DeleteClosed();
    if (m_doneCallback != NULL) {
        m_doneCallback();
    }
    return false;
}

RVA(0x0009f010, 0x2a1)
b32 CMapMgr::ExpandNeighbor(BrickzNode* node, i32 dx, i32 dy, i32 cost, b32 diagonal) {
    i32 gCost = node->m_gCost + cost;
    BrickzNode* open = NULL;
    BrickzNode* closed = NULL;
    i32 col = node->m_col + dx;
    i32 row = node->m_row + dy;
    if (!InSearchBounds(col, row)) {
        return true;
    }
    BrickzCell* neighbor = &m_rows[row][col];
    BrickzCell* cell = &m_rows[node->m_row][node->m_col];
    i32 flags = neighbor->m_flags;
    if ((m_edgeMask & flags) != 0) {
        return true;
    }
    if ((m_blockedMask & flags) != 0 && (m_passableMask & flags) == 0) {
        return true;
    }
    if (diagonal && m_diagonalMask != 0) {
        if (dx > 0 && dy > 0) {
            BrickzCell* verticalNeighbor = cell + m_width;
            BrickzCell* horizontalNeighbor = cell + 1;
            if ((m_diagonalMask & horizontalNeighbor->m_flags) != 0
                || (m_diagonalMask & verticalNeighbor->m_flags) != 0) {
                return true;
            }
        } else if (dx < 0 && dy > 0) {
            BrickzCell* verticalNeighbor = cell + m_width;
            BrickzCell* horizontalNeighbor = cell - 1;
            if ((m_diagonalMask & horizontalNeighbor->m_flags) != 0
                || (m_diagonalMask & verticalNeighbor->m_flags) != 0) {
                return true;
            }
        } else if (dx > 0 && dy < 0) {
            BrickzCell* verticalNeighbor = cell - m_width;
            BrickzCell* horizontalNeighbor = cell + 1;
            if ((m_diagonalMask & horizontalNeighbor->m_flags) != 0
                || (m_diagonalMask & verticalNeighbor->m_flags) != 0) {
                return true;
            }
        } else if (dx < 0 && dy < 0) {
            BrickzCell* verticalNeighbor = cell - m_width;
            BrickzCell* horizontalNeighbor = cell - 1;
            if ((m_diagonalMask & horizontalNeighbor->m_flags) != 0
                || (m_diagonalMask & verticalNeighbor->m_flags) != 0) {
                return true;
            }
        }
    }
    if (neighbor->m_head != NULL) {
        closed = neighbor->m_head->m_searchNode;
    }
    if (closed != NULL && gCost >= closed->m_gCost) {
        return true;
    }
    if (neighbor->m_count != 0) {
        open = GetOpenNode(col, row);
    }
    if (open != NULL && gCost >= open->m_gCost) {
        return true;
    }
    if (open != NULL && gCost < open->m_gCost) {
        if (closed != NULL) {
            RemoveFromClosed(closed, true);
        }
        RemoveFromOpen(open);
        open->m_fCost = gCost + open->m_hCost;
        open->m_parent = node;
        open->m_gCost = gCost;
        PushOpen(open);
        return true;
    }
    if (closed != NULL && gCost < closed->m_gCost) {
        RemoveFromClosed(closed, false);
        closed->m_parent = node;
        closed->m_gCost = gCost;
        closed->m_fCost = closed->m_hCost + gCost;
        PushOpen(closed);
        neighbor->m_count++;
        return true;
    }
    if (closed != NULL) {
        RemoveFromClosed(closed, true);
    }
    if (open != NULL) {
        return true;
    }
    BrickzNode* added = m_pathList.Pop();
    if (added == NULL) {
        return false;
    }
    added->m_col = col;
    added->m_row = row;
    added->m_gCost = gCost;
    i32 hCost = (abs(m_goal.m_x - col) + abs(m_goal.m_y - row)) * PATH_COST_STRAIGHT;
    added->m_parent = node;
    added->m_hCost = hCost;
    added->m_fCost = hCost + gCost;
    added->m_openNext = NULL;
    added->m_openPrev = NULL;
    added->m_cellLink = NULL;
    PushOpen(added);
    neighbor->m_count++;
    return true;
}

RVA(0x0009f370, 0x8a)
b32 CMapMgr::PushOpen(BrickzNode* node) {
    BrickzNode* cur = m_openList;
    node->m_openPrev = NULL;
    node->m_openNext = NULL;
    if (cur == NULL) {
        m_openList = node;
        return true;
    }
    i32 key = node->m_fCost;
    while (cur != NULL) {
        if (key < cur->m_fCost) {
            if (cur->m_openPrev != NULL) {
                node->m_openPrev = cur->m_openPrev;
                node->m_openNext = cur;
                cur->m_openPrev->m_openNext = node;
                cur->m_openPrev = node;
            } else {
                m_openList = node;
                node->m_openNext = cur;
                cur->m_openPrev = node;
            }
            return true;
        }
        if (cur->m_openNext == NULL) {
            cur->m_openNext = node;
            node->m_openPrev = cur;
            return true;
        }
        cur = cur->m_openNext;
    }
    return true;
}

RVA(0x0009f430, 0x2a)
BrickzNode* CMapMgr::PopOpen() {
    BrickzNode* head = m_openList;
    if (head != NULL) {
        BrickzNode* next = head->m_openNext;
        if (next != NULL) {
            m_openList = next;
            next->m_openPrev = NULL;
        } else {
            m_openList = NULL;
        }
        head->m_openNext = NULL;
        head->m_openPrev = NULL;
    }
    return head;
}

RVA(0x0009f470, 0x62)
void CMapMgr::AddToClosed(BrickzNode* node) {
    BrickzCellNode** head = &m_rows[node->m_row][node->m_col].m_head;
    BrickzCellNode* slot = m_closedList.Pop();
    BrickzCellNode* old = *head;
    if (old == NULL) {
        *head = slot;
        slot->m_cellPrev = NULL;
        slot->m_cellNext = NULL;
        slot->m_searchNode = node;
    } else {
        slot->m_cellPrev = old;
        slot->m_cellNext = (*head)->m_cellNext;
        *head = slot;
    }
    node->m_cellLink = slot;
}

RVA(0x0009f500, 0x24)
BrickzNode* CMapMgr::GetOpenNode(i32 col, i32 row) {
    BrickzNode* p = m_openList;
    if (p == NULL) {
        return NULL;
    }
    do {
        if (p->m_col == col && p->m_row == row) {
            return p;
        }
        p = p->m_openNext;
    } while (p != NULL);
    return NULL;
}

// @dead-code
// Zero-ref: retail has no caller or address-taking reference.
RVA(0x0009f540, 0x40)
BrickzNode* CMapMgr::GetClosedNode(i32 col, i32 row) {
    BrickzCellNode* n = m_rows[row][col].m_head;
    while (n != NULL) {
        BrickzNode* child = n->m_searchNode;
        if (child->m_col == col && child->m_row == row) {
            return n->m_searchNode;
        }
        n = n->m_cellNext;
    }
    return NULL;
}

RVA(0x0009f590, 0x2f)
void CMapMgr::DeleteOpen() {
    BrickzNode* p = m_openList;
    if (p != NULL) {
        do {
            BrickzNode* cur = p;
            p = cur->m_openNext;
            m_pathList.Push(cur);
        } while (p != NULL);
    }
    m_openList = NULL;
}

RVA(0x0009f5d0, 0x81)
void CMapMgr::DeleteClosed() {
    BrickzCell* cell = m_cellPool;
    for (u32 i = 0; i < m_width * m_height; i++) {
        BrickzCellNode* node = cell->m_head;
        while (node != NULL) {
            BrickzCellNode* cur = node;
            BrickzCellNode** link = &cur->m_cellNext;
            node = *link;
            BrickzNode* child = cur->m_searchNode;
            m_pathList.Push(child);
            m_closedList.Push(cur);
        }
        cell->m_head = NULL;
        cell++;
    }
}

RVA(0x0009f690, 0x5d)
void CMapMgr::RemoveFromOpen(BrickzNode* node) {
    if (node->m_openPrev != NULL && node->m_openNext != NULL) {
        node->m_openPrev->m_openNext = node->m_openNext;
        node->m_openNext->m_openPrev = node->m_openPrev;
    } else if (node->m_openPrev == NULL && node->m_openNext == NULL) {
        m_openList = NULL;
    } else if (node->m_openPrev == NULL && node->m_openNext != NULL) {
        BrickzNode* next = node->m_openNext;
        m_openList = next;
        next->m_openPrev = NULL;
    }
    if (node->m_openPrev != NULL && node->m_openNext == NULL) {
        node->m_openPrev->m_openNext = NULL;
    }
    node->m_openPrev = NULL;
    node->m_openNext = NULL;
}

RVA(0x0009f710, 0xa7)
void CMapMgr::RemoveFromClosed(BrickzNode* node, b32 recycleNode) {
    BrickzCellNode** head = &m_rows[node->m_row][node->m_col].m_head;
    BrickzCellNode* slot = node->m_cellLink;
    if (slot->m_cellPrev == NULL && slot->m_cellNext == NULL) {
        *head = NULL;
    } else if (slot->m_cellPrev != NULL && slot->m_cellNext != NULL) {
        slot->m_cellPrev->m_cellNext = slot->m_cellNext;
        slot->m_cellNext->m_cellPrev = slot->m_cellPrev;
    } else if (slot->m_cellPrev == NULL) {
        BrickzCellNode* next = slot->m_cellNext;
        if (next != NULL) {
            *head = next;
            next->m_cellPrev = NULL;
        }
    }
    if (slot->m_cellPrev != NULL && slot->m_cellNext == NULL) {
        slot->m_cellPrev->m_cellNext = NULL;
    }
    node->m_openPrev = NULL;
    node->m_openNext = NULL;
    node->m_cellLink = NULL;
    m_closedList.Push(slot);
    if (recycleNode) {
        m_pathList.Push(node);
    }
}

RVA(0x0009f7f0, 0x3b)
b32 CMapMgr::Archive(CArchiver* ar, i32 mode, u32 typeId, long payload) {
    if (ar == NULL) {
        return false;
    }
    switch (mode) {
        case SERIAL_SAVE:
            if (!Save(ar)) {
                return false;
            }
            break;
        case SERIAL_LOAD:
            if (!Load(ar)) {
                return false;
            }
            break;
    }
    return true;
}

RVA(0x0009f840, 0x110)
b32 CMapMgr::Save(CArchiver* ar) {
    if (ar == NULL) {
        return false;
    }
    ar->Write(&m_width, sizeof(m_width));
    ar->Write(&m_height, sizeof(m_height));
    ar->Write(&m_cellCount, sizeof(m_cellCount));
    ar->Write(&m_start, sizeof(m_start));
    ar->Write(&m_goal, sizeof(m_goal));
    ar->Write(&m_blockedMask, sizeof(m_blockedMask));
    ar->Write(&m_passableMask, sizeof(m_passableMask));
    ar->Write(&m_diagonalMask, sizeof(m_diagonalMask));
    ar->Write(&m_dirty, sizeof(m_dirty));
    ar->Write(&m_bounds.left, sizeof(m_bounds));
    ar->Write(&m_gridW, sizeof(m_gridW));
    ar->Write(&m_gridH, sizeof(m_gridH));
    for (u32 i = 0; i < m_width; i++) {
        for (u32 j = 0; j < m_height; j++) {
            ar->Write(&m_cellPool[j * m_width + i], sizeof(m_cellPool[j * m_width + i]));
        }
    }
    return true;
}

RVA(0x0009f9a0, 0x12e)
b32 CMapMgr::Load(CArchiver* ar) {
    if (ar == NULL) {
        return false;
    }
    ar->Read(&m_width, sizeof(m_width));
    ar->Read(&m_height, sizeof(m_height));
    ar->Read(&m_cellCount, sizeof(m_cellCount));
    ar->Read(&m_start, sizeof(m_start));
    ar->Read(&m_goal, sizeof(m_goal));
    ar->Read(&m_blockedMask, sizeof(m_blockedMask));
    ar->Read(&m_passableMask, sizeof(m_passableMask));
    ar->Read(&m_diagonalMask, sizeof(m_diagonalMask));
    ar->Read(&m_dirty, sizeof(m_dirty));
    ar->Read(&m_bounds.left, sizeof(m_bounds));
    ar->Read(&m_gridW, sizeof(m_gridW));
    ar->Read(&m_gridH, sizeof(m_gridH));
    for (u32 i = 0; i < m_width; i++) {
        for (u32 j = 0; j < m_height; j++) {
            ar->Read(&m_cellPool[j * m_width + i], sizeof(m_cellPool[j * m_width + i]));
            m_cellPool[j * m_width + i].m_head = NULL;
        }
    }
    return true;
}
