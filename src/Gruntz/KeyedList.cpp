#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/LatencyList.h>

#include <stddef.h>

RVA(0x000379a0, 0x3d)
void CLatencyList::Clear() {
    POSITION pos = m_list.GetHeadPosition();
    while (pos != NULL) {
        CLatencyNode* node = static_cast<CLatencyNode*>(m_list.GetNext(pos));
        delete node;
    }
    m_list.RemoveAll();
    m_connectionType = NETCONN_NONE;
}

RVA(0x00037a70, 0x9a)
CLatencyNode* CLatencyList::AddNode(const char* name, i32 cmdDelay, i32 resendDelay) {
    CLatencyNode* node = new CLatencyNode;
    node->m_name = name;
    node->m_cmdDelay = cmdDelay;
    node->m_resendDelay = resendDelay;
    m_list.AddTail(node);
    return node;
}
