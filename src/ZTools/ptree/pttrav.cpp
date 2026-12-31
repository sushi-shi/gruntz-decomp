#include <StdAfx.h>

#include <rva.h>

#include <ZTools/PTree.h>

RVA(0x00193340, 0x61)
void zPTree::_trav(stvf_t f, void* supplementary, zPTreeNode* p) {
    while (true) {
        if (p == NULL) {
            p = root;
            if (p == NULL) {
                return;
            }
        }
        f(p->symbol, p->body, supplementary);
        zPTreeNode* l = p->left;
        if (l != NULL && l->index > p->index) {
            _trav(f, supplementary, l);
        }
        zPTreeNode* r = p->right;
        if (r == NULL || r->index <= p->index) {
            return;
        }
        p = r;
    }
}
