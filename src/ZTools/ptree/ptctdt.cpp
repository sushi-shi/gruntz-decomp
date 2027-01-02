#include <StdAfx.h>

#include <rva.h>

#include <ZTools/ztools.h>

RVA_DYNINIT(0x0016dfd0, 0x5, zPTree::ceh)
RVA_DYNINIT(0x0016dfe0, 0x10, zPTree::ceh)
DATA(0x002bf480)
zErrHandler zPTree::ceh("zSymTab: ");

RVA(0x0016dff0, 0x73)
zPTree::zPTree(dtorf_t d, cleanup_behaviour cb)

    : zErrHandling(&zPTree::ceh), zPtrColl(cb, d), root(NULL), preview(false) {}

RVA(0x0016e070, 0x7b)
void zPTree::cleanup(zPTreeNode* p) {
    if (!p) {
        p = root;
        if (!p) {
            return;
        }
    }
    if (p->left && p->left->index > p->index) {
        cleanup(p->left);
    }
    if (p->right && p->right->index > p->index) {
        cleanup(p->right);
    }
    delete[] p->symbol;
    if (purge()) {
        destroy(p->body);
        delete static_cast<char*>(p->body);
    }
    delete p;
}
