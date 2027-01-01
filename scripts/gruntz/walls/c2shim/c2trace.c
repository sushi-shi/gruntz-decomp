/* Stand-in mspdb50.dll for a private copy of cl 5.0's c2.exe.

   Every export jumps to the same entry of the real DLL, loaded as
   mspdb50r.dll. When GRUNTZ_C2_TRACE names a log file, DllMain also patches
   logging hooks into the /Ob inline pass (c2.exe has no relocations, so its
   code sits at fixed addresses); each hook re-executes the instructions it
   displaced and resumes, so the traced compile emits the same object.
   Without the variable the DLL only forwards.
   GRUNTZ_C2_COLORS adds global allocation priorities and choices.
   GRUNTZ_C2_STACK also records stack slot membership and offsets.
   GRUNTZ_C2_REGISTERS also records local scratch-register assignments.
   GRUNTZ_C2_ORDER records each function as it enters the list they are
   compiled from: where its body begins in the front end's stream, which
   orders the list, and its flags (bit 0: the stream of the precompiled
   header).
   GRUNTZ_C2_KEYS names one function (`*`: each) and records every comparison
   of operands by their sort keys in it: the operation, the keys, the operands.
   GRUNTZ_C2_TURN records nothing and names a file of lines `copy key key`: in
   the copy-th compile of that function (from 1), two operands with these keys,
   in hex, stand the other way round.

   GRUNTZ_C2_FORCE (tracing only) names a rule file that overrides chosen
   inline decisions at the budget compare, one rule per line:
   root<TAB>owner<TAB>callee<TAB>occurrence<TAB>E|K. Root is a mangled name
   or `*`; owner and callee are substrings of mangled names (`*` matches
   any); occurrence counts the matching budget compares within the root
   from 1 (0: every one). E takes C2's admit path, K its decline path. */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* c2.exe function record fields (FUN_0042491e / FUN_004249cb). */
#define RECORD_NAME 0x18
#define RECORD_HANDLE 0x24
#define RECORD_PLACE 0x56
#define RECORD_CB 0x64
#define RECORD_FLAGS 0x6a

/* FUN_004249cb frame, as esp offsets inside its body. */
#define FRAME_NODE 0x14
#define FRAME_OWNER 0x18
#define FRAME_REMAINING 0x2c
#define FRAME_DEPTH 0x30
#define FRAME_BUDGET 0x48

#define RUNNING_SIZE (*(const long *)0x490e70)

static FILE *g_log;
static const unsigned char *g_root;

#define MAX_RULES 64

struct Rule {
    char root[512];
    char owner[256];
    char callee[256];
    long occurrence;
    char action;
    long seen;
};

static struct Rule g_rules[MAX_RULES];
static int g_ruleCount;
static long g_forceAction;

static unsigned long g_resumeRoot = 0x424933;
static unsigned long g_resumeSite = 0x424ef5;
static unsigned long g_resumeArgsMatch = 0x424f1d;
static unsigned long g_resumeDecline = 0x424a67;
static unsigned long g_resumeBudget = 0x424f3e;
static unsigned long g_admitPath = 0x424f59;
static unsigned long g_resumeAdmit = 0x424f5e;
static unsigned long g_resumeCharge = 0x424f7f;
static unsigned long g_resumeBody = 0x424c10;
static unsigned long g_walk = 0x4249cb;

static const char *recordName(const unsigned char *record)
{
    const char *name = *(const char *const *)(record + RECORD_NAME);
    return IsBadStringPtr(name, 4096) ? "?" : name;
}

static void logSymbol(const unsigned char *record)
{
    fprintf(g_log, "sym %08lx %s\n", (unsigned long)record, recordName(record));
}

static void beginKeys(void);

static void __cdecl logRoot(const unsigned char *const *function)
{
    int i;
    g_root = *function;
    for (i = 0; i < g_ruleCount; i++)
        g_rules[i].seen = 0;
    beginKeys();
    logSymbol(g_root);
    fprintf(g_log, "main %08lx cb=%d handle=%lx flags=%lx\n", (unsigned long)g_root,
            *(const short *)(g_root + RECORD_CB),
            *(const unsigned long *)(g_root + RECORD_HANDLE),
            *(const unsigned long *)(g_root + RECORD_FLAGS));
}

static void __cdecl logSite(const unsigned char *callee, const unsigned char *tuple,
                            const unsigned char *frame)
{
    const unsigned char *owner = **(const unsigned char *const *const *)(frame + FRAME_OWNER);
    const unsigned char *node = *(const unsigned char *const *)(frame + FRAME_NODE);
    logSymbol(callee);
    logSymbol(owner);
    fprintf(g_log, "site root=%08lx owner=%08lx callee=%08lx tuple=%08lx depth=%ld "
            "allow=%d budget=%ld remain=%ld cb=%d running=%ld handle=%lx flags=%lx\n",
            (unsigned long)g_root, (unsigned long)owner, (unsigned long)callee,
            (unsigned long)tuple, *(const long *)(frame + FRAME_DEPTH), node[8],
            *(const long *)(frame + FRAME_BUDGET), *(const long *)(frame + FRAME_REMAINING),
            *(const short *)(callee + RECORD_CB), RUNNING_SIZE,
            *(const unsigned long *)(callee + RECORD_HANDLE),
            *(const unsigned long *)(callee + RECORD_FLAGS));
}

static void __cdecl logArgs(long actual, long formal)
{
    fprintf(g_log, "args actual=%ld formal=%ld\n", actual, formal);
}

static int matches(const char *pattern, const char *name)
{
    return !strcmp(pattern, "*") || strstr(name, pattern) != NULL;
}

/* 0: C2 decides; 1: expand; 2: keep the call. */
static long __cdecl forceDecision(const unsigned char *callee, const unsigned char *frame)
{
    const unsigned char *owner = **(const unsigned char *const *const *)(frame + FRAME_OWNER);
    const char *rootName = recordName(g_root);
    long action = 0;
    int i;
    for (i = 0; i < g_ruleCount; i++) {
        struct Rule *rule = &g_rules[i];
        if ((strcmp(rule->root, "*") && strcmp(rule->root, rootName))
            || !matches(rule->owner, recordName(owner))
            || !matches(rule->callee, recordName(callee)))
            continue;
        rule->seen++;
        if (!action && (!rule->occurrence || rule->seen == rule->occurrence))
            action = rule->action == 'E' ? 1 : 2;
    }
    if (action)
        fprintf(g_log, "force action=%c\n", action == 1 ? 'E' : 'K');
    return action;
}

static int loadRules(const char *path)
{
    FILE *file = fopen(path, "r");
    char line[1400];
    if (!file)
        return 0;
    while (fgets(line, sizeof line, file)) {
        struct Rule *rule = &g_rules[g_ruleCount];
        char *field[5];
        char *cursor = line;
        int n;
        line[strcspn(line, "\r\n")] = 0;
        if (!*line)
            continue;
        for (n = 0; n < 5 && cursor; n++) {
            field[n] = cursor;
            cursor = strchr(cursor, '\t');
            if (cursor)
                *cursor++ = 0;
        }
        if (n != 5 || g_ruleCount == MAX_RULES || strlen(field[0]) >= sizeof rule->root
            || strlen(field[1]) >= sizeof rule->owner || strlen(field[2]) >= sizeof rule->callee
            || (field[4][0] != 'E' && field[4][0] != 'K')) {
            fclose(file);
            return 0;
        }
        strcpy(rule->root, field[0]);
        strcpy(rule->owner, field[1]);
        strcpy(rule->callee, field[2]);
        rule->occurrence = atol(field[3]);
        rule->action = field[4][0];
        g_ruleCount++;
    }
    fclose(file);
    return 1;
}

static void __cdecl logAdmit(void)
{
    fprintf(g_log, "admit running=%ld\n", RUNNING_SIZE);
}

static void __cdecl logCharge(void)
{
    fprintf(g_log, "charge running=%ld\n", RUNNING_SIZE);
}

static void __cdecl logBody(const unsigned char *const *function, long share, long depth)
{
    fprintf(g_log, "body callee=%08lx share=%ld depth=%ld\n",
            (unsigned long)*function, share, depth);
}

static __declspec(naked) void hookRoot(void)
{
    __asm {
        pushad
        pushfd
        push esi
        call logRoot
        add esp, 4
        popfd
        popad
        mov eax, [esi]
        movsx eax, word ptr [eax+0x64]
        jmp dword ptr [g_resumeRoot]
    }
}

static __declspec(naked) void hookSite(void)
{
    __asm {
        pushad
        pushfd
        lea eax, [esp+36]
        push eax
        push edi
        push ebx
        call logSite
        add esp, 12
        popfd
        popad
        mov edx, [ebx+0x3a]
        mov cl, [ebx+0x36]
        jmp dword ptr [g_resumeSite]
    }
}

static __declspec(naked) void hookArgs(void)
{
    __asm {
        pushad
        pushfd
        push edx
        push esi
        call logArgs
        add esp, 8
        popfd
        popad
        cmp esi, edx
        jne mismatch
        jmp dword ptr [g_resumeArgsMatch]
    mismatch:
        jmp dword ptr [g_resumeDecline]
    }
}

static __declspec(naked) void hookAdmit(void)
{
    __asm {
        pushad
        pushfd
        call logAdmit
        popfd
        popad
        mov al, [edi+0x12]
        test al, al
        jmp dword ptr [g_resumeAdmit]
    }
}

/* The budget compare, after the argument-count and depth gates: a rule may
   take the admit or the decline path instead. */
static __declspec(naked) void hookBudget(void)
{
    __asm {
        pushad
        pushfd
        lea eax, [esp+36]
        push eax
        push ebx
        call forceDecision
        add esp, 8
        mov g_forceAction, eax
        popfd
        popad
        mov ax, word ptr [ebx+0x64]
        mov ecx, dword ptr [esp+0x48]
        cmp g_forceAction, 1
        je expand
        cmp g_forceAction, 2
        je keep
        jmp dword ptr [g_resumeBudget]
    expand:
        jmp dword ptr [g_admitPath]
    keep:
        jmp dword ptr [g_resumeDecline]
    }
}

/* The running-size add every charged site passes (the budget charge of a
   cost over 40 precedes it). */
static __declspec(naked) void hookCharge(void)
{
    __asm {
        pushad
        pushfd
        call logCharge
        popfd
        popad
        mov ecx, dword ptr ds:[0x490e70]
        jmp dword ptr [g_resumeCharge]
    }
}

/* Entered in place of `call FUN_004249cb`: ecx is the callee's function,
   edx the nested depth, [esp] the nested budget share. */
static __declspec(naked) void hookBody(void)
{
    __asm {
        pushad
        pushfd
        push edx
        push dword ptr [esp+40]
        push ecx
        call logBody
        add esp, 12
        popfd
        popad
        push dword ptr [g_resumeBody]
        jmp dword ptr [g_walk]
    }
}

/* The VC5 selector observed by HoMM3's od_rotate resets the cursor once per
   allocation pass. EBP still holds the function, as ESI does in hookRoot.
   At selector entry ECX+18h points to the group, EDX to the instruction.
   At binding ECX is the chosen register and EDX the same group. */
static unsigned long g_resumePass = 0x42a918;
static unsigned long g_resumeRequest = 0x435c3c;
static unsigned long g_resumeBind = 0x435f42;

static unsigned long cursor(void)
{
    return **(const unsigned long *const *)0x491120;
}

static void __cdecl logPass(const unsigned char *const *function)
{
    fprintf(g_log, "regs %s\n", recordName(*function));
}

static void __cdecl logRequest(const unsigned long *operand, const unsigned long *ins)
{
    const unsigned long *group = (const unsigned long *)operand[6];
    unsigned long kind = 0;
    long disp = 0;
    if (ins[1] == 1) {
        const unsigned long *src = (const unsigned long *)ins[6];
        kind = src[1];
        if (kind == 0x122)
            disp = (long)src[8];
    }
    fprintf(g_log, "request %08lx %lu %lu %lx %ld %lu\n",
            (unsigned long)group, group[7], ins[1], kind, disp, cursor());
}

static void __cdecl logBind(unsigned long reg, const unsigned long *group)
{
    fprintf(g_log, "bind %08lx %lu %lu\n", (unsigned long)group, reg, cursor());
}

static __declspec(naked) void hookPass(void)
{
    __asm {
        pushad
        pushfd
        push ebp
        call logPass
        add esp, 4
        popfd
        popad
        mov dword ptr ds:[0x491120], 0x491100
        jmp dword ptr [g_resumePass]
    }
}

static __declspec(naked) void hookRequest(void)
{
    __asm {
        pushad
        pushfd
        push edx
        push ecx
        call logRequest
        add esp, 8
        popfd
        popad
        sub esp, 0x14
        push ebx
        push ebp
        jmp dword ptr [g_resumeRequest]
    }
}

static __declspec(naked) void hookBind(void)
{
    __asm {
        pushad
        pushfd
        push edx
        push ecx
        call logBind
        add esp, 8
        popfd
        popad
        push esi
        mov esi, ecx
        mov dword ptr [esi*4+0x491180], edx
        jmp dword ptr [g_resumeBind]
    }
}

/* VC5 builds a stack slot table separately from register allocation.
   The walk at 0x43f9f1 sees the sorted slots before C2 consumes their
   sparse membership sets. ESP+1c holds the function, ESP+40 after saving
   the registers and flags. The return site at 0x42b897 sees the assigned
   offsets before the variable table is released. */
static unsigned long g_resumeStack = 0x43f9fb;
static unsigned long g_resumeHomes = 0x42b89c;

static void listStackSet(const unsigned long *set)
{
    const unsigned long *node;
    unsigned long k;
    if (!set)
        return;
    /* C2's membership check at 0x40181e uses base index, next, bitmap. */
    for (node = (const unsigned long *)*set; node; node = (const unsigned long *)node[1])
        for (k = 0; k < 32; ++k)
            if (node[2] & (1ul << k))
                fprintf(g_log, " %lu", node[0] + k);
}

static void __cdecl logStack(const unsigned char *const *function)
{
    DWORD saved = GetLastError();
    const unsigned long *slot = *(const unsigned long *const *)0x4910b8;
    unsigned long count = *(const unsigned long *)0x4910c0;
    unsigned long vars = *(const unsigned long *)0x4910bc;
    unsigned long fixed = *(const unsigned long *)0x4910b0;
    unsigned long i;
    fprintf(g_log, "stack %lu %lu %lu %s\n", vars, count, fixed, recordName(*function));
    for (i = 0; i < count; ++i, slot += 5) {
        fprintf(g_log, "slot %lu %lu %lu", i, slot[2], slot[3]);
        listStackSet((const unsigned long *)slot[0]);
        fprintf(g_log, " |");
        listStackSet((const unsigned long *)slot[1]);
        fprintf(g_log, "\n");
    }
    SetLastError(saved);
}

static void __cdecl logHomes(void)
{
    DWORD saved = GetLastError();
    const unsigned long *const *table = *(const unsigned long *const *const *)0x4910b4;
    unsigned long total = *(const unsigned long *)0x4910bc;
    unsigned long i;
    for (i = 0; i < total; ++i) {
        const unsigned long *v = table[i];
        unsigned long kind = v[1] & 255;
        const unsigned char *symbol = (const unsigned char *)*v;
        const char *name = (kind == 4 || kind == 5) && symbol ? recordName(symbol) : "?";
        /* The two destination stores are 0x43fa9f and 0x43fce1. */
        long offset = kind == 4 ? *(const long *)(symbol + 0xc) : (long)v[10];
        fprintf(g_log, "home %lu %lu %lu %ld %lu %lx %s\n",
                i, kind, v[8], offset, v[13], v[7], name);
    }
    fprintf(g_log, "stack-end\n");
    SetLastError(saved);
}

static __declspec(naked) void hookStack(void)
{
    __asm {
        pushad
        pushfd
        push dword ptr [esp+0x40]
        call logStack
        add esp, 4
        popfd
        popad
        mov dword ptr ds:[0x493168], edi
        jmp dword ptr [g_resumeStack]
    }
}

static __declspec(naked) void hookHomes(void)
{
    __asm {
        pushad
        pushfd
        call logHomes
        popfd
        popad
        mov eax, dword ptr ds:[0x4910c0]
        jmp dword ptr [g_resumeHomes]
    }
}

/* VC5 walks the global register groups before the scratch cursor resets.
   The next hookPass names the function just colored. Group addresses are
   internal join keys and are not stable identifiers across compilations. */
static unsigned long g_priorityRound;
static unsigned long g_resumeRound = 0x40ee22;
static unsigned long g_resumePriority = 0x40f5fa;
static unsigned long g_resumePop = 0x417202;
static unsigned long g_resumeColor = 0x41b902;

static void logTerms(const unsigned long *group, int live)
{
    while (group) {
        if (live || !group[4]) {
            long refs = live && !(group[1] & 0x100000) ? -1 : (long)group[6];
            fprintf(g_log, " %08lx,%ld,%ld", (unsigned long)group, group[3], refs);
        }
        group = (const unsigned long *)group[5];
    }
}

/* At 0x40f5f5 EDI * ESI is this block's priority factor. The EBX
   list uses 0x40f70d. On the ECX list bit 0x10 in byte 6 chooses
   between a weighted reference (0x40f742) and a penalty (0x40f72c). */
static void __cdecl logPriority(const unsigned long *block, long factor,
                                const unsigned long *used, const unsigned long *live)
{
    DWORD saved = GetLastError();
    fprintf(g_log, "priority %lu %08lx %ld", g_priorityRound, (unsigned long)block, factor);
    logTerms(used, 0);
    logTerms(live, 1);
    fputc('\n', g_log);
    SetLastError(saved);
}

/* A group points to its operand (0x417057). For a named variable,
   follow the symbol only if it points back to the same operand. */
static const char *groupName(const unsigned long *group)
{
    const unsigned long *op = (const unsigned long *)*group;
    if (op && (op[1] & 255) == 4) {
        const unsigned long *symbol = (const unsigned long *)*op;
        if (symbol && symbol[2] == (unsigned long)op)
            return recordName((const unsigned char *)symbol);
    }
    return "?";
}

/* 0x4171fd removes a group from the priority queue. Only a group
   with an assignment reaches 0x41b8fb, where EDI is the selected
   register and 0x4931d8 still holds the signed costs. */
static void __cdecl logColor(const unsigned long *group, unsigned long reg)
{
    DWORD saved = GetLastError();
    unsigned long k;
    const unsigned long *set = (const unsigned long *)group[8];
    const unsigned long *node;
    const long *cost = (const long *)0x4931d8;
    fprintf(g_log, "color %08lx %lu %lu %ld %lu %ld %lx", (unsigned long)group,
            reg, group[7], group[3], group[16], group[15], group[1]);
    if (set) {
        for (node = (const unsigned long *)*set; node; node = (const unsigned long *)node[1]) {
            for (k = 0; k < 32 && node[0] + k <= 8; ++k)
                if (node[2] & (1ul << k)) {
                    fprintf(g_log, " %lu", node[0] + k);
                    if (reg)
                        fprintf(g_log, ",%ld", cost[node[0] + k]);
                }
        }
    }
    fprintf(g_log, "\t%s\n", groupName(group));
    SetLastError(saved);
}

static __declspec(naked) void hookRound(void)
{
    __asm {
        inc dword ptr [g_priorityRound]
        sub esp, 2ch
        push ebx
        push ebp
        jmp dword ptr [g_resumeRound]
    }
}

static __declspec(naked) void hookPriority(void)
{
    __asm {
        imul edi, esi
        cmp ebx, ebp
        pushad
        pushfd
        mov eax, [esp + 44h]
        push ecx
        push ebx
        push edi
        push eax
        call logPriority
        add esp, 16
        popfd
        popad
        jmp dword ptr [g_resumePriority]
    }
}

static __declspec(naked) void hookPop(void)
{
    __asm {
        mov esi, ecx
        mov ecx, [ebp]
        pushad
        pushfd
        push 0
        push esi
        call logColor
        add esp, 8
        popfd
        popad
        jmp dword ptr [g_resumePop]
    }
}

static __declspec(naked) void hookColor(void)
{
    __asm {
        mov esi, [esp + 10h]
        lea edx, [edi + edi*4]
        pushad
        pushfd
        push edi
        push esi
        call logColor
        add esp, 8
        popfd
        popad
        jmp dword ptr [g_resumeColor]
    }
}

static unsigned long g_resumePlace = 0x420570;

static void __cdecl logPlace(const unsigned char *record)
{
    DWORD saved = GetLastError();
    fprintf(g_log, "place %ld %lx %s\n", *(const long *)(record + RECORD_PLACE),
            *(const unsigned long *)(record + RECORD_FLAGS), recordName(record));
    SetLastError(saved);
}

static __declspec(naked) void hookPlace(void)
{
    __asm {
        mov [ecx], esi
        mov [esi + 66h], eax
        pushad
        pushfd
        push esi
        call logPlace
        add esp, 4
        popfd
        popad
        jmp dword ptr [g_resumePlace]
    }
}

struct Hook {
    unsigned long at;
    const char *expect;
    int length;
    void (*target)(void);
};

static const struct Hook g_hooks[] = {
    { 0x42492d, "\x8b\x06\x0f\xbf\x40\x64", 6, hookRoot },
    { 0x424eef, "\x8b\x53\x3a\x8a\x4b\x36", 6, hookSite },
    { 0x424f15, "\x3b\xf2\x0f\x85\x4a\xfb\xff\xff", 8, hookArgs },
    { 0x424f36, "\x66\x8b\x43\x64\x8b\x4c\x24\x48", 8, hookBudget },
    { 0x424f59, "\x8a\x47\x12\x84\xc0", 5, hookAdmit },
    { 0x424f79, "\x8b\x0d\x70\x0e\x49\x00", 6, hookCharge },
    { 0x424c0b, "\xe8\xbb\xfd\xff\xff", 5, hookBody },
};

static const struct Hook g_registerHooks[] = {
    { 0x42a90e, "\xc7\x05\x20\x11\x49\x00\x00\x11\x49\x00", 10, hookPass },
    { 0x435c37, "\x83\xec\x14\x53\x55", 5, hookRequest },
    { 0x435f38, "\x56\x8b\xf1\x89\x14\xb5\x80\x11\x49\x00", 10, hookBind },
};

static const struct Hook g_colorHooks[] = {
    { 0x40ee1d, "\x83\xec\x2c\x53\x55", 5, hookRound },
    { 0x40f5f5, "\x0f\xaf\xfe\x3b\xdd", 5, hookPriority },
    { 0x4171fd, "\x8b\xf1\x8b\x4d\x00", 5, hookPop },
    { 0x41b8fb, "\x8b\x74\x24\x10\x8d\x14\xbf", 7, hookColor },
};

static const struct Hook g_stackHooks[] = {
    { 0x43f9f5, "\x89\x3d\x68\x31\x49\x00", 6, hookStack },
    { 0x42b897, "\xa1\xc0\x10\x49\x00", 5, hookHomes },
};

/* The sort keys of operands (docs/vc5/names-in-front.md). 0x40922a sorts
   the operands of a commutative operation by the comparison at 0x408d58. Two
   more places, 0x4058dc and 0x465eed, call it for the two operands of an
   operation, to choose which is evaluated first. An operand has its key at +0xc:
   the depth, the number of leaves, sixteen bits of a hash. The hash of a
   temporary is its number (+0x1c), and that of a name its key (+0x28). */
#define KEY(node) (*(const unsigned long *)((node) + 0xc))
#define KIND(node) ((node)[8])
#define FIELD(node, at) (*(const unsigned char *const *)((node) + (at)))
#define COMPARE 0x408d58
#define MAX_TURNS 4096
#define MAX_NODES 3000

struct Turn {
    long copy;
    unsigned long one;
    unsigned long other;
};

static char g_keysOf[2048];
static long g_keysCopy;
static int g_keysOn;
static struct Turn g_turns[MAX_TURNS];
static int g_turnCount;
static int g_turning;
static int g_nodes;
static long g_order;
static unsigned long g_resumeSort = 0x40922f;

static void beginKeys(void)
{
    g_keysOn = *g_keysOf
        && (!strcmp(g_keysOf, "*") || !strcmp(g_keysOf, recordName(g_root)));
    if (g_keysOn)
        fprintf(g_log, "keys %ld %s\n", ++g_keysCopy, recordName(g_root));
}

static int isBad(const unsigned char *node)
{
    return (unsigned long)node < 0x10000 || IsBadReadPtr(node, 0x30);
}

/* A variable: a temporary with its number, or a name with its key. */
static void logVariable(const unsigned char *variable)
{
    const unsigned char *record;
    if (isBad(variable)) {
        fputs("?", g_log);
        return;
    }
    if (variable[4] == 3) {
        fprintf(g_log, "t%lu", *(const unsigned long *)(variable + 0x1c));
        return;
    }
    record = FIELD(variable, 8);
    if (!isBad(record))
        record = FIELD(record, 0);
    if (isBad(record))
        fprintf(g_log, "?%d", variable[4]);
    else
        fprintf(g_log, "%s#%lx", recordName(record), *(const unsigned long *)(record + 0x28));
}

/* An operand as an expression: t7 a temporary, t7:=x one that stands for x,
   name#key, $7 a constant, [disp+base+index] a place in memory, (op x y). */
static void logOperand(const unsigned char *node)
{
    const unsigned char *at;
    int kind;
    if (isBad(node) || ++g_nodes > MAX_NODES) {
        fputs("?", g_log);
        return;
    }
    kind = KIND(node);
    if (kind >= 1 && kind <= 3) {
        at = FIELD(node, 0x14);
        logVariable(at);
        if (kind != 3 && !isBad(at) && FIELD(at, 0x14)) {
            fputs(":=", g_log);
            logOperand(FIELD(at, 0x14));
        }
    } else if (kind == 4) {
        at = FIELD(node, 0x14);
        if (isBad(at))
            fputs("?", g_log);
        else
            fprintf(g_log, "&%s#%lx", recordName(at), *(const unsigned long *)(at + 0x28));
    } else if (kind == 5 || kind == 6) {
        fprintf(g_log, "[$%lx", *(const unsigned long *)(node + 0x20));
        if (FIELD(node, 0x24)) {
            fputc(' ', g_log);
            logOperand(FIELD(node, 0x24));
        }
        if (FIELD(node, 0x28)) {
            fputs(" *", g_log);
            logOperand(FIELD(node, 0x28));
        }
        fputc(']', g_log);
    } else if (kind == 7) {
        fprintf(g_log, "$%lx", *(const unsigned long *)(node + 0x18));
    } else if (kind >= 8 && kind <= 10) {
        fprintf(g_log, "!%d", kind);
    } else {
        fprintf(g_log, "(%lx", *(const unsigned long *)(node + 4));
        for (at = FIELD(node, 0x18); at && !isBad(at); at = FIELD(at, 0)) {
            fputc(' ', g_log);
            logOperand(at);
        }
        fputc(')', g_log);
    }
}

static void logKey(const unsigned char *node)
{
    g_nodes = 0;
    fprintf(g_log, "operand %08lx %x ", KEY(node), *(const unsigned short *)(node + 10));
    logOperand(node);
    fputc('\n', g_log);
}

/* What is left unused in the block of 32 numbers that temporaries, and that
   names, take theirs from, and the next block's first number (0x401c98). */
static void logOrdered(const char *what, const unsigned char *parent)
{
    const unsigned long *temporaries = *(const unsigned long *const *)0x48e2c8;
    const unsigned long *names = *(const unsigned long *const *)0x48e2d0;
    fprintf(g_log, "%s %lx %x %u %lu %lu %lu\n", what, *(const unsigned long *)(parent + 4),
            *(const unsigned short *)(parent + 10), *(const unsigned short *)(parent + 0x10),
            *(const unsigned long *)0x48fa90,
            temporaries ? (temporaries[2] - temporaries[1]) / 0x50 : 0,
            names ? (names[2] - names[1]) / 0x50 : 0);
}

/* `saved`: what pushad and pushfd left: flags, EDI, ESI, EBP, ESP, EBX, EDX,
   ECX, EAX, and the address that the sort or the comparison returns to. */
static void __cdecl logSort(const unsigned long *saved)
{
    DWORD error = GetLastError();
    const unsigned char *node = (const unsigned char *)saved[7];
    unsigned long from = saved[9];
    if (g_keysOn && !g_turning && saved[6] == COMPARE && node) {
        logOrdered("sort", (const unsigned char *)(from == 0x4052f9 ? saved[5]
                            : from == 0x407303 ? saved[2] : saved[3]));
        for (; node; node = FIELD(node, 0))
            logKey(node);
    }
    SetLastError(error);
}

static void __cdecl compareKeys(const unsigned long *saved)
{
    const unsigned char *one = (const unsigned char *)saved[7];
    const unsigned char *other = (const unsigned char *)saved[6];
    unsigned long from = saved[9], a = KEY(one), b = KEY(other);
    int i;
    g_order = a > b ? -1 : a < b;
    if (!g_keysOn)
        return;
    if (!g_turning && (from == 0x4058e1 || from == 0x465ef2)) {
        DWORD error = GetLastError();
        logOrdered("pair", (const unsigned char *)saved[5]);
        logKey(one);
        logKey(other);
        SetLastError(error);
    }
    for (i = 0; i < g_turnCount; i++)
        if (g_turns[i].copy == g_keysCopy
            && (g_turns[i].one == a && g_turns[i].other == b
                || g_turns[i].one == b && g_turns[i].other == a)) {
            g_order = -g_order;
            return;
        }
}

static int loadTurns(const char *path)
{
    FILE *file = fopen(path, "r");
    struct Turn *turn = g_turns;
    if (!file)
        return 0;
    g_turning = 1;
    while (g_turnCount < MAX_TURNS
           && fscanf(file, "%ld %lx %lx", &turn->copy, &turn->one, &turn->other) == 3) {
        turn++;
        g_turnCount++;
    }
    fclose(file);
    return 1;
}

static __declspec(naked) void hookSort(void)
{
    __asm {
        pushad
        pushfd
        mov eax, esp
        push eax
        call logSort
        add esp, 4
        popfd
        popad
        sub esp, 0ch
        push ebx
        push ebp
        jmp dword ptr [g_resumeSort]
    }
}

static __declspec(naked) void hookCompare(void)
{
    __asm {
        pushad
        pushfd
        mov eax, esp
        push eax
        call compareKeys
        add esp, 4
        popfd
        popad
        mov eax, g_order
        ret
    }
}

static const struct Hook g_keyHooks[] = {
    { 0x40922a, "\x83\xec\x0c\x53\x55", 5, hookSort },
    { COMPARE, "\x8b\x41\x0c\x8b\x4a\x0c", 6, hookCompare },
};

static const struct Hook g_orderHooks[] = {
    { 0x42056b, "\x89\x31\x89\x46\x66", 5, hookPlace },
};

#define INSTALL(hooks) install(hooks, sizeof hooks / sizeof hooks[0])

static int install(const struct Hook *hooks, int count)
{
    int i;
    for (i = 0; i < count; i++)
        if (memcmp((const void *)hooks[i].at, hooks[i].expect, hooks[i].length))
            return 0;
    for (i = 0; i < count; i++) {
        unsigned char *at = (unsigned char *)hooks[i].at;
        DWORD old;
        VirtualProtect(at, hooks[i].length, PAGE_EXECUTE_READWRITE, &old);
        at[0] = 0xe9;
        *(long *)(at + 1) = (long)hooks[i].target - (long)(at + 5);
        memset(at + 5, 0x90, hooks[i].length - 5);
        VirtualProtect(at, hooks[i].length, old, &old);
    }
    return 1;
}

/* mspdb50r.dll entry points, resolved at load; each export jumps through one. */
static const char *const g_forwardNames[] = {
    "StreamAppend",
    "StreamReplace",
    "ILModGetILVer",
    "ILModGetIL",
    "StreamQueryCb",
    "StreamRead",
    "ILModRelease",
    "ILStoreRelease",
    "StreamRelease",
    "PDBCommit",
    "SigForPbCb",
    "PDBClose",
    "ILStoreGetILMod",
    "PDBOpen",
    "PDBOpenStream",
    "ILStoreOpen",
};
static FARPROC g_forward[16];

#define FORWARD(index, name) \
    __declspec(naked) void forward##name(void) { __asm jmp dword ptr [g_forward + 4 * index] }
FORWARD(0, StreamAppend)
FORWARD(1, StreamReplace)
FORWARD(2, ILModGetILVer)
FORWARD(3, ILModGetIL)
FORWARD(4, StreamQueryCb)
FORWARD(5, StreamRead)
FORWARD(6, ILModRelease)
FORWARD(7, ILStoreRelease)
FORWARD(8, StreamRelease)
FORWARD(9, PDBCommit)
FORWARD(10, SigForPbCb)
FORWARD(11, PDBClose)
FORWARD(12, ILStoreGetILMod)
FORWARD(13, PDBOpen)
FORWARD(14, PDBOpenStream)
FORWARD(15, ILStoreOpen)

static int resolveForwards(void)
{
    HMODULE real = LoadLibrary("mspdb50r.dll");
    int i;
    if (!real)
        return 0;
    for (i = 0; i < sizeof g_forward / sizeof g_forward[0]; i++)
        if (!(g_forward[i] = GetProcAddress(real, g_forwardNames[i])))
            return 0;
    return 1;
}

BOOL WINAPI DllMain(HINSTANCE instance, DWORD reason, LPVOID reserved)
{
    char path[MAX_PATH];
    if (reason == DLL_PROCESS_ATTACH) {
        if (!resolveForwards())
            return FALSE;
        if (!GetEnvironmentVariable("GRUNTZ_C2_TRACE", path, sizeof path))
            return TRUE;
        g_log = fopen(path, "a");
        if (!g_log)
            return FALSE;
        if (GetEnvironmentVariable("GRUNTZ_C2_FORCE", path, sizeof path) && !loadRules(path)) {
            fprintf(g_log, "refused unreadable or malformed force rules\n");
            fclose(g_log);
            return FALSE;
        }
        GetEnvironmentVariable("GRUNTZ_C2_KEYS", g_keysOf, sizeof g_keysOf);
        if (GetEnvironmentVariable("GRUNTZ_C2_TURN", path, sizeof path) && !loadTurns(path)) {
            fprintf(g_log, "refused unreadable list of turned operands\n");
            fclose(g_log);
            return FALSE;
        }
        if (!INSTALL(g_hooks)
            || (*g_keysOf && !INSTALL(g_keyHooks))
            || (GetEnvironmentVariable("GRUNTZ_C2_COLORS", path, sizeof path)
                && !INSTALL(g_colorHooks))
            || (GetEnvironmentVariable("GRUNTZ_C2_REGISTERS", path, sizeof path)
                && !INSTALL(g_registerHooks))
            || (GetEnvironmentVariable("GRUNTZ_C2_ORDER", path, sizeof path)
                && !INSTALL(g_orderHooks))
            || (GetEnvironmentVariable("GRUNTZ_C2_STACK", path, sizeof path)
                && !INSTALL(g_stackHooks))) {
            fprintf(g_log, "refused c2.exe differs at a hook site\n");
            fclose(g_log);
            return FALSE;
        }
        fprintf(g_log, "begin\n");
    } else if (reason == DLL_PROCESS_DETACH && g_log) {
        fprintf(g_log, "end\n");
        fclose(g_log);
    }
    return TRUE;
}
