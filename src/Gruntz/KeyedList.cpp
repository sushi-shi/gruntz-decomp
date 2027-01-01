#include <Gruntz/StdAfx.h>

#include <rva.h>

#include <Gruntz/ConMgr.h>

#include <stddef.h>

RVA(0x000379a0, 0x3d)
void CConMgr::Term() {
    POSITION pos = m_list.GetHeadPosition();
    while (pos != NULL) {
        CConInfo* node = static_cast<CConInfo*>(m_list.GetNext(pos));
        delete node;
    }
    m_list.RemoveAll();
    m_connectionType = NETCONN_NONE;
}

RVA(0x00037a70, 0x9a)
CConInfo* CConMgr::AddCon(const char* name, unsigned long cmdDelay, unsigned long resendDelay) {
    CConInfo* node = new CConInfo;
    node->m_name = name;
    node->m_cmdDelay = cmdDelay;
    node->m_resendDelay = resendDelay;
    m_list.AddTail(node);
    return node;
}
