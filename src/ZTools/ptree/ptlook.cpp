#include <StdAfx.h>

#include <rva.h>

#include <ZTools/ztools.h>

#include <string.h>

RVA(0x0016d190, 0x101)
void* zPTree::lookup(const char* s) {
    if (s == NULL) {
        handle(_nullparg, EINVAL);
        return NULL;
    }
    p = root;
    q = NULL;
    preview = true;
    sbits = static_cast<int>(strlen(s)) * 8 + 7;
    if (p == NULL) {
        return NULL;
    }
    for (;;) {
        int branch = p->index;
        if (branch > sbits) {
            break;
        }
        q = p->ptr(bit(s, branch));
        if (q == NULL) {
            return NULL;
        }
        if (q->index <= branch) {
            if (strcmp(s, q->symbol) == 0) {
                preview = false;
                return q->body;
            }
            return NULL;
        }
        p = q;
    }
    q = p;
    return NULL;
}
