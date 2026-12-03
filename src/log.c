// Pfade und Protokoll
#include "mod.h"

wchar g_dllDir[260], g_modDir[260], g_dataDir[260], g_protDir[260];
static HANDLE g_log = INVALID_HANDLE_VALUE;
static CRITICAL_SECTION g_logCs;
static char g_stamp[32];

static void wcat(wchar* d, const wchar* s) { int n = wstr_len(d); while (*s && n < 259) d[n++] = *s++; d[n] = 0; }
static void wcpy(wchar* d, const wchar* s) { d[0] = 0; wcat(d, s); }

static int dir_writable(const wchar* dir) {
    wchar p[300]; wcpy(p, dir); wcat(p, L"\\_test.tmp");
    HANDLE h = CreateFileW(p, GENERIC_WRITE, 0, 0, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
    if (h == INVALID_HANDLE_VALUE) return 0;
    CloseHandle(h); DeleteFileW(p); return 1;
}

void paths_init(HMODULE self) {
    GetModuleFileNameW(self, g_dllDir, 260);
    int n = wstr_len(g_dllDir); while (n > 0 && g_dllDir[n - 1] != '\\') n--; g_dllDir[n ? n - 1 : 0] = 0;
    wcpy(g_modDir, g_dllDir); wcat(g_modDir, L"\\KOFAccess");
    CreateDirectoryW(g_modDir, 0);
    if (dir_writable(g_modDir)) wcpy(g_dataDir, g_modDir);
    else {
        wchar la[260]; la[0] = 0;
        GetEnvironmentVariableW(L"LOCALAPPDATA", la, 260);
        wcpy(g_dataDir, la); wcat(g_dataDir, L"\\KOFAccess");
        CreateDirectoryW(g_dataDir, 0);
    }
    wcpy(g_protDir, g_dataDir); wcat(g_protDir, L"\\Protokolle");
    CreateDirectoryW(g_protDir, 0);
    SYSTEMTIME t; GetLocalTime(&t);
    fmt(g_stamp, sizeof g_stamp, "%04d%02d%02d_%02d%02d%02d", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond);
}

void log_init(void) {
    InitializeCriticalSection(&g_logCs);
    wchar p[300], old[300];
    wcpy(p, g_dataDir); wcat(p, L"\\KOFAccess.log");
    wcpy(old, g_dataDir); wcat(old, L"\\KOFAccess_vorher.log");
    DeleteFileW(old); CopyFileW(p, old, FALSE);
    g_log = CreateFileW(p, GENERIC_WRITE, FILE_SHARE_READ, 0, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
    if (g_log != INVALID_HANDLE_VALUE) { DWORD w; WriteFile(g_log, "\xEF\xBB\xBF", 3, &w, 0); }
}

static void write_line(HANDLE h, const char* text) {
    SYSTEMTIME t; GetLocalTime(&t);
    char buf[4200];
    int n = fmt(buf, sizeof buf, "%02d:%02d:%02d.%03d %s\r\n", t.wHour, t.wMinute, t.wSecond, t.wMilliseconds, text);
    if (n > (int)sizeof buf - 1) n = sizeof buf - 1;
    DWORD w; WriteFile(h, buf, n, &w, 0);
}

void logf(const char* f, ...) {
    char t[4000]; va_list ap; va_start(ap, f); fmt_v(t, sizeof t, f, ap); va_end(ap);
    if (g_log == INVALID_HANDLE_VALUE) return;
    EnterCriticalSection(&g_logCs);
    write_line(g_log, t);
    LeaveCriticalSection(&g_logCs);
}

// Protokolldatei je Thema, mit Zeitstempel des Starts im Namen
#define MAXPROT 8
static struct { char name[32]; HANDLE h; } g_prot[MAXPROT];
void prot_write(const char* file, const char* f, ...) {
    if (!S.devlog) return;
    char t[4000]; va_list ap; va_start(ap, f); fmt_v(t, sizeof t, f, ap); va_end(ap);
    EnterCriticalSection(&g_logCs);
    HANDLE h = INVALID_HANDLE_VALUE; int i;
    for (i = 0; i < MAXPROT && g_prot[i].name[0]; i++) if (str_eq(g_prot[i].name, file)) { h = g_prot[i].h; break; }
    if (h == INVALID_HANDLE_VALUE && i < MAXPROT && !g_prot[i].name[0]) {
        char fn[96]; fmt(fn, sizeof fn, "\\%s_%s.txt", file, g_stamp);
        wchar wfn[96]; u8_to_w(fn, wfn, 96);
        wchar p[400]; wcpy(p, g_protDir); wcat(p, wfn);
        h = CreateFileW(p, GENERIC_WRITE, FILE_SHARE_READ, 0, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
        if (h != INVALID_HANDLE_VALUE) { DWORD w; WriteFile(h, "\xEF\xBB\xBF", 3, &w, 0); }
        str_cpy(g_prot[i].name, 32, file); g_prot[i].h = h;
    }
    if (h != INVALID_HANDLE_VALUE) write_line(h, t);
    LeaveCriticalSection(&g_logCs);
}
