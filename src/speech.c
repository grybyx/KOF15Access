// Verbindung zum Sprachserver (KOFAccessSpeech.exe); Ersatz: SAPI im Spielprozess
#include "mod.h"

static HANDLE g_pipe = INVALID_HANDLE_VALUE;
static HANDLE g_proc;
static CRITICAL_SECTION g_cs;
static int g_serverOk;
static int g_restarts;
char g_lastSpoken[1024];
static volatile u64 g_lastSayT;

// ---------------------------------------------------------------- Ersatz-SAPI (64 Bit, im Spielprozess)
static const GUID CLSID_SpVoice = { 0x96749377, 0x3391, 0x11D2, { 0x9E, 0xE3, 0x00, 0xC0, 0x4F, 0x79, 0x73, 0x96 } };
static const GUID IID_ISpVoice = { 0x6C44DF74, 0x72B9, 0x4992, { 0xA1, 0xEC, 0xEF, 0x99, 0x6E, 0x04, 0x22, 0xD4 } };
typedef struct { void** vt; } COMOBJ;
#define FBQ 32
static struct { wchar* text; int purge; } g_fbq[FBQ];
static int g_fbHead, g_fbTail, g_fbRunning, g_fbRate = 2;
static DWORD WINAPI fallback_thread(void* p) {
    (void)p;
    CoInitializeEx(0, 0);
    COMOBJ* v = 0;
    if (CoCreateInstance(&CLSID_SpVoice, 0, 1 | 4, &IID_ISpVoice, (void**)&v) < 0 || !v) { logf("Ersatz-SAPI nicht verfügbar"); return 0; }
    logf("Ersatz-SAPI im Spielprozess aktiv");
    for (;;) {
        wchar* t = 0; int purge = 0;
        EnterCriticalSection(&g_cs);
        if (g_fbHead != g_fbTail) { t = g_fbq[g_fbTail].text; purge = g_fbq[g_fbTail].purge; g_fbTail = (g_fbTail + 1) % FBQ; }
        int rate = g_fbRate;
        LeaveCriticalSection(&g_cs);
        if (!t) { Sleep(10); continue; }
        ((HRESULT(WINAPI*)(void*, long))v->vt[28])(v, rate);
        ((HRESULT(WINAPI*)(void*, const wchar*, DWORD, ULONG*))v->vt[20])(v, t, 1 | 8 | (purge ? 2 : 0), 0);
        mem_free(t);
    }
}
static void fallback_say(const char* text, int lcid, int purge) {
    if (!g_fbRunning) { g_fbRunning = 1; CreateThread(0, 0, fallback_thread, 0, 0, 0); }
    SB x = { 0 };
    sb_addf(&x, "<voice required=\"Language=%x\">", lcid);
    for (const char* p = text; *p; p++) {
        if (*p == '&') sb_add(&x, "&amp;"); else if (*p == '<') sb_add(&x, "&lt;"); else if (*p == '>') sb_add(&x, "&gt;");
        else { char c[2] = { *p, 0 }; sb_add(&x, c); }
    }
    sb_add(&x, "</voice>");
    int n = x.n + 8; wchar* w = (wchar*)mem_alloc(n * 2); u8_to_w(sb_str(&x), w, n); sb_free(&x);
    EnterCriticalSection(&g_cs);
    if (purge) { while (g_fbTail != g_fbHead) { mem_free(g_fbq[g_fbTail].text); g_fbTail = (g_fbTail + 1) % FBQ; } }
    int nx = (g_fbHead + 1) % FBQ;
    if (nx != g_fbTail) { g_fbq[g_fbHead].text = w; g_fbq[g_fbHead].purge = purge; g_fbHead = nx; } else mem_free(w);
    LeaveCriticalSection(&g_cs);
}

// ---------------------------------------------------------------- Sprachserver
static int start_server(void) {
    wchar exe[400]; int n = 0;
    for (const wchar* s = g_modDir; *s; s++) exe[n++] = *s;
    const wchar* tail = L"\\KOFAccessSpeech.exe"; while (*tail) exe[n++] = *tail++; exe[n] = 0;
    if (GetFileAttributesW(exe) == INVALID_FILE_ATTRIBUTES) { logf("Sprachserver fehlt: %S", exe); return 0; }
    SECURITY_ATTRIBUTES sa = { sizeof sa, 0, TRUE };
    HANDLE rd, wr;
    if (!CreatePipe(&rd, &wr, &sa, 65536)) { logf("CreatePipe Fehler %u", GetLastError()); return 0; }
    SetHandleInformation(wr, HANDLE_FLAG_INHERIT, 0);
    HANDLE nul = CreateFileW(L"NUL", GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, &sa, OPEN_EXISTING, 0, 0);
    STARTUPINFOW si; memset(&si, 0, sizeof si); si.cb = sizeof si;
    si.dwFlags = STARTF_USESTDHANDLES; si.hStdInput = rd; si.hStdOutput = nul; si.hStdError = nul;
    PROCESS_INFORMATION pi;
    wchar cmd[420]; cmd[0] = '"'; n = 1; for (const wchar* s = exe; *s; s++) cmd[n++] = *s; cmd[n++] = '"'; cmd[n] = 0;
    BOOL ok = CreateProcessW(exe, cmd, 0, 0, TRUE, CREATE_NO_WINDOW, 0, g_modDir, &si, &pi);
    CloseHandle(rd); if (nul != INVALID_HANDLE_VALUE) CloseHandle(nul);
    if (!ok) { logf("Sprachserver startet nicht: %u", GetLastError()); CloseHandle(wr); return 0; }
    CloseHandle(pi.hThread);
    g_proc = pi.hProcess; g_pipe = wr; g_serverOk = 1;
    logf("Sprachserver gestartet (PID %u)", pi.dwProcessId);
    return 1;
}

static void send_line(const char* line) {
    EnterCriticalSection(&g_cs);
    if (g_serverOk) {
        DWORD w; int n = str_len(line);
        if (!WriteFile(g_pipe, line, n, &w, 0) || !WriteFile(g_pipe, "\n", 1, &w, 0)) {
            logf("Sprachserver nicht erreichbar (%u)", GetLastError());
            g_serverOk = 0; CloseHandle(g_pipe); g_pipe = INVALID_HANDLE_VALUE;
            if (g_restarts++ < 2 && start_server()) {
                LeaveCriticalSection(&g_cs);
                speech_config();
                EnterCriticalSection(&g_cs);
                if (g_serverOk) { WriteFile(g_pipe, line, n, &w, 0); WriteFile(g_pipe, "\n", 1, &w, 0); }
            }
        }
    }
    LeaveCriticalSection(&g_cs);
}

void speech_config(void) {
    char b[300];
    fmt(b, sizeof b, "C\tpid\t%u", GetCurrentProcessId()); send_line(b);
    fmt(b, sizeof b, "C\trate\t%d", S.rate); send_line(b);
    fmt(b, sizeof b, "C\tvolume\t%d", S.volume); send_line(b);
    fmt(b, sizeof b, "C\ttonevol\t%d", S.tonevol); send_line(b);
    fmt(b, sizeof b, "C\tduck\t%d", S.ducklevel); send_line(b);
    fmt(b, sizeof b, "C\tduckon\t%d", S.duckspeech); send_line(b);
    fmt(b, sizeof b, "C\tducktones\t%d", S.ducktones); send_line(b);
    fmt(b, sizeof b, "C\tvoice407\t%s", S.voice_de); send_line(b);
    fmt(b, sizeof b, "C\tvoice409\t%s", S.voice_en); send_line(b);
    if (g_gameLcid && g_gameLcid != 0x407 && g_gameLcid != 0x409) { fmt(b, sizeof b, "C\tvoice%x\t%s", g_gameLcid, S.voice_game); send_line(b); }
    g_fbRate = S.rate;
}

void speech_preinit(void) { InitializeCriticalSection(&g_cs); }
void speech_init(void) {
    if (start_server()) speech_config();
}

void speech_shutdown(void) {
    if (g_serverOk) send_line("Q");
}

void say(const char* text, int flags) {
    if (!text || !*text) return;
    char t[1500]; str_cpy(t, sizeof t, text); str_clean(t);
    if (!t[0]) return;
    int lcid = (flags & SAY_GAMELANG) ? (g_gameLcid ? g_gameLcid : mod_lcid()) : mod_lcid();
    if (!(flags & SAY_NOREPEAT)) str_cpy(g_lastSpoken, sizeof g_lastSpoken, t);
    logf("Sage%s: %s", (flags & SAY_INTERRUPT) ? "" : " (+)", t);
    g_lastSayT = now_ms();
    if (g_serverOk) {
        char line[1600];
        fmt(line, sizeof line, "S%s\t%x\t%s", (flags & SAY_INTERRUPT) ? "i" : "q", lcid, t);
        send_line(line);
    } else fallback_say(t, lcid, flags & SAY_INTERRUPT);
}

void sayf(int flags, const char* f, ...) {
    char t[1500]; va_list ap; va_start(ap, f); fmt_v(t, sizeof t, f, ap); va_end(ap);
    say(t, flags);
}

void speech_stop(void) {
    if (g_serverOk) send_line("X");
    else fallback_say("", mod_lcid(), 1);
}

void speech_stop_user(void) {
    if (now_ms() - g_lastSayT < 60) return;     // die Ansage zum gerade gedrueckten Knopf nicht verschlucken
    speech_stop();
}

void speech_rate(int d) {
    S.rate += d; if (S.rate < -10) S.rate = -10; if (S.rate > 10) S.rate = 10;
    char b[64]; fmt(b, sizeof b, "C\trate\t%d", S.rate); send_line(b);
    g_fbRate = S.rate;
    sayf(SAY_INTERRUPT | SAY_NOREPEAT, L("Tempo %d", "Rate %d"), S.rate);
}

void speech_repeat(void) {
    if (g_lastSpoken[0]) { char t[1024]; str_cpy(t, sizeof t, g_lastSpoken); say(t, SAY_INTERRUPT); }
}

static void ffmt(char* o, int cap, float v) { fmt(o, cap, "%f", (double)v); }
void tone(float freq, int ms, float pan, float vol, int wave, float endfreq, int delay) {
    if (!g_serverOk) return;
    char a[32], b[32], c[32], d[32];
    ffmt(a, 32, freq); ffmt(b, 32, pan); ffmt(c, 32, vol); ffmt(d, 32, endfreq > 0 ? endfreq : freq);
    char line[200]; fmt(line, sizeof line, "B\t%s\t%d\t%s\t%s\t%d\t%s\t%d", a, ms, b, c, wave, d, delay);
    send_line(line);
}
