#include <StdAfx.h>

#include <rva.h>

#include <ZTools/PTree.h>

RVA_DYNINIT(0x0016dfd0, 0x5, zPTree::ceh)
RVA_DYNINIT(0x0016dfe0, 0x10, zPTree::ceh)
DATA(0x002bf480)
zErrHandler zPTree::ceh("zSymTab: ");

RVA(0x0016dff0, 0x73)
zPTree::zPTree(dtorf_t d, cleanup_behaviour cb)

    : zErrHandling(&zPTree::ceh), zPtrColl(cb, d), root(NULL), preview(false) {}

RVA(0x0016e070, 0x7b)
void zPTree::cleanup(zPTreeNode* p) {
    zPTreeNode* n = p;
    if (n == NULL) {
        n = root;
        if (n == NULL) {
            return;
        }
    }
    if (n->left != NULL && n->left->index > n->index) {
        cleanup(n->left);
    }
    if (n->right != NULL && n->right->index > n->index) {
        cleanup(n->right);
    }
    delete[] n->symbol;
    if (purge()) {
        destroy(n->body);
        delete static_cast<char*>(n->body);
    }
    delete n;
}
