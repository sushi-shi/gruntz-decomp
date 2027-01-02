#include <StdAfx.h>

#include <rva.h>

#include <ZTools/ztools.h>

#include <string.h>

RVA(0x001933b0, 0x28f)
void* zPTree::insert(const char* s, void* d) {
    int* bp;
    int newbranch;
    int stack[32];
    int dp;
    int branch;
    zPTreeNode* t;

    preview = false;
    if (s == NULL || d == NULL) {
        handle(_nullparg, EINVAL);
        return NULL;
    }

    sbits = static_cast<int>((strlen(s) * 8));
    p = root;
    q = NULL;
    bp = stack;

    while (p != NULL) {
        if (p->index > sbits + 7) {
            q = p;
            break;
        }
        branch = bit(s, p->index);
        // Retail bug: stack holds 32 branches and the depth is not tested, so a tree of many
        // similar names runs over it. add works the branches out again.
        *bp++ = branch;
        q = p->ptr(branch);
        if (q == NULL) {
            break;
        }
        if (q->index <= p->index) {
            if (strcmp(s, q->symbol) == 0) {
                return q->body;
            }
            break;
        }
        p = q;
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
            p->ptr(branch) = t;
        } else {
            q = root;
            p = NULL;
            bp = stack;
            while (q->index <= newbranch) {
                p = q;
                branch = *bp++;
                q = q->ptr(branch);
            }
            if (p != NULL) {
                --bp;
                p->ptr(*bp) = t;
            } else {
                root = t;
            }
        }
    } else {
        root = t;
    }

    t->ptr(!dp) = q;
    incc();
    return d;
}
