#include <StdAfx.h>

#include <rva.h>

#include <ZTools/ztools.h>

#include <string.h>

RVA(0x0016db90, 0x206)
void* zPTree::add(const char* s, void* d) {
    int newbranch;
    int dp;
    zPTreeNode* t;

    if (preview == false) {
        handle("No prior lookup", EINVAL);
        return NULL;
    }
    preview = false;
    sbits -= 7;
    if (s == NULL || d == NULL) {
        handle(_nullparg, EINVAL);
        return NULL;
    }

    newbranch = q != NULL ? diffpos(s, q->symbol) : sbits - 1;
    t = new zPTreeNode;
    if (t == NULL) {
        handle(_nomem, ENOMEM);
        return NULL;
    }
    t->index = newbranch;
    t->body = d;
    t->symbol = new char[(sbits >> 3) + 1];
    if (t->symbol == NULL) {
        handle(_nomem, ENOMEM);
        return NULL;
    }
    strcpy(t->symbol, s);

    dp = bit(s, newbranch);
    t->ptr(dp) = t;

    if (p != NULL) {
        if (newbranch >= p->index) {
            p->ptr(bit(s, p->index)) = t;
        } else {
            q = root;
            p = NULL;
            int b;
            while (q->index <= newbranch) {
                p = q;
                b = bit(s, q->index);
                q = q->ptr(b);
            }
            if (p == NULL) {
                root = t;
            } else {
                p->ptr(b) = t;
            }
        }
    } else {
        root = t;
    }

    t->ptr(!dp) = q;
    incc();
    return d;
}
