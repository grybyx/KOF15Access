// Hooks: Importtabelle (PeekMessageW, CreateWindowExW), Inline-Hook, geschuetzte Aufrufe
#include "mod.h"

DWORD g_gameThread;
HWND g_gameWnd;
volatile int g_faults;

void game_tick(void);                // main.c
int setup_window_run(void);          // main.c
int msg_filter(MSG* m);              // main.c

static BOOL (WINAPI *o_PeekMessageW)(MSG*, HWND, UINT, UINT, UINT);
static HWND (WINAPI *o_CreateWindowExW)(DWORD, const wchar*, const wchar*, DWORD, int, int, int, int, HWND, HMENU, HINSTANCE, void*);

static BOOL WINAPI hk_PeekMessageW(MSG* m, HWND h, UINT a, UINT b, UINT rm) {
    BOOL r = o_PeekMessageW(m, h, a, b, rm);
    if (g_gameThread && GetCurrentThreadId() == g_gameThread) {
        if (r && (rm & PM_REMOVE)) msg_filter(m);
        game_tick();
    }
    return r;
}

static int g_setupShown;
static HWND WINAPI hk_CreateWindowExW(DWORD ex, const wchar* cls, const wchar* name, DWORD style, int x, int y, int w, int hgt, HWND parent, HMENU menu, HINSTANCE inst, void* param) {
    char cn[128]; cn[0] = 0;
    if ((u64)cls > 0xFFFF) w_to_u8(cls, -1, cn, sizeof cn);
    int isMain = str_eq(cn, "UnrealWindow");
    if (isMain && g_setupPending && !g_setupShown) {
        g_setupShown = 1;
        logf("Erststart: Mod-Menü vor dem Spielfenster");
        setup_window_run();
    }
    HWND r = o_CreateWindowExW(ex, cls, name, style, x, y, w, hgt, parent, menu, inst, param);
    if (isMain && !g_gameWnd) {
        g_gameWnd = r; g_gameThread = GetCurrentThreadId();
        logf("Spielfenster erzeugt %p, Spielthread %u", r, g_gameThread);
    }
    return r;
}

static void** find_iat(HMODULE mod, const char* dll, const char* fn) {
    u8* base = (u8*)mod;
    u32 pe = *(u32*)(base + 0x3C);
    u32 impRva = *(u32*)(base + pe + 24 + 112 + 8);   // DataDirectory[1]
    if (!impRva) return 0;
    for (u32* d = (u32*)(base + impRva); d[3]; d += 5) {
        const char* name = (const char*)(base + d[3]);
        if (!str_ieq(name, dll)) continue;
        u64* ilt = (u64*)(base + (d[0] ? d[0] : d[4]));
        void** iat = (void**)(base + d[4]);
        for (int i = 0; ilt[i]; i++) {
            if (ilt[i] >> 63) continue;
            const char* n = (const char*)(base + (u32)ilt[i] + 2);
            if (str_eq(n, fn)) return &iat[i];
        }
    }
    return 0;
}

static int patch_ptr(void** slot, void* val, void** old) {
    DWORD op;
    if (!VirtualProtect(slot, 8, PAGE_READWRITE, &op)) return 0;
    if (old) *old = *slot;
    *slot = val;
    VirtualProtect(slot, 8, op, &op);
    return 1;
}

void hooks_install_iat(void) {
    HMODULE exe = GetModuleHandleW(0);
    void** s = find_iat(exe, "USER32.dll", "PeekMessageW");
    if (s && patch_ptr(s, (void*)hk_PeekMessageW, (void**)&o_PeekMessageW)) logf("PeekMessageW umgeleitet");
    else logf("FEHLER: PeekMessageW nicht in der Importtabelle");
    s = find_iat(exe, "USER32.dll", "CreateWindowExW");
    if (s && patch_ptr(s, (void*)hk_CreateWindowExW, (void**)&o_CreateWindowExW)) logf("CreateWindowExW umgeleitet");
    else logf("FEHLER: CreateWindowExW nicht in der Importtabelle");
}

// Inline-Hook: die ersten len Bytes (ganze Befehle ohne RIP-Bezug) in ein Trampolin kopieren
int hook_inline(void* target, int len, void* detour, void** tramp) {
    u8* t = (u8*)VirtualAlloc(0, 64, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    if (!t) return 0;
    memcpy(t, target, len);
    u8* j = t + len;
    j[0] = 0xFF; j[1] = 0x25; *(u32*)(j + 2) = 0; *(u64*)(j + 6) = (u64)target + len;
    DWORD op;
    if (!VirtualProtect(target, len, PAGE_EXECUTE_READWRITE, &op)) return 0;
    u8 patch[32];
    patch[0] = 0xFF; patch[1] = 0x25; *(u32*)(patch + 2) = 0; *(u64*)(patch + 6) = (u64)detour;
    for (int i = 14; i < len; i++) patch[i] = 0xCC;
    *tramp = t;
    memcpy(target, patch, len);
    VirtualProtect(target, len, op, &op);
    FlushInstructionCache(GetCurrentProcess(), target, len);
    return 1;
}

// ---------------------------------------------------------------- geschuetzte Aufrufe
// g_jb: rbx rbp rdi rsi r12 r13 r14 r15 (0..63), xmm6..xmm15 (64..223), Rücksprung (224), rsp (232)
u8 g_jb[256] __attribute__((aligned(16)));
static volatile int g_guardActive;
static volatile DWORD g_guardThread;
int guarded_call_asm(void* fn, void* a1, void* a2, void* a3);
__asm__(
    ".globl guarded_call_asm\n"
    "guarded_call_asm:\n"
    "  lea g_jb(%rip), %rax\n"
    "  mov %rbx, 0(%rax)\n  mov %rbp, 8(%rax)\n  mov %rdi, 16(%rax)\n  mov %rsi, 24(%rax)\n"
    "  mov %r12, 32(%rax)\n  mov %r13, 40(%rax)\n  mov %r14, 48(%rax)\n  mov %r15, 56(%rax)\n"
    "  movdqu %xmm6, 64(%rax)\n  movdqu %xmm7, 80(%rax)\n  movdqu %xmm8, 96(%rax)\n  movdqu %xmm9, 112(%rax)\n"
    "  movdqu %xmm10, 128(%rax)\n  movdqu %xmm11, 144(%rax)\n  movdqu %xmm12, 160(%rax)\n  movdqu %xmm13, 176(%rax)\n"
    "  movdqu %xmm14, 192(%rax)\n  movdqu %xmm15, 208(%rax)\n"
    "  mov (%rsp), %r10\n  mov %r10, 224(%rax)\n"
    "  lea 8(%rsp), %r10\n  mov %r10, 232(%rax)\n"
    "  mov %rcx, %r10\n  mov %rdx, %rcx\n  mov %r8, %rdx\n  mov %r9, %r8\n"
    "  sub $40, %rsp\n"
    "  call *%r10\n"
    "  add $40, %rsp\n"
    "  xor %eax, %eax\n"
    "  ret\n");

int guarded_call(void* fn, void* a1, void* a2, void* a3) {
    if (g_guardActive) { ((void (*)(void*, void*, void*))fn)(a1, a2, a3); return 0; }
    g_guardThread = GetCurrentThreadId();
    g_guardActive = 1;
    int r = guarded_call_asm(fn, a1, a2, a3);
    g_guardActive = 0;
    return r;
}

// Sicheres Lesen: Ein Zugriffsfehler an probe_insn64 springt zu probe_fail64 (ok = 0) statt den Takt abzubrechen.
// Freigegebene Spielobjekte können auf nicht mehr zugeordnetem Speicher liegen.
__asm__(
    ".text\n"
    ".globl probe_read64\n"
    "probe_read64:\n"
    "  movl $1, (%rdx)\n"
    ".globl probe_insn64\n"
    "probe_insn64:\n"
    "  movq (%rcx), %rax\n"
    "  ret\n"
    ".globl probe_fail64\n"
    "probe_fail64:\n"
    "  movl $0, (%rdx)\n"
    "  xorl %eax, %eax\n"
    "  ret\n");
extern char probe_insn64[], probe_fail64[];
extern u8 __ImageBase;
// Rücksprungadressen auf dem Stapel: in dieser DLL (M+) und im Spiel (S+), für die Fehlersuche
static void stack_trace(u64 rsp, char* out, int cap) {
    out[0] = 0;
    u8* me = &__ImageBase; u32 meSize = *(u32*)(me + *(u32*)(me + 0x3C) + 0x50);
    u8* exe = (u8*)GetModuleHandleW(0); u32 exeSize = exe ? *(u32*)(exe + *(u32*)(exe + 0x3C) + 0x50) : 0;
    MEMORY_BASIC_INFORMATION mbi;
    if (!VirtualQuery((void*)rsp, &mbi, sizeof mbi)) return;
    u64 end = (u64)mbi.BaseAddress + mbi.RegionSize;
    int nm = 0, ns = 0;
    for (u64 a = rsp; a + 8 <= end && a < rsp + 8 * 1024 && (nm < 6 || ns < 4); a += 8) {
        u64 v = *(u64*)a;
        char part[32]; part[0] = 0;
        if (v > (u64)me && v < (u64)me + meSize && nm < 6) { fmt(part, sizeof part, " M+%x", (u32)(v - (u64)me)); nm++; }
        else if (exe && v > (u64)exe && v < (u64)exe + exeSize && ns < 4) { fmt(part, sizeof part, " S+%x", (u32)(v - (u64)exe)); ns++; }
        if (part[0]) str_cat(out, cap, part);
    }
}
static LONG WINAPI veh(EXCEPTION_POINTERS* ep) {
    DWORD code = ep->ExceptionRecord->ExceptionCode;
    if (code == 0xC0000005 && (char*)ep->ExceptionRecord->ExceptionAddress == probe_insn64) {
        *(u64*)(ep->ContextRecord + CTX_RIP) = (u64)probe_fail64;
        return -1;
    }
    if (!g_guardActive || GetCurrentThreadId() != g_guardThread) return 0;
    if (code != 0xC0000005 && code != 0xC000001D && code != 0xC0000094 && code != 0xC0000096 && code != 0x80000002 && code != 0xC00000FD) return 0;
    u8* c = ep->ContextRecord;
    char trace[200]; trace[0] = 0;
    if (g_faults < 60) stack_trace(*(u64*)(c + CTX_RSP), trace, sizeof trace);
    u64* r = (u64*)g_jb;
    *(u64*)(c + 0x90) = r[0];  // rbx
    *(u64*)(c + 0xA0) = r[1];  // rbp
    *(u64*)(c + 0xB0) = r[2];  // rdi
    *(u64*)(c + 0xA8) = r[3];  // rsi
    *(u64*)(c + 0xD8) = r[4];  // r12
    *(u64*)(c + 0xE0) = r[5];
    *(u64*)(c + 0xE8) = r[6];
    *(u64*)(c + 0xF0) = r[7];
    memcpy(c + 0x1A0 + 6 * 16, g_jb + 64, 160);   // xmm6..15
    *(u64*)(c + CTX_RIP) = r[28];
    *(u64*)(c + CTX_RSP) = r[29];
    *(u64*)(c + CTX_RAX) = 1;
    g_guardActive = 0;
    g_faults++;
    logf("Schutz: Ausnahme %x bei %p abgefangen (Lesezugriff %p)%s%s", code, ep->ExceptionRecord->ExceptionAddress, (void*)ep->ExceptionRecord->ExceptionInformation[1], trace[0] ? ", Stapel" : "", trace);
    return -1; // EXCEPTION_CONTINUE_EXECUTION
}

void veh_install(void) { AddVectoredExceptionHandler(1, veh); }
