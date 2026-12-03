// Tastatur und Controller
#include "mod.h"

volatile int g_menuOpen;
DWORD (WINAPI *real_XInputGetState)(DWORD, XINPUT_STATE*);
HMODULE g_xinputReal;

static u8 g_kdown[256], g_kprev[256], g_kedge[256];
static u16 g_pad, g_padPrev, g_padEdge;
static i16 g_lx, g_ly;
static int g_padConnected;
static int g_padAnyEdge; static u8 g_trigPrev;
static u64 g_dirNext; static int g_dirHeldX, g_dirHeldY; static int g_dirFirst;

int game_has_focus(void) {
    HWND f = GetForegroundWindow(); if (!f) return 0;
    DWORD pid = 0; GetWindowThreadProcessId(f, &pid);
    return pid == GetCurrentProcessId();
}

static const u8 g_keys[] = { VK_BACK, VK_TAB, VK_RETURN, VK_SHIFT, VK_CONTROL, VK_ESCAPE, VK_SPACE, VK_PRIOR, VK_NEXT, VK_END, VK_HOME,
    VK_LEFT, VK_UP, VK_RIGHT, VK_DOWN, 0x70, 0x71, 0x72, 0x73, 0x74, 0x75, 0x76, 0x77, 0x78, 0x79, 0x7A, 0x7B, VK_LCONTROL, VK_RCONTROL, VK_MENU };

void input_poll(void) {
    int focus = game_has_focus();
    memcpy(g_kprev, g_kdown, 256);
    for (unsigned i = 0; i < sizeof g_keys; i++) {
        int vk = g_keys[i];
        g_kdown[vk] = focus && (GetAsyncKeyState(vk) & 0x8000) ? 1 : 0;
        if (g_kdown[vk] && !g_kprev[vk]) g_kedge[vk] = 1;
    }
    g_padPrev = g_pad;
    u16 b = 0; i16 lx = 0, ly = 0; int conn = 0;
    if (real_XInputGetState && focus) {
        for (DWORD i = 0; i < 4; i++) {
            XINPUT_STATE st; memset(&st, 0, sizeof st);
            if (real_XInputGetState(i, &st) == 0) {
                conn = 1; b |= st.Gamepad.wButtons;
                if ((st.Gamepad.sThumbLX > 16000 || st.Gamepad.sThumbLX < -16000 || st.Gamepad.sThumbLY > 16000 || st.Gamepad.sThumbLY < -16000) && !lx && !ly) { lx = st.Gamepad.sThumbLX; ly = st.Gamepad.sThumbLY; }
            }
        }
    }
    g_padConnected = conn;
    g_pad = b; g_lx = lx; g_ly = ly;
    g_padEdge |= (u16)(g_pad & ~g_padPrev);
    if (g_pad & ~g_padPrev) g_padAnyEdge = 1;
    // Schultertasten hinten (Trigger) zaehlen auch als Taste
    u8 trig = 0;
    if (real_XInputGetState && focus) for (DWORD i = 0; i < 4; i++) { XINPUT_STATE st; memset(&st, 0, sizeof st); if (real_XInputGetState(i, &st) == 0) { if (st.Gamepad.bLeftTrigger > 100) trig |= 1; if (st.Gamepad.bRightTrigger > 100) trig |= 2; } }
    if (trig & ~g_trigPrev) g_padAnyEdge = 1;
    g_trigPrev = trig;
}

int key_pressed(int vk) { if (g_kedge[vk]) { g_kedge[vk] = 0; return 1; } return 0; }
int key_down(int vk) { return g_kdown[vk]; }
int pad_pressed(u16 m) { if (g_padEdge & m) { g_padEdge &= ~m; return 1; } return 0; }
int pad_down(u16 m) { return (g_pad & m) == m; }
int pad_any_connected(void) { return g_padConnected; }
int pad_any_pressed(void) { int r = g_padAnyEdge; g_padAnyEdge = 0; return r; }

// Richtung aus Steuerkreuz oder linkem Stick, mit Wiederholung beim Halten
int pad_dir_pressed(int* dx, int* dy) {
    int x = 0, y = 0;
    if (g_pad & XINPUT_GAMEPAD_DPAD_UP) y = -1; else if (g_pad & XINPUT_GAMEPAD_DPAD_DOWN) y = 1;
    if (g_pad & XINPUT_GAMEPAD_DPAD_LEFT) x = -1; else if (g_pad & XINPUT_GAMEPAD_DPAD_RIGHT) x = 1;
    if (!x && !y) {
        if (g_ly > 20000) y = -1; else if (g_ly < -20000) y = 1;
        else if (g_lx > 20000) x = 1; else if (g_lx < -20000) x = -1;
    }
    if (y) x = 0;
    u64 t = now_ms();
    if (!x && !y) { g_dirHeldX = g_dirHeldY = 0; return 0; }
    if (x != g_dirHeldX || y != g_dirHeldY) { g_dirHeldX = x; g_dirHeldY = y; g_dirNext = t + 450; g_dirFirst = 1; *dx = x; *dy = y; return 1; }
    if (t >= g_dirNext) { g_dirNext = t + 110; *dx = x; *dy = y; return 1; }
    return 0;
}

void input_init(void) {
    if (g_xinputReal) return;
    wchar p[300]; UINT n = GetSystemDirectoryW(p, 260);
    const wchar* names[] = { L"\\xinput1_3.dll", L"\\xinput1_4.dll", L"\\xinput9_1_0.dll" };
    for (int i = 0; i < 3 && !real_XInputGetState; i++) {
        int k = n; for (const wchar* s = names[i]; *s; s++) p[k++] = *s; p[k] = 0;
        HMODULE h = LoadLibraryW(p);
        if (h) {
            g_xinputReal = h;
            real_XInputGetState = (DWORD(WINAPI*)(DWORD, XINPUT_STATE*))GetProcAddress(h, "XInputGetState");
            if (real_XInputGetState) logf("XInput geladen: %S", p);
        }
    }
    if (!real_XInputGetState) logf("Kein XInput gefunden");
}
