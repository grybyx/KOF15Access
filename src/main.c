// KOFAccess - Einstieg: XInput-Proxy, Arbeitsthread, Spielthread-Takt
#include "ue.h"

int g_de = 1;
char g_gameLang[16];
int g_gameLcid;
static HMODULE g_self;
extern HMODULE g_xinputReal;
static u64 g_wndSeenT;
static int g_ueTried;
static int g_uiInit;

// ---------------------------------------------------------------- Sprache
static const struct { const char* c; int lcid; } g_cultures[] = {
    { "de", 0x407 }, { "ger", 0x407 }, { "deu", 0x407 }, { "en", 0x409 }, { "eng", 0x409 }, { "ja", 0x411 }, { "zh-hans", 0x804 }, { "zh-cn", 0x804 }, { "zh-hant", 0x404 }, { "zh-tw", 0x404 }, { "zh", 0x804 },
    { "ko", 0x412 }, { "fr", 0x40C }, { "it", 0x410 }, { "es-mx", 0x80A }, { "es-419", 0x80A }, { "es", 0xC0A }, { "pt-br", 0x416 }, { "pt", 0x416 }, { "ar", 0x401 }, { "ru", 0x419 }, { "th", 0x41E },
};
int mod_lcid(void) { return g_de ? 0x407 : 0x409; }
static int g_langFromFile;    // Sprache stammt aus einer Datei (vor dem Spielstart), nicht vom Spiel selbst
void lang_update(const char* culture) {
    if (culture && culture[0]) {
        char c[16]; str_cpy(c, sizeof c, culture);
        for (char* p = c; *p; p++) if (*p >= 'A' && *p <= 'Z') *p += 32;
        int lcid = 0;
        for (unsigned i = 0; i < sizeof g_cultures / sizeof g_cultures[0]; i++) if (str_istarts(c, g_cultures[i].c)) { lcid = g_cultures[i].lcid; break; }
        if (lcid && lcid != g_gameLcid) {
            str_cpy(g_gameLang, sizeof g_gameLang, c);
            g_gameLcid = lcid;
            logf("Spielsprache: %s (%x)", c, lcid);
            speech_config();
        }
        // für den nächsten Start merken (Erststart-Menü läuft, bevor das Spiel seine Sprache meldet)
        static char saved[32];
        if (lcid && !g_langFromFile && !str_eq(saved, c)) { str_cpy(saved, sizeof saved, c); char old[32]; if (!settings_get_str("gamelang", old, sizeof old) || !str_eq(old, c)) settings_set_str("gamelang", c); }
    }
    int de;
    if (S.lang == 1) de = 1; else if (S.lang == 2) de = 0;
    else if (g_gameLcid) de = (g_gameLcid & 0x3FF) == 7;
    else de = (GetUserDefaultUILanguage() & 0x3FF) == 7;
    g_de = de;
}

static void* g_kilCdo; static void* g_kilFn;
static u64 g_langCheckT;
static void check_game_language(void) {
    if (!g_kilFn) {
        void* c = ue_find_class("KismetInternationalizationLibrary");
        if (!c) return;
        g_kilFn = ue_func(c, "GetCurrentLanguage");
        if (!g_kilFn) g_kilFn = ue_func(c, "GetCurrentCulture");
        g_kilCdo = ue_cdo(c);
        if (!g_kilFn || !g_kilCdo) { g_kilFn = 0; return; }
    }
    u8 p[32]; memset(p, 0, sizeof p);
    ue_call(g_kilCdo, g_kilFn, p);
    char c[32]; ue_fstr(p, c, sizeof c);    // FString bleibt bestehen (kleines Leck, selten)
    if (c[0]) { g_langFromFile = 0; lang_update(c); }
}

// ---------------------------------------------------------------- Aufträge an den Spielthread
static CRITICAL_SECTION g_reqCs; static int g_reqs[32]; static int g_nreq;
void request(int r) { EnterCriticalSection(&g_reqCs); if (g_nreq < 32) g_reqs[g_nreq++] = r; LeaveCriticalSection(&g_reqCs); }
void ui_dump(void);
int battle_online(void);

static void* g_pauseFn; static void* g_isPausedFn; static void* g_gsCdo; static int g_weePaused;
static void set_pause(int on) {
    if (!S.pausegame) return;
    if (!g_pauseFn) {
        void* c = ue_find_class("GameplayStatics");
        if (!c) return;
        g_pauseFn = ue_func(c, "SetGamePaused"); g_isPausedFn = ue_func(c, "IsGamePaused"); g_gsCdo = ue_cdo(c);
    }
    if (!g_pauseFn || !g_gsCdo) return;
    void* ctx = ue_first_instance(ue_find_class("PlayerController"));
    if (!ctx) return;
    if (on) {
        if (!battle_active() || battle_online()) return;
        u8 q[16]; memset(q, 0, sizeof q); *(void**)q = ctx;
        if (g_isPausedFn) { ue_call(g_gsCdo, g_isPausedFn, q); if (q[8]) return; }
        u8 p[16]; memset(p, 0, sizeof p); *(void**)p = ctx; p[8] = 1;
        ue_call(g_gsCdo, g_pauseFn, p);
        g_weePaused = 1; logf("Spiel pausiert");
    } else if (g_weePaused) {
        u8 p[16]; memset(p, 0, sizeof p); *(void**)p = ctx; p[8] = 0;
        ue_call(g_gsCdo, g_pauseFn, p);
        g_weePaused = 0; logf("Pause aufgehoben");
    }
}

static void run_requests(void) {
    int r[32], n;
    EnterCriticalSection(&g_reqCs); n = g_nreq; memcpy(r, g_reqs, n * sizeof(int)); g_nreq = 0; LeaveCriticalSection(&g_reqCs);
    for (int i = 0; i < n; i++) {
        switch (r[i]) {
        case REQ_STATUS: battle_status(); break;
        case REQ_POSITION: battle_position(); break;
        case REQ_READSCREEN: ui_read_screen(); break;
        case REQ_REPEATSEL: ui_repeat_selection(); break;
        case REQ_PAUSE: set_pause(1); break;
        case REQ_UNPAUSE: set_pause(0); break;
        case REQ_DUMPUI: ui_dump(); break;
        case REQ_TONETEST: battle_tone_test(); break;
        }
    }
}

// ---------------------------------------------------------------- Spielthread
static u64 g_lastTick;
static void tick_body(void* a, void* b, void* c) {
    (void)a; (void)b; (void)c;
    u64 now = now_ms();
    if (!g_ueReady) {
        if (g_ueTried || now - g_wndSeenT < 3000) return;
        g_ueTried = 1;
        if (!ue_init()) { say(L("KOFAccess: Spiel-Engine nicht erkannt. Nur Mod-Menü verfügbar.", "KOFAccess: game engine not recognized. Only the mod menu is available."), SAY_QUEUE); return; }
    }
    if (!g_uiInit) { g_uiInit = 1; ui_init(); check_game_language(); g_langCheckT = now; }
    if (now - g_langCheckT > 5000) { g_langCheckT = now; check_game_language(); }
    run_requests();
    ui_tick();
    battle_tick();
}
static int g_tickFaults;
void game_tick(void) {
    u64 now = now_ms();
    if (now - g_lastTick < 25) return;
    g_lastTick = now;
    if (!g_wndSeenT) g_wndSeenT = now;
    // Ausnahmen beim Szenenwechsel sind harmlos; bei Häufung 10 s Pause statt dauerhaftem Abschalten
    static u64 faultWindow, pauseUntil;
    if (now < pauseUntil) return;
    if (now - faultWindow > 60000) { faultWindow = now; g_tickFaults = 0; }
    if (g_tickFaults > 40) { pauseUntil = now + 10000; g_tickFaults = 0; logf("Zu viele Ausnahmen, Auswertung 10 s angehalten"); return; }
    if (guarded_call((void*)tick_body, 0, 0, 0)) {
        g_inOwnCall = 0;
        g_tickFaults++;
        logf("Takt abgebrochen (Fehler %d)", g_tickFaults);
    }
}

// Tastaturnachrichten an das Spiel filtern
int msg_filter(MSG* m) {
    UINT k = m->message;
    if (k == WM_KEYDOWN || k == WM_KEYUP || k == WM_SYSKEYDOWN || k == WM_SYSKEYUP || k == WM_CHAR || k == WM_SYSCHAR) {
        int vk = (int)m->wParam;
        if ((k == WM_SYSKEYDOWN || k == WM_SYSKEYUP || k == WM_SYSCHAR) && (m->lParam & (1 << 29))) return 0;   // Alt-Kombinationen (Alt+F4, Alt+Tab) nie sperren
        if (g_menuOpen || (vk >= VK_F1 && vk <= VK_F1 + 11 && k != WM_CHAR)) { m->message = WM_NULL; return 1; }
    }
    return 0;
}

// ---------------------------------------------------------------- Einrichtungsfenster beim Erststart
static LRESULT WINAPI setup_wndproc(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (m == WM_SYSCOMMAND && (w & 0xFFF0) == SC_KEYMENU) return 0;
    if (m == WM_CLOSE) return 0;
    return DefWindowProcW(h, m, w, l);
}
static void bring_front(HWND h) {
    HWND fg = GetForegroundWindow();
    DWORD ft = fg ? GetWindowThreadProcessId(fg, 0) : 0, me = GetCurrentThreadId();
    if (ft && ft != me) AttachThreadInput(me, ft, TRUE);
    ShowWindow(h, SW_SHOW); BringWindowToTop(h); SetForegroundWindow(h); SetActiveWindow(h); SetFocus(h);
    if (ft && ft != me) AttachThreadInput(me, ft, FALSE);
    if (GetForegroundWindow() != h) { keybd_event(VK_MENU, 0, 0, 0); keybd_event(VK_MENU, 0, KEYEVENTF_KEYUP, 0); SetForegroundWindow(h); }
}
// Einrichtungsfenster im Arbeitsthread: bekommt den Fokus, damit Tastatur und Controller (auch Steam Input) ankommen
static void setup_run_in_worker(void) {
    WNDCLASSEXW wc; memset(&wc, 0, sizeof wc);
    wc.cbSize = sizeof wc; wc.lpfnWndProc = setup_wndproc; wc.hInstance = g_self; wc.lpszClassName = L"KOFAccessSetup";
    wc.hCursor = LoadCursorW(0, (const wchar*)(u64)32512); wc.hbrBackground = (HBRUSH)(u64)(1 + 5);
    RegisterClassExW(&wc);
    HWND h = CreateWindowExW(WS_EX_TOPMOST, L"KOFAccessSetup", L"KOFAccess Einrichtung / Setup", WS_OVERLAPPEDWINDOW | WS_VISIBLE, 100, 100, 800, 500, 0, 0, g_self, 0);
    if (!h) logf("Einrichtungsfenster fehlgeschlagen %u", GetLastError());
    else bring_front(h);
    menu_open(1);
    u64 lastFront = now_ms();
    while (g_setupPending) {
        MSG m;
        while (PeekMessageW(&m, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageW(&m); }
        if (h && now_ms() - lastFront > 1500 && GetForegroundWindow() != h) { bring_front(h); lastFront = now_ms(); }
        input_poll();
        menu_tick();
        Sleep(15);
    }
    if (h) DestroyWindow(h);
    { MSG m; while (PeekMessageW(&m, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageW(&m); } }
    logf("Einrichtung beendet");
}
// vom CreateWindowExW-Hook (Hauptthread): Spielfenster erst nach der Einrichtung
int setup_window_run(void) {
    while (g_setupPending) Sleep(50);
    return 1;
}

// ---------------------------------------------------------------- Spielsprache vor dem Spielstart
// 1. zuletzt vom Spiel gemeldete Sprache (KOFAccess.ini, gamelang)
// 2. Unreal-Einstellung [Internationalization] Culture= in GameUserSettings.ini
// 3. Steam-Sprache des Spiels: "language" in steamapps\appmanifest_1498570.acf
static int read_small_file(const wchar* path, char* buf, int cap) {
    HANDLE h = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, 0, OPEN_EXISTING, 0, 0);
    if (h == INVALID_HANDLE_VALUE) return 0;
    DWORD rd = 0; ReadFile(h, buf, cap - 1, &rd, 0); CloseHandle(h); buf[rd] = 0;
    // UTF-16 (Unreal schreibt Ini-Dateien manchmal so) -> einfache Umwandlung der ASCII-Zeichen
    if (rd >= 2 && (u8)buf[0] == 0xFF && (u8)buf[1] == 0xFE) { int o = 0; for (DWORD i = 2; i + 1 < rd; i += 2) buf[o++] = buf[i]; buf[o] = 0; }
    return 1;
}
// Wert nach "key" (z. B. Culture= oder "language") lesen
int lang_value_after(const char* text, const char* key, char* out, int cap) {
    out[0] = 0;
    const char* p = text; int kl = str_len(key);
    while (*p) {
        if (str_istarts(p, key)) {
            p += kl;
            while (*p == ' ' || *p == '\t' || *p == '"' || *p == '=') p++;
            int n = 0; while (*p && *p != '"' && *p != '\r' && *p != '\n' && n < cap - 1) out[n++] = *p++;
            out[n] = 0;
            return n > 0;
        }
        p++;
    }
    return 0;
}
// Steam-Sprachnamen in Kulturkürzel
const char* steam_lang_culture(const char* s) {
    static const struct { const char* s; const char* c; } m[] = {
        { "german", "de" }, { "english", "en" }, { "japanese", "ja" }, { "schinese", "zh-hans" }, { "tchinese", "zh-hant" }, { "koreana", "ko" },
        { "french", "fr" }, { "italian", "it" }, { "latam", "es-mx" }, { "spanish", "es" }, { "brazilian", "pt-br" }, { "portuguese", "pt" },
        { "arabic", "ar" }, { "russian", "ru" }, { "thai", "th" } };
    for (unsigned i = 0; i < sizeof m / sizeof m[0]; i++) if (str_ieq(s, m[i].s)) return m[i].c;
    return 0;
}
static void prestart_language(void) {
    char c[64]; static char buf[65536];
    if (settings_get_str("gamelang", c, sizeof c) && c[0]) { g_langFromFile = 1; lang_update(c); logf("Spielsprache vom letzten Start: %s", c); return; }
    wchar p[400]; wchar la[260]; la[0] = 0;
    GetEnvironmentVariableW(L"LOCALAPPDATA", la, 260);
    const wchar* sub[] = { L"\\KOFXV\\Saved\\Config\\WindowsNoEditor\\GameUserSettings.ini", L"\\KOFXV\\Saved\\Config\\WindowsNoEditor\\Game.ini" };
    for (int i = 0; i < 2 && la[0]; i++) {
        int n = 0; for (const wchar* s = la; *s && n < 300; s++) p[n++] = *s;
        for (const wchar* s = sub[i]; *s && n < 399; s++) p[n++] = *s; p[n] = 0;
        if (read_small_file(p, buf, sizeof buf) && lang_value_after(buf, "Culture=", c, sizeof c)) {
            g_langFromFile = 1; lang_update(c); logf("Spielsprache aus Unreal-Einstellungen: %s", c); return;
        }
    }
    // Spielordner ...\steamapps\common\THE KING OF FIGHTERS XV\KOFXV\Binaries\Win64 -> ...\steamapps
    int n = wstr_len(g_dllDir); for (int i = 0; i <= n; i++) p[i] = g_dllDir[i];
    for (int up = 0; up < 5; up++) { while (n > 0 && p[n - 1] != '\\') n--; if (n > 0) n--; p[n] = 0; }
    const wchar* man = L"\\appmanifest_1498570.acf";
    int m = n; for (const wchar* s = man; *s && m < 399; s++) p[m++] = *s; p[m] = 0;
    if (read_small_file(p, buf, sizeof buf) && lang_value_after(buf, "\"language\"", c, sizeof c)) {
        const char* cu = steam_lang_culture(c);
        if (cu) { g_langFromFile = 1; lang_update(cu); logf("Spielsprache aus Steam: %s (%s)", c, cu); return; }
    }
    logf("Spielsprache vor dem Start unbekannt, Mod-Sprache nach Windows");
}

// ---------------------------------------------------------------- Arbeitsthread
static DWORD WINAPI worker(void* p) {
    (void)p;
    CoInitializeEx(0, 2 | 4);     // für ShellExecute (Browser-Links im Mod-Menü)
    prestart_language();
    lang_update(0);
    speech_init();
    input_init();
    logf("KOFAccess %s gestartet, Daten in %S", MOD_VERSION, g_dataDir);
    if (g_setupPending) setup_run_in_worker();
    else sayf(SAY_QUEUE, L("KOFAccess %s geladen. F11 öffnet das Mod-Menü.", "KOFAccess %s loaded. F11 opens the mod menu."), MOD_VERSION);
    int ctrlOnly = 0;
    for (;;) {
        input_poll();
        if (pad_any_pressed() && S.padstop && (S.padstop == 2 || g_menuOpen || !battle_active())) speech_stop_user();
        if (g_menuOpen) { menu_tick(); Sleep(15); continue; }
        int shift = key_down(VK_SHIFT), ctrl = key_down(VK_CONTROL);
        if (key_pressed(VK_CONTROL)) { speech_stop_user(); ctrlOnly = 1; }
        (void)ctrlOnly;
        if (key_pressed(VK_F1)) say(L("KOFAccess Tasten: F2 Bildschirm vorlesen. F3 Auswahl wiederholen. F4 Gegnerposition. F5 Kampfstatus. F6 Töne vorhören. F7 Sprechtempo, mit Umschalt langsamer. F8 Ortung an oder aus. F9 letzte Ansage. F10 oder Steuerung: Sprache stoppen. F11 Mod-Menü. Controller: rechten Stick drücken Status, linken Stick drücken Position, Ansicht plus rechter Stick Mod-Menü.",
                                      "KOFAccess keys: F2 read screen. F3 repeat selection. F4 opponent position. F5 battle status. F6 preview tones. F7 speech rate, with Shift slower. F8 locator on or off. F9 last announcement. F10 or Control: stop speech. F11 mod menu. Controller: click right stick status, click left stick position, View plus right stick mod menu."), SAY_INTERRUPT | SAY_NOREPEAT);
        if (key_pressed(VK_F1 + 1)) request(REQ_READSCREEN);
        if (key_pressed(VK_F1 + 2)) request(REQ_REPEATSEL);
        if (key_pressed(VK_F1 + 3)) request(REQ_POSITION);
        if (key_pressed(VK_F1 + 4)) request(REQ_STATUS);
        if (key_pressed(VK_F1 + 5)) request(REQ_TONETEST);
        if (key_pressed(VK_F1 + 6)) speech_rate(shift ? -1 : 1);
        if (key_pressed(VK_F1 + 7)) { S.locator = !S.locator; say(S.locator ? L("Ortung an", "Locator on") : L("Ortung aus", "Locator off"), SAY_INTERRUPT | SAY_NOREPEAT); settings_save(); }
        if (key_pressed(VK_F1 + 8)) speech_repeat();
        if (key_pressed(VK_F1 + 9)) speech_stop();
        if (key_pressed(VK_F1 + 10)) menu_open(0);
        if (key_pressed(VK_F1 + 11) && ctrl) request(REQ_DUMPUI);
        if (pad_down(XINPUT_GAMEPAD_BACK) && pad_pressed(XINPUT_GAMEPAD_RIGHT_THUMB)) { if (S.pad_menu) menu_open(0); }
        else {
            if (pad_pressed(XINPUT_GAMEPAD_RIGHT_THUMB) && S.pad_status) request(REQ_STATUS);
            if (pad_pressed(XINPUT_GAMEPAD_LEFT_THUMB) && S.pad_position) request(REQ_POSITION);
        }
        pad_pressed(0xFFFF);
        Sleep(15);
    }
    return 0;
}

// ---------------------------------------------------------------- XInput-Proxy
static void* real_fn(const char* name) {
    if (!g_xinputReal) input_init();
    return g_xinputReal ? GetProcAddress(g_xinputReal, name) : 0;
}
static void* real_ord(int ord) {
    if (!g_xinputReal) input_init();
    return g_xinputReal ? GetProcAddress(g_xinputReal, (const char*)(u64)ord) : 0;
}
DWORD WINAPI XInputGetState(DWORD i, XINPUT_STATE* s) {
    if (!real_XInputGetState) input_init();
    if (!real_XInputGetState) return 1167;
    DWORD r = real_XInputGetState(i, s);
    if (r == 0 && g_menuOpen && s) { DWORD pk = s->dwPacketNumber; memset(s, 0, sizeof *s); s->dwPacketNumber = pk; }
    return r;
}
DWORD WINAPI XInputSetState(DWORD i, void* v) { DWORD(WINAPI * f)(DWORD, void*) = (DWORD(WINAPI*)(DWORD, void*))real_fn("XInputSetState"); return f ? f(i, v) : 1167; }
DWORD WINAPI XInputGetCapabilities(DWORD i, DWORD fl, void* c) { DWORD(WINAPI * f)(DWORD, DWORD, void*) = (DWORD(WINAPI*)(DWORD, DWORD, void*))real_fn("XInputGetCapabilities"); return f ? f(i, fl, c) : 1167; }
void WINAPI XInputEnable(BOOL e) { void(WINAPI * f)(BOOL) = (void(WINAPI*)(BOOL))real_fn("XInputEnable"); if (f) f(e); }
DWORD WINAPI XInputGetDSoundAudioDeviceGuids(DWORD i, void* a, void* b) { DWORD(WINAPI * f)(DWORD, void*, void*) = (DWORD(WINAPI*)(DWORD, void*, void*))real_fn("XInputGetDSoundAudioDeviceGuids"); return f ? f(i, a, b) : 1167; }
DWORD WINAPI XInputGetBatteryInformation(DWORD i, BYTE t, void* b) { DWORD(WINAPI * f)(DWORD, BYTE, void*) = (DWORD(WINAPI*)(DWORD, BYTE, void*))real_fn("XInputGetBatteryInformation"); return f ? f(i, t, b) : 1167; }
DWORD WINAPI XInputGetKeystroke(DWORD i, DWORD r, void* k) { DWORD(WINAPI * f)(DWORD, DWORD, void*) = (DWORD(WINAPI*)(DWORD, DWORD, void*))real_fn("XInputGetKeystroke"); return f ? f(i, r, k) : 1167; }
DWORD WINAPI XInputGetStateEx(DWORD i, XINPUT_STATE* s) {
    DWORD(WINAPI * f)(DWORD, XINPUT_STATE*) = (DWORD(WINAPI*)(DWORD, XINPUT_STATE*))real_ord(100);
    if (!f) return XInputGetState(i, s);
    DWORD r = f(i, s);
    if (r == 0 && g_menuOpen && s) { DWORD pk = s->dwPacketNumber; memset(s, 0, sizeof *s); s->dwPacketNumber = pk; }
    return r;
}
DWORD WINAPI XInputWaitForGuideButton(DWORD i, DWORD fl, void* l) { DWORD(WINAPI * f)(DWORD, DWORD, void*) = (DWORD(WINAPI*)(DWORD, DWORD, void*))real_ord(101); return f ? f(i, fl, l) : 1167; }
DWORD WINAPI XInputCancelGuideButtonWait(DWORD i) { DWORD(WINAPI * f)(DWORD) = (DWORD(WINAPI*)(DWORD))real_ord(102); return f ? f(i) : 1167; }
DWORD WINAPI XInputPowerOffController(DWORD i) { DWORD(WINAPI * f)(DWORD) = (DWORD(WINAPI*)(DWORD))real_ord(103); return f ? f(i) : 1167; }

// ---------------------------------------------------------------- DllMain
BOOL WINAPI DllMain(HMODULE h, DWORD reason, void* r) {
    (void)r;
    if (reason == 1) {
        g_self = h;
        DisableThreadLibraryCalls(h);
        // Nur im Spielprozess aktiv werden (nicht z. B. im CrashReportClient)
        wchar exe[260]; GetModuleFileNameW(0, exe, 260);
        char ex[260]; w_to_u8(exe, -1, ex, sizeof ex);
        if (!str_has_i(ex, "KOFXV")) return TRUE;
        paths_init(h);
        settings_load();
        log_init();
        logf("KOFAccess %s, Prozess %s", MOD_VERSION, ex);
        InitializeCriticalSection(&g_reqCs);
        speech_preinit();
        veh_install();
        hooks_install_iat();
        g_setupPending = (!S.setupdone || S.showmenu || S.menuversion < MENU_VERSION);
        CreateThread(0, 0, worker, 0, 0, 0);
    } else if (reason == 0) {
        speech_shutdown();
    }
    return TRUE;
}
