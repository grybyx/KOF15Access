// Einstellungen und gesprochenes Mod-Menü
#include "mod.h"

Settings S;
volatile int g_setupPending;


enum { T_TOGGLE, T_NUM, T_CHOICE, T_VOICE, T_ACTION, T_HEAD };
typedef struct {
    const char* key; int type; int* val; int min, max, step;
    const char* de; const char* en; const char* hde; const char* hen;
    const char* chde; const char* chen;   // Auswahl: durch | getrennt
    char* sval; int voiceLang;             // Stimme
} Item;

#define A_SAVE 1
#define A_DISCARD 2
#define A_TONETEST 3
#define A_DEFAULTS 4
#define A_DONATE 5
#define A_GRYBYX 6
static int a_save = A_SAVE, a_discard = A_DISCARD, a_tone = A_TONETEST, a_def = A_DEFAULTS, a_donate = A_DONATE, a_grybyx = A_GRYBYX, dummy;

static Item g_items[] = {
    { "", T_ACTION, &a_save, 0, 0, 0, "Speichern und schließen", "Save and close", "Speichert alle Einstellungen und kehrt ins Spiel zurück. Taste F11 macht dasselbe.", "Saves all settings and returns to the game. F11 does the same." },
    { "", T_HEAD, &dummy, 0, 0, 0, "Menüs und Texte", "Menus and texts" },
    { "menus", T_TOGGLE, &S.menus, 0, 1, 1, "Menüauswahl vorlesen", "Read menu selection", "Sagt bei jeder Bewegung im Menü den gewählten Eintrag mit Wert und Position an.", "Announces the selected menu entry with value and position." },
    { "helptexts", T_TOGGLE, &S.helptexts, 0, 1, 1, "Hilfetexte zur Auswahl", "Help texts for the selection", "Liest nach dem Eintrag die Beschreibung des Spiels vor, falls vorhanden.", "Reads the game's description after the entry, if available." },
    { "screentexts", T_TOGGLE, &S.screentexts, 0, 1, 1, "Neue Bildschirmtexte vorlesen", "Read new screen texts", "Liest Texte vor, die neu erscheinen: Fenster, Meldungen, Ergebnisse, Hinweise.", "Reads texts that newly appear: dialogs, messages, results, hints." },
    { "subtitles", T_TOGGLE, &S.subtitles, 0, 1, 1, "Untertitel und Story-Texte", "Subtitles and story texts", "Liest Untertitel und Texteinblendungen der Geschichte vor.", "Reads subtitles and story captions." },
    { "cmdlist", T_TOGGLE, &S.cmdlist, 0, 1, 1, "Befehlssymbole übersetzen", "Translate command symbols", "Wandelt Richtungs- und Tastensymbole in Befehlslisten in Worte um, zum Beispiel Viertelkreis vorwärts plus leichter Schlag.", "Turns direction and button symbols in command lists into words." },
    { "btnnames", T_CHOICE, &S.btnnames, 0, 1, 1, "Tastennamen in Befehlen", "Button names in commands", "Beschreibend (leichter Schlag) oder KOF-Buchstaben (A, B, C, D).", "Descriptive (light punch) or KOF letters (A, B, C, D).", "beschreibend|A B C D", "descriptive|A B C D" },
    { "", T_HEAD, &dummy, 0, 0, 0, "Kampf", "Battle" },
    { "locator", T_TOGGLE, &S.locator, 0, 1, 1, "Gegner-Ortung (Peilton)", "Opponent locator tone", "Ein kurzer Ton von der Seite des Gegners, ab dem Kampfbeginn jeder Runde. Schneller heißt näher, höher heißt Gegner in der Luft. F8 schaltet im Kampf um.", "A short tone from the opponent's side, from the start of each round. Faster means closer, higher means opponent in the air. F8 toggles it in battle." },
    { "locpitch", T_TOGGLE, &S.locpitch, 0, 1, 1, "Ortung: Tonhöhe nach Gegnerenergie", "Locator: pitch follows opponent health", "Je schwächer der Gegner, desto tiefer der Peilton. Aus: immer gleiche Tonhöhe.", "The weaker the opponent, the lower the locator tone. Off: always the same pitch." },
    { "locvol", T_NUM, &S.locvol, 0, 200, 10, "Lautstärke Ortung, Prozent", "Locator volume, percent", "Lautstärke von Peilton, Seitenwechsel und Sprungton.", "Volume of locator, side switch and jump tones." },
    { "sideswitch", T_CHOICE, &S.sideswitch, 0, 2, 1, "Seitenwechsel melden", "Announce side switch", "Drei helle Glockentöne aus der Richtung des Gegners, wenn er über dich springt oder du hinter ihn kommst. Auf Wunsch zusätzlich die Ansage Gegner links oder rechts.", "Three bright bell tones from the opponent's direction when he crosses over or you get behind him. Optionally also the announcement opponent left or right.", "aus|Glockentöne|Glockentöne und Sprache", "off|bells|bells and speech" },
    { "crouchtone", T_TOGGLE, &S.crouchtone, 0, 1, 1, "Ton beim Ducken des Gegners", "Tone when opponent crouches", "Kurzer fallender Ton von der Seite des Gegners, wenn er sich duckt. F4 sagt dann auch duckt.", "Short falling tone from the opponent's side when he crouches. F4 then also says crouching." },
    { "jumptone", T_TOGGLE, &S.jumptone, 0, 1, 1, "Ton bei Gegnersprung", "Tone when opponent jumps", "Steigender Ton von der Seite des Gegners, sobald er abspringt. Gut für Abwehr aus der Luft.", "Rising tone from the opponent's side as soon as he jumps." },
    { "hittones", T_TOGGLE, &S.hittones, 0, 1, 1, "Treffer- und Schadenstöne", "Hit and damage tones", "Heller Ton, wenn du triffst. Tiefer, rauer Ton, wenn du getroffen wirst.", "Bright tone when you hit, low rough tone when you are hit." },
    { "healthwarn", T_TOGGLE, &S.healthwarn, 0, 1, 1, "Energie-Warnungen", "Health warnings", "Sagt Wenig Energie und Gegner fast besiegt unter 25 Prozent.", "Says Low health and Opponent almost defeated below 25 percent." },
    { "lowpulse", T_TOGGLE, &S.lowpulse, 0, 1, 1, "Warnpuls bei wenig Energie", "Pulse at low health", "Tiefer Puls alle zweieinhalb Sekunden, solange deine Energie unter 25 Prozent ist.", "Low pulse every 2.5 seconds while your health is below 25 percent." },
    { "powerinfo", T_TOGGLE, &S.powerinfo, 0, 1, 1, "Power-Balken und MAX-Modus", "Power stocks and MAX mode", "Ton und Ansage, wenn ein Power-Balken voll wird und beim MAX-Modus.", "Tone and announcement for each full power stock and MAX mode." },
    { "stuninfo", T_TOGGLE, &S.stuninfo, 0, 1, 1, "Benommen und Deckungsbruch", "Stun and guard crush", "Sagt, wenn der Gegner oder du benommen ist oder die Deckung bricht.", "Announces stuns and guard crushes." },
    { "comboinfo", T_TOGGLE, &S.comboinfo, 0, 1, 1, "Eigene Combos ansagen", "Announce own combos", "Sagt nach einer Combo die Trefferzahl.", "Says the hit count after your combo." },
    { "combomin", T_NUM, &S.combomin, 2, 20, 1, "Combos ab Treffern", "Combos from hits", "Combos werden erst ab dieser Trefferzahl angesagt.", "Combos are announced from this hit count." },
    { "roundinfo", T_TOGGLE, &S.roundinfo, 0, 1, 1, "Runden und Kämpfer ansagen", "Announce rounds and fighters", "Rundenbeginn mit beiden Kämpfern, Runde gewonnen oder verloren.", "Round start with both fighters, round won or lost." },
    { "timewarn", T_TOGGLE, &S.timewarn, 0, 1, 1, "Zeitwarnung", "Time warning", "Sagt noch 30 und noch 10 Sekunden.", "Says 30 and 10 seconds left." },
    { "myside", T_CHOICE, &S.myside, 0, 2, 1, "Meine Seite", "My side", "Automatisch erkennt der Mod, welcher Spieler du bist. Bei zwei menschlichen Spielern gilt Spieler 1.", "Automatic detects which player you are. With two human players, player 1 is used.", "automatisch|Spieler 1|Spieler 2", "automatic|player 1|player 2" },
    { "pausegame", T_TOGGLE, &S.pausegame, 0, 1, 1, "Spiel pausieren, solange das Mod-Menü offen ist", "Pause game while mod menu is open", "Hält den Kampf an, solange dieses Menü offen ist. Nicht online.", "Pauses the fight while this menu is open. Not online." },
    { "", T_HEAD, &dummy, 0, 0, 0, "Sprache und Klang", "Speech and sound" },
    { "lang", T_CHOICE, &S.lang, 0, 2, 1, "Sprache des Mods", "Mod language", "Automatisch folgt der Spielsprache: Deutsch, sonst Englisch.", "Automatic follows the game language: German, otherwise English.", "automatisch|Deutsch|English", "automatic|Deutsch|English" },
    { "voice_de", T_VOICE, &dummy, 0, 0, 0, "Deutsche Stimme", "German voice", "Stimme für deutsche Texte. Automatisch nimmt die erste deutsche Stimme.", "Voice for German texts. Automatic uses the first German voice.", 0, 0, S.voice_de, 7 },
    { "voice_en", T_VOICE, &dummy, 0, 0, 0, "Englische Stimme", "English voice", "Stimme für englische Texte.", "Voice for English texts.", 0, 0, S.voice_en, 9 },
    { "voice_game", T_VOICE, &dummy, 0, 0, 0, "Stimme für andere Spielsprache", "Voice for other game language", "Nur nötig, wenn das Spiel weder Deutsch noch Englisch spricht.", "Only needed if the game is neither German nor English.", 0, 0, S.voice_game, -1 },
    { "rate", T_NUM, &S.rate, -10, 10, 1, "Sprechtempo", "Speech rate", "F7 und Umschalt plus F7 ändern das Tempo auch im Spiel.", "F7 and Shift+F7 also change the rate in game." },
    { "volume", T_NUM, &S.volume, 10, 100, 10, "Lautstärke Sprache", "Speech volume", "", "" },
    { "tonevol", T_NUM, &S.tonevol, 0, 100, 10, "Lautstärke Töne", "Tone volume", "", "" },
    { "duckspeech", T_TOGGLE, &S.duckspeech, 0, 1, 1, "Spiel leiser bei Sprache", "Lower game volume while speaking", "Das Spiel wird während einer Ansage leiser.", "The game gets quieter during announcements." },
    { "ducktones", T_TOGGLE, &S.ducktones, 0, 1, 1, "Spiel leiser bei Tönen", "Lower game volume for tones", "", "" },
    { "ducklevel", T_NUM, &S.ducklevel, 10, 90, 10, "Spiel-Lautstärke beim Absenken, Prozent", "Game volume when lowered, percent", "", "" },
    { "", T_ACTION, &a_tone, 0, 0, 0, "Töne vorhören", "Preview tones", "Spielt alle Kampftöne mit Erklärung vor. Im Spiel: F6.", "Plays all battle tones with explanation. In game: F6." },
    { "", T_HEAD, &dummy, 0, 0, 0, "Controller und Sonstiges", "Controller and more" },
    { "pad_status", T_TOGGLE, &S.pad_status, 0, 1, 1, "Rechten Stick drücken (R3): Kampfstatus", "Click right stick (R3): battle status", "Wie F5. Ausschalten, falls das Spiel den rechten Stick benutzt.", "Same as F5. Turn off if the game uses the right stick." },
    { "pad_position", T_TOGGLE, &S.pad_position, 0, 1, 1, "Linken Stick drücken (L3): Gegnerposition", "Click left stick (L3): opponent position", "Wie F4. Ausschalten, falls das Spiel den linken Stick benutzt.", "Same as F4. Turn off if the game uses the left stick." },
    { "padstop", T_CHOICE, &S.padstop, 0, 2, 1, "Controller-Taste unterbricht die Sprache", "Controller button stops speech", "Jede Taste am Controller bricht die laufende Ansage ab, das macht das Blättern in Menüs flüssiger. Außer im Kampf: im Kampf bleiben Ansagen wie Gegner benommen hörbar, auch wenn du drückst. Strg unterbricht immer.", "Every controller button stops the current announcement, which makes menu navigation faster. Except in battle keeps battle callouts audible while you press buttons. Ctrl always stops.", "aus|außer im Kampf|immer", "off|except in battle|always" },
    { "pad_menu", T_TOGGLE, &S.pad_menu, 0, 1, 1, "Ansicht plus rechter Stick drücken (Share plus R3): Mod-Menü", "View plus right stick click (Share plus R3): mod menu", "Öffnet dieses Menü mit dem Controller.", "Opens this menu with the controller." },
    { "showmenu", T_TOGGLE, &S.showmenu, 0, 1, 1, "Mod-Menü bei jedem Start zeigen", "Show mod menu on every start", "", "" },
    { "devlog", T_TOGGLE, &S.devlog, 0, 1, 1, "Ausführliches Protokoll", "Detailed log", "Schreibt Texte, Ereignisse und Kampfdaten in den Ordner Protokolle. Hilft bei der Weiterentwicklung.", "Writes texts, events and battle data to the Protokolle folder." },
    { "", T_ACTION, &a_def, 0, 0, 0, "Standardwerte herstellen", "Restore defaults", "Setzt alle Werte zurück. Erst Speichern übernimmt sie.", "Resets all values. Save to keep them." },
    { "", T_ACTION, &a_donate, 0, 0, 0, "Donation", "Donation", "Öffnet die Spendenseite buymeacoffee.com/blindretrogamer im Browser.", "Opens the donation page buymeacoffee.com/blindretrogamer in your browser." },
    { "", T_ACTION, &a_grybyx, 0, 0, 0, "Accessibility Mods by Grybyx", "Accessibility Mods by Grybyx", "Öffnet die Seite github.com/grybyx mit weiteren Zugänglichkeits-Mods im Browser.", "Opens github.com/grybyx with more accessibility mods in your browser." },
    { "", T_ACTION, &a_save, 0, 0, 0, "Speichern und schließen", "Save and close", "Speichert alle Einstellungen und kehrt ins Spiel zurück. Taste F11 macht dasselbe.", "Saves all settings and returns to the game. F11 does the same." },
    { "", T_ACTION, &a_discard, 0, 0, 0, "Verwerfen und schließen", "Discard and close", "Schließt ohne zu speichern. Rückschritt oder B macht dasselbe.", "Closes without saving. Backspace or B does the same." },
};
#define NITEMS ((int)(sizeof g_items / sizeof g_items[0]))

static void defaults(void) {
    S.menus = 1; S.screentexts = 1; S.helptexts = 1; S.subtitles = 1; S.cmdlist = 1;
    S.locator = 1; S.locvol = 100; S.locpitch = 1; S.sideswitch = 1; S.crouchtone = 1; S.jumptone = 1; S.hittones = 1; S.healthwarn = 1; S.lowpulse = 0; S.powerinfo = 1; S.stuninfo = 1; S.comboinfo = 1; S.combomin = 3; S.roundinfo = 1; S.timewarn = 1;
    S.lang = 0; S.voice_de[0] = 0; S.voice_en[0] = 0; S.voice_game[0] = 0;
    S.rate = 2; S.volume = 100; S.tonevol = 70; S.duckspeech = 1; S.ducktones = 0; S.ducklevel = 60;
    S.myside = 0; S.btnnames = 0; S.pad_status = 1; S.pad_position = 1; S.pad_menu = 1; S.padstop = 1;
    S.showmenu = 0; S.devlog = 0; S.pausegame = 1;
}

static wchar g_ini[300];
static void ini_path(void) {
    int n = 0; for (const wchar* s = g_dataDir; *s; s++) g_ini[n++] = *s;
    const wchar* t = L"\\KOFAccess.ini"; while (*t) g_ini[n++] = *t++; g_ini[n] = 0;
}
static int ini_get(const char* key, char* out, int cap) {
    wchar k[64], v[300]; u8_to_w(key, k, 64);
    DWORD n = GetPrivateProfileStringW(L"KOFAccess", k, L"\x01", v, 300, g_ini);
    if (n == 1 && v[0] == 1) return 0;
    w_to_u8(v, -1, out, cap);
    return 1;
}
static void ini_set(const char* key, const char* val) {
    wchar k[64], v[300]; u8_to_w(key, k, 64); u8_to_w(val, v, 300);
    WritePrivateProfileStringW(L"KOFAccess", k, v, g_ini);
}

int settings_get_str(const char* key, char* out, int cap) { ini_path(); return ini_get(key, out, cap); }
void settings_set_str(const char* key, const char* val) { ini_path(); ini_set(key, val); }

void settings_load(void) {
    ini_path();
    defaults();
    char v[256];
    for (int i = 0; i < NITEMS; i++) {
        Item* it = &g_items[i];
        if (!it->key[0]) continue;
        if (!ini_get(it->key, v, sizeof v)) continue;
        if (it->type == T_VOICE) str_cpy(it->sval, 128, v);
        else { int x = atoi_s(v); if (x < it->min) x = it->min; if (x > it->max) x = it->max; *it->val = x; }
    }
    S.setupdone = ini_get("setupdone", v, sizeof v) ? atoi_s(v) : 0;
    S.menuversion = ini_get("menuversion", v, sizeof v) ? atoi_s(v) : 0;
    // 0.1.8: Seitenwechsel jetzt Glockentöne, Sprache nur noch auf Wunsch -> alte Vorgabe 2 einmalig auf 1
    if (!ini_get("sideswitch_018", v, sizeof v)) { if (S.sideswitch == 2) { S.sideswitch = 1; ini_set("sideswitch", "1"); } ini_set("sideswitch_018", "1"); }
}

void settings_save(void) {
    char v[64];
    for (int i = 0; i < NITEMS; i++) {
        Item* it = &g_items[i];
        if (!it->key[0]) continue;
        if (it->type == T_VOICE) ini_set(it->key, it->sval);
        else { fmt(v, sizeof v, "%d", *it->val); ini_set(it->key, v); }
    }
    ini_set("setupdone", "1");
    fmt(v, sizeof v, "%d", MENU_VERSION); ini_set("menuversion", v);
    S.setupdone = 1; S.menuversion = MENU_VERSION;
}

// ---------------------------------------------------------------- Stimmenliste
static char g_voiceNames[64][128]; static char g_voiceLangs[64][64]; static int g_nvoices;
static void load_voices(void) {
    g_nvoices = 0;
    wchar p[320]; int n = 0; for (const wchar* s = g_modDir; *s; s++) p[n++] = *s;
    const wchar* t = L"\\KOFAccessVoices.txt"; while (*t) p[n++] = *t++; p[n] = 0;
    HANDLE h = CreateFileW(p, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, 0, OPEN_EXISTING, 0, 0);
    if (h == INVALID_HANDLE_VALUE) return;
    char buf[16384]; DWORD rd = 0; ReadFile(h, buf, sizeof buf - 1, &rd, 0); CloseHandle(h); buf[rd] = 0;
    char* s = buf; if ((u8)s[0] == 0xEF) s += 3;
    while (*s && g_nvoices < 64) {
        char* e = s; while (*e && *e != '\n') e++;
        char line[256]; int l = (int)(e - s); if (l > 255) l = 255; memcpy(line, s, l); line[l] = 0;
        if (l && line[l - 1] == '\r') line[l - 1] = 0;
        char* tab = line; while (*tab && *tab != '\t') tab++;
        if (*tab) { *tab = 0; str_cpy(g_voiceNames[g_nvoices], 128, line); str_cpy(g_voiceLangs[g_nvoices], 64, tab + 1); g_nvoices++; }
        s = *e ? e + 1 : e;
    }
}
static int voice_matches(int i, int primary) {
    if (primary < 0) primary = g_gameLcid & 0x3FF;
    const char* l = g_voiceLangs[i];
    while (*l) {
        u32 v = 0; while (*l && *l != ';') { char c = *l++; v = v * 16 + (c >= 'a' ? c - 'a' + 10 : c >= 'A' ? c - 'A' + 10 : c - '0'); }
        if ((int)(v & 0x3FF) == primary) return 1;
        if (*l == ';') l++;
    }
    return 0;
}
// Liste der passenden Stimmen für einen Eintrag; Index 0 = automatisch
static int voice_list(Item* it, int* idx, int max) {
    int n = 0;
    for (int i = 0; i < g_nvoices && n < max; i++) if (voice_matches(i, it->voiceLang)) idx[n++] = i;
    return n;
}

// ---------------------------------------------------------------- Menü
static int g_sel;
static Settings g_backup;
static int g_first;

static void item_text(Item* it, char* out, int cap) {
    const char* name = L(it->de, it->en);
    char val[160]; val[0] = 0;
    switch (it->type) {
    case T_TOGGLE: str_cpy(val, sizeof val, *it->val ? L("an", "on") : L("aus", "off")); break;
    case T_NUM: fmt(val, sizeof val, "%d", *it->val); break;
    case T_CHOICE: {
        const char* c = L(it->chde, it->chen); int k = *it->val;
        while (k > 0 && *c) { if (*c == '|') k--; c++; }
        int i = 0; while (c[i] && c[i] != '|' && i < 159) { val[i] = c[i]; i++; } val[i] = 0;
        break; }
    case T_VOICE: str_cpy(val, sizeof val, it->sval[0] ? it->sval : L("automatisch", "automatic")); break;
    }
    int pos = 0, cnt = 0;
    for (int i = 0; i < NITEMS; i++) { if (g_items[i].type == T_HEAD) continue; cnt++; if (&g_items[i] == it) pos = cnt; }
    if (it->type == T_ACTION) fmt(out, cap, "%s, %d %s %d", name, pos, L("von", "of"), cnt);
    else fmt(out, cap, "%s: %s, %d %s %d", name, val, pos, L("von", "of"), cnt);
}

static void announce(int withHead) {
    Item* it = &g_items[g_sel];
    char t[400]; item_text(it, t, sizeof t);
    if (withHead) {
        for (int i = g_sel; i >= 0; i--) if (g_items[i].type == T_HEAD) { char h[500]; fmt(h, sizeof h, "%s. %s", L(g_items[i].de, g_items[i].en), t); say(h, SAY_INTERRUPT); return; }
    }
    say(t, SAY_INTERRUPT);
}

static void apply_live(Item* it) {
    if (!str_len(it->key)) return;
    if (str_eq(it->key, "lang")) { lang_update(0); }
    speech_config();
}

void menu_open(int first) {
    if (g_menuOpen) return;
    g_first = first;
    g_backup = S;
    load_voices();
    g_menuOpen = 1;
    g_sel = 0;
    if (!first) request(REQ_PAUSE);
    tone(700, 60, 0, 0.5f, 0, 1000, 0);
    if (first) {
        sayf(SAY_INTERRUPT, L("KOFAccess %s. Einrichtung vor dem ersten Spielstart. Pfeiltasten oder Steuerkreuz hoch und runter wählen, links und rechts ändern, Eingabe oder A schaltet um, F1 oder Y erklärt. Speichern und schließen startet das Spiel. Das Menü öffnet sich später mit F11.",
                                   "KOFAccess %s. Setup before the first start. Arrow keys or d-pad up and down select, left and right change, Enter or A toggles, F1 or Y explains. Save and close starts the game. Open this menu later with F11."), MOD_VERSION);
        Item* it = &g_items[g_sel]; char t[400]; item_text(it, t, sizeof t); say(t, SAY_QUEUE);
    } else {
        say(L("Mod-Menü", "Mod menu"), SAY_INTERRUPT);
        Item* it = &g_items[g_sel]; char t[400]; item_text(it, t, sizeof t); say(t, SAY_QUEUE);
    }
}

void menu_close(int save) {
    if (!g_menuOpen) return;
    if (save) { settings_save(); speech_config(); say(L("Gespeichert", "Saved"), SAY_INTERRUPT); }
    else { S = g_backup; speech_config(); lang_update(0); say(L("Verworfen", "Discarded"), SAY_INTERRUPT); }
    tone(1000, 60, 0, 0.5f, 0, 700, 0);
    g_menuOpen = 0;
    if (!g_first) request(REQ_UNPAUSE);
    if (g_setupPending) { g_setupPending = 0; if (save) say(L("Das Spiel startet", "The game is starting"), SAY_QUEUE); }
}

static void change(int dir) {
    Item* it = &g_items[g_sel];
    switch (it->type) {
    case T_TOGGLE: *it->val = !*it->val; break;
    case T_NUM: { int v = *it->val + dir * it->step; if (v < it->min) v = it->min; if (v > it->max) v = it->max; *it->val = v; break; }
    case T_CHOICE: { int v = *it->val + dir; if (v < it->min) v = it->max; if (v > it->max) v = it->min; *it->val = v; break; }
    case T_VOICE: {
        int idx[64]; int n = voice_list(it, idx, 64);
        if (!n) { say(L("Keine passende Stimme gefunden", "No matching voice found"), SAY_INTERRUPT); return; }
        int cur = 0; for (int i = 0; i < n; i++) if (str_eq(g_voiceNames[idx[i]], it->sval)) cur = i + 1;
        cur += dir; if (cur < 0) cur = n; if (cur > n) cur = 0;
        if (cur == 0) it->sval[0] = 0; else str_cpy(it->sval, 128, g_voiceNames[idx[cur - 1]]);
        break; }
    default: return;
    }
    apply_live(it);
    char t[400]; item_text(it, t, sizeof t);
    // nur Wert sagen
    say(t, SAY_INTERRUPT);
    if (it->val == &S.tonevol || it->val == &S.locvol) tone(520, 60, 0, 0.55f * (float)S.locvol / 100.0f, 0, 416, 120);
}

static void activate(void) {
    Item* it = &g_items[g_sel];
    if (it->type == T_ACTION) {
        int a = *it->val;
        if (a == A_SAVE) menu_close(1);
        else if (a == A_DISCARD) menu_close(0);
        else if (a == A_TONETEST) battle_tone_test();
        else if (a == A_DONATE || a == A_GRYBYX) {
            const wchar* url = a == A_DONATE ? L"https://buymeacoffee.com/blindretrogamer/" : L"https://github.com/grybyx/";
            u64 r = (u64)ShellExecuteW(0, L"open", url, 0, 0, 1);
            logf("Browser öffnen: %S (%llu)", url, r);
            if (r > 32) say(a == A_DONATE ? L("Öffne die Spendenseite im Browser. Mit Alt und Tab kommst du zurück ins Spiel.", "Opening the donation page in your browser. Alt plus Tab brings you back to the game.")
                                          : L("Öffne Accessibility Mods by Grybyx im Browser. Mit Alt und Tab kommst du zurück ins Spiel.", "Opening Accessibility Mods by Grybyx in your browser. Alt plus Tab brings you back to the game."), SAY_INTERRUPT);
            else say(L("Der Browser ließ sich nicht öffnen. Die Adresse steht in der Anleitung.", "The browser could not be opened. The address is in the readme."), SAY_INTERRUPT);
        }
        else if (a == A_DEFAULTS) { int sd = S.setupdone, mv = S.menuversion; defaults(); S.setupdone = sd; S.menuversion = mv; speech_config(); say(L("Standardwerte hergestellt", "Defaults restored"), SAY_INTERRUPT); }
        return;
    }
    if (it->type == T_TOGGLE || it->type == T_CHOICE || it->type == T_VOICE) change(1);
}

void menu_tick(void) {
    if (!g_menuOpen) return;
    if (key_pressed(VK_CONTROL)) speech_stop();      // Strg unterbricht immer, auch im Mod-Menü
    int dx = 0, dy = 0;
    if (key_pressed(VK_UP)) dy = -1;
    if (key_pressed(VK_DOWN)) dy = 1;
    if (key_pressed(VK_LEFT)) dx = -1;
    if (key_pressed(VK_RIGHT)) dx = 1;
    int pdx = 0, pdy = 0;
    if (pad_dir_pressed(&pdx, &pdy)) { if (pdy) dy = pdy; else dx = pdx; }
    if (key_pressed(VK_HOME)) { g_sel = 0; announce(0); }
    if (key_pressed(VK_END)) { g_sel = NITEMS - 1; announce(0); }
    if (dy) {
        int s = g_sel;
        do { s += dy; } while (s >= 0 && s < NITEMS && g_items[s].type == T_HEAD);
        if (s < 0 || s >= NITEMS) { tone(200, 40, 0, 0.4f, 2, 0, 0); s = g_sel; }
        int newHead = 0; for (int i = (s < g_sel ? s : g_sel) + 1; i <= (s > g_sel ? s : g_sel); i++) if (g_items[i].type == T_HEAD) newHead = 1;
        g_sel = s;
        tone(1000, 15, 0, 0.3f, 0, 0, 0);
        announce(newHead);
    }
    if (dx) change(dx);
    if (key_pressed(VK_RETURN) || key_pressed(VK_SPACE) || pad_pressed(XINPUT_GAMEPAD_A)) activate();
    if (key_pressed(VK_F1) || pad_pressed(XINPUT_GAMEPAD_Y)) {
        Item* it = &g_items[g_sel]; const char* h = L(it->hde, it->hen);
        say(h && h[0] ? h : L("Keine Erklärung", "No explanation"), SAY_INTERRUPT);
    }
    if (key_pressed(VK_BACK) || key_pressed(VK_ESCAPE) || pad_pressed(XINPUT_GAMEPAD_B)) {
        if (g_first) say(L("Bitte Speichern und schließen wählen, damit das Spiel startet.", "Please choose Save and close to start the game."), SAY_INTERRUPT);
        else menu_close(0);
    }
    if (key_pressed(VK_F1 + 10)) menu_close(1);   // F11
    pad_pressed(0xFFFF);  // restliche Flanken verwerfen
}
