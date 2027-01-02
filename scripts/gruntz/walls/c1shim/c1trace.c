/* Stand-in for mspdb50.dll in a private copy of cl 5.0's c1xx.dll, whose import
   is renamed to mspdbfe.dll.

   Every export jumps to the same entry of the real DLL. When GRUNTZ_C1_TRACE
   names a log file, DllMain also patches two jumps into the writer of the
   intermediate language; each re-executes the instruction it displaced, so the
   traced compile hands the back end the same streams. Without the variable the
   DLL only forwards.

   c1xx.dll writes a function as a sequence of operators (0x10403296, one byte
   each in front of its operands) and counts them (0x104c0aac). The count goes into
   the function's record (0x10406023) and is the cost that c2.exe weighs an
   inline call with. The log has a line for each operator and for each function:
       file <path>                   the file that the next operators come from
       op <operator, hex> <line>
       function <key, hex> <cost> <name>      of all operators since the last one
   The key is the one that c2.exe knows the function by (its `handle`). */
#include <windows.h>
#include <stdio.h>

#define AT(address) (*(const unsigned long *)(address))
#define OPERATORS 0x104c0aac
#define FILE_RECORD 0x104ba8f0
#define LINE 0x104ba8f4

static FILE *g_log;
static unsigned long g_file;
static unsigned long g_resumeOperator = 0x104032ea;
static unsigned long g_resumeFunction = 0x10406029;

static const char *text(unsigned long address)
{
    return address < 0x10000 || IsBadStringPtr((const char *)address, 1024)
        ? "?" : (const char *)address;
}

static unsigned long follow(unsigned long address)
{
    return address < 0x10000 || IsBadReadPtr((const void *)address, 4) ? 0 : AT(address);
}

static void __cdecl logOperator(unsigned long number)
{
    DWORD error = GetLastError();
    unsigned long file = AT(FILE_RECORD);
    if (file != g_file) {
        g_file = file;
        fprintf(g_log, "file %s\n", text(follow(follow(file) + 4)));
    }
    fprintf(g_log, "op %lx %lu\n", number, AT(LINE));
    SetLastError(error);
}

static void __cdecl logFunction(unsigned long symbol)
{
    DWORD error = GetLastError();
    fprintf(g_log, "function %lx %lu %s\n", follow(symbol + 0x18) & 0xffffff, AT(OPERATORS),
            text(follow(follow(symbol + 8) + 4)));
    SetLastError(error);
}

static __declspec(naked) void hookOperator(void)
{
    __asm {
        pushad
        pushfd
        push ebx
        call logOperator
        add esp, 4
        popfd
        popad
        mov ecx, OPERATORS
        mov ecx, [ecx]
        jmp dword ptr [g_resumeOperator]
    }
}

static __declspec(naked) void hookFunction(void)
{
    __asm {
        pushad
        pushfd
        push edi
        call logFunction
        add esp, 4
        popfd
        popad
        mov ecx, OPERATORS
        mov ecx, [ecx]
        jmp dword ptr [g_resumeFunction]
    }
}

struct Hook {
    unsigned long at;
    void (*target)(void);
};

/* Both displace `mov ecx, [0x104c0aac]`. */
static const struct Hook g_hooks[] = {
    { 0x104032e4, hookOperator },
    { 0x10406023, hookFunction },
};

static int install(void)
{
    int i;
    for (i = 0; i < sizeof g_hooks / sizeof g_hooks[0]; i++)
        if (IsBadReadPtr((const void *)g_hooks[i].at, 6)
            || memcmp((const void *)g_hooks[i].at, "\x8b\x0d\xac\x0a\x4c\x10", 6))
            return 0;
    for (i = 0; i < sizeof g_hooks / sizeof g_hooks[0]; i++) {
        unsigned char *at = (unsigned char *)g_hooks[i].at;
        DWORD old;
        VirtualProtect(at, 6, PAGE_EXECUTE_READWRITE, &old);
        at[0] = 0xe9;
        *(long *)(at + 1) = (long)g_hooks[i].target - (long)(at + 5);
        at[5] = 0x90;
        VirtualProtect(at, 6, old, &old);
    }
    return 1;
}

static const char *const g_names[] = {
    "PDBExportValidateInterface",
    "?OpenEx@PDB@@SAHPAD0KJPAJQADPAPAU1@@Z",
    "?open@ILStore@@SAHPAUPDB@@HPAPAU1@@Z",
    "?open@NameMap@@SAHPAUPDB@@HPAPAU1@@Z",
    "TypesQueryTiForCVRecordEx",
    "?FOpen@MREngine@@SGHPAPAU1@PAUMreToPdb@@HH@Z",
    "TruncStFromSz",
    "SigForPbCb",
    "PDBQueryLastError",
};
static FARPROC g_forward[9];

#define FORWARD(index) \
    __declspec(naked) void forward##index(void) { __asm jmp dword ptr [g_forward + 4 * index] }
FORWARD(0)
FORWARD(1)
FORWARD(2)
FORWARD(3)
FORWARD(4)
FORWARD(5)
FORWARD(6)
FORWARD(7)
FORWARD(8)

BOOL WINAPI DllMain(HINSTANCE instance, DWORD reason, LPVOID reserved)
{
    char path[MAX_PATH];
    HMODULE real;
    int i;
    if (reason == DLL_PROCESS_ATTACH) {
        real = LoadLibrary("mspdb50.dll");
        if (!real)
            return FALSE;
        for (i = 0; i < sizeof g_forward / sizeof g_forward[0]; i++)
            if (!(g_forward[i] = GetProcAddress(real, g_names[i])))
                return FALSE;
        if (!GetEnvironmentVariable("GRUNTZ_C1_TRACE", path, sizeof path))
            return TRUE;
        g_log = fopen(path, "w");
        if (!g_log)
            return FALSE;
        if (!install()) {
            fprintf(g_log, "refused c1xx.dll differs at a hook site\n");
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
