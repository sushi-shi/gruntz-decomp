#include <StdAfx.h>

#include <rva.h>

#include <ZTools/ztools.h>

RVA(0x00193340, 0x61)
void zPTree::_trav(stvf_t f, void* supplementary, zPTreeNode* p) {
    if (!p) {
        p = root;
    }
    if (!p) {
        return;
    }
    f(p->symbol, p->body, supplementary);
    if (p->left && p->left->index > p->index) {
        _trav(f, supplementary, p->left);
    }
    if (p->right && p->right->index > p->index) {
        _trav(f, supplementary, p->right);
    }
}
