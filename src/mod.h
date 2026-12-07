// KOFAccess - gemeinsame Deklarationen
#pragma once
#include "win.h"

#define MOD_VERSION "0.1.8"
#define MOD_NAME "KOFAccess"
#define MENU_VERSION 4

typedef __builtin_va_list va_list;
#define va_start(v, l) __builtin_va_start(v, l)
#define va_end(v) __builtin_va_end(v)
#define va_arg(v, t) __builtin_va_arg(v, t)

// rt.c
void* mem_alloc(size_t n); void mem_free(void* p); void* mem_realloc(void* p, size_t n);
void* memset(void*, int, size_t); void* memcpy(void*, const void*, size_t); void* memmove(void*, const void*, size_t); int memcmp(const void*, const void*, size_t);
int str_len(const char*); int wstr_len(const wchar*); int str_cmp(const char*, const char*); int str_eq(const char*, const char*); int str_ieq(const char*, const char*);
int str_starts(const char*, const char*); int str_istarts(const char*, const char*); int str_ends(const char*, const char*); int str_iends(const char*, const char*);
int str_find_i(const char*, const char*); int str_has_i(const char*, const char*);
void str_cpy(char*, int, const char*); void str_cat(char*, int, const char*); char* str_dup(const char*); u32 str_hash(const char*);
int w_to_u8(const wchar*, int, char*, int); int u8_to_w(const char*, wchar*, int);
int fmt_v(char*, int, const char*, va_list); int fmt(char*, int, const char*, ...);
void fmt_dec(char* out, int cap, float v, int de);
typedef struct { char* p; int n, cap; } SB;
void sb_add(SB*, const char*); void sb_addf(SB*, const char*, ...); void sb_clear(SB*); void sb_free(SB*); const char* sb_str(SB*);
void str_clean(char*); int str_is_number(const char*); int str_has_letter(const char*); int atoi_s(const char*);
u64 now_ms(void);

// log.c
extern wchar g_dllDir[260], g_modDir[260], g_dataDir[260], g_protDir[260];
void log_init(void);
void logf(const char* f, ...);
void prot_write(const char* file, const char* f, ...);   // Protokolle/<file>
void paths_init(HMODULE self);

// settings (menu.c)
typedef struct {
    int menus, screentexts, helptexts, subtitles, cmdlist;
    int locator, locvol, locpitch, sideswitch, crouchtone, jumptone, hittones, healthwarn, lowpulse, powerinfo, stuninfo, comboinfo, combomin, roundinfo, timewarn, distcall;
    int lang;            // 0 auto, 1 de, 2 en
    char voice_de[128], voice_en[128], voice_game[128];
    int rate, volume, tonevol, duckspeech, ducktones, ducklevel;
    int myside;          // 0 auto, 1 P1, 2 P2
    int btnnames;        // 0 beschreibend, 1 A/B/C/D
    int pad_status, pad_position, pad_menu, padstop;
    int showmenu, devlog, pausegame;
    int setupdone;
    int menuversion;
} Settings;
extern Settings S;
void settings_load(void);
void settings_save(void);
int settings_get_str(const char* key, char* out, int cap);
void settings_set_str(const char* key, const char* val);

// Sprache
extern int g_de;          // Mod-Sprache Deutsch?
extern char g_gameLang[16];  // z. B. "de", "en"
extern int g_gameLcid;       // z. B. 0x407
int mod_lcid(void);
void lang_update(const char* culture);
#define L(de, en) (g_de ? (de) : (en))

// speech.c
#define SAY_INTERRUPT 1
#define SAY_QUEUE 2
#define SAY_GAMELANG 4   // Text aus dem Spiel: Stimme der Spielsprache
#define SAY_NOREPEAT 8   // nicht als "letzte Ansage" merken
void speech_preinit(void);
void speech_init(void);
void speech_shutdown(void);
void say(const char* text, int flags);
void sayf(int flags, const char* f, ...);
void speech_stop(void);
void speech_stop_user(void);      // Unterbrechung durch Tastendruck (nicht direkt nach neuer Ansage)
void speech_config(void);
void speech_rate(int delta);
void speech_repeat(void);
void tone(float freq, int ms, float pan, float vol, int wave, float endfreq, int delay);
extern char g_lastSpoken[1024];

// input.c
extern volatile int g_menuOpen;     // Mod-Menue offen: Spiel-Eingaben sperren
void input_init(void);
void input_poll(void);               // vom Arbeitsthread
int key_pressed(int vk);             // Flanke
int key_down(int vk);
int pad_pressed(u16 mask);
int pad_down(u16 mask);
int pad_any_connected(void);
int pad_any_pressed(void);              // irgendeine Controller-Taste neu gedrueckt
int pad_dir_pressed(int* dx, int* dy);   // Steuerkreuz/Stick mit Wiederholung
int game_has_focus(void);
extern DWORD (WINAPI *real_XInputGetState)(DWORD, XINPUT_STATE*);

// hooks.c
extern DWORD g_gameThread;
extern HWND g_gameWnd;
void hooks_install_iat(void);
int hook_inline(void* target, int len, void* detour, void** tramp);
int guarded_call(void* fn, void* a1, void* a2, void* a3);
u64 probe_read64(const void* p, int* ok);   // liest 8 Byte, ok = 0 bei ungültigem Speicher
void veh_install(void);
extern volatile int g_faults;

// ue.c
int ue_init(void);
extern int g_ueReady;

// ui.c / battle.c / menu.c
void ui_init(void);
void ui_tick(void);
void ui_key(int vk);
void ui_read_screen(void);
void ui_repeat_selection(void);
void battle_tick(void);
void battle_status(void);
void battle_position(void);
void battle_tone_test(void);
int battle_active(void);
void battle_signal(int what);        // 1 Kampfbeginn (Go), 2 Rundenende
void menu_open(int firstStart);
void menu_tick(void);
void menu_close(int save);
extern volatile int g_setupPending;

// Arbeitsauftraege an den Spielthread
#define REQ_STATUS 1
#define REQ_POSITION 2
#define REQ_READSCREEN 3
#define REQ_REPEATSEL 4
#define REQ_PAUSE 5
#define REQ_UNPAUSE 6
#define REQ_DUMPUI 7
#define REQ_TONETEST 8
void request(int r);
