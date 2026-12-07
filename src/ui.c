// Menüs, Auswahl, Bildschirmtexte, Untertitel
#include "ue.h"

// ---------------------------------------------------------------- Klassen und Offsets der Engine
static void *C_Widget, *C_Panel, *C_UserWidget, *C_WidgetTree, *C_Switcher, *C_TextBlock, *C_RichText, *C_EditText, *C_EditTextBox, *C_MLEditText, *C_MLEditTextBox;
static void *C_ItemA, *C_CharSelItem, *C_Operational, *C_GameInstance, *C_ListViewBase, *C_WidgetComp;
static int O_WCWidget = -1;
static int O_Slot = -1, O_Vis = -1, O_Opacity = -1, O_SlotParent = -1, O_SlotContent = -1, O_Slots = -1, O_SwIndex = -1, O_WTree = -1, O_UWColor = -1, O_NamedSlots = -1, O_Root = -1;
static int O_TBText = -1, O_TBColor = -1, O_RTText = -1, O_ETText = -1, O_ETBText = -1, O_MLText = -1, O_MLBText = -1, O_ETHint = -1;
static void *F_IsInViewport, *F_GetCurrentScene, *F_GetItemCharacterID, *F_GetItemState;
static int g_uiReady;
int g_scene = -1;           // ESceneName
static u32 g_fnKeyPressed, g_fnKeyRepeating, g_fnAnimStarted;
static char g_animNames[256][32]; static int g_nanimNames, g_animLogged;
static u64 g_emptySelT;   // Auswahl ohne eigenen Text: neue Bildschirmtexte gelten als Auswahl
static u64 g_navT;
static void* g_gameInstance;

int ui_char_name(int id, char* out, int cap);
int battle_fighting(void);
#define MAXROOTS 160
static void* g_roots[MAXROOTS]; static int g_nroots;
static u8 g_rootComp[MAXROOTS];   // 1 = Widget einer WidgetComponent (3D), ohne Viewport-Prüfung
static u8 g_rootOk[MAXROOTS];     // im Viewport und mit Fläche (bei der letzten Bestandsaufnahme)
static void* F_GetCachedGeometry;
static void *F_IsPauseMenu, *F_IsResult;
static int g_fightQuiet;           // laufender Kampf ohne Pause und ohne Ergebnis: keine Menütexte
static u64 g_travelT, g_sceneChangeT;   // Szenenwechsel: kurz keine Auswertung (Objekte werden abgebaut)
static void *C_OrderSelect, *C_OrderSide, *C_OrderItem, *C_Image;
static int O_PlateArray = -1, O_PlateBtnSw = -1, O_ImgBrush = -1;
static void* g_orderLayout; static void* g_orderSide[2]; static void* g_orderLayoutEv;
static int g_lastCharId; static u64 g_lastCharT, g_prevCharT;
static u64 g_valT; static char g_valText[64];     // zuletzt gesagter Wert (Wertänderung am gewählten Eintrag)
static u64 g_costOpenT; static void *g_costColW, *g_costValW; static int g_costDirty; static char g_costLastCol[16], g_costLastVal[64];   // Charakterauswahl: zuletzt angesagte Figur (Namen lernen)
void battle_learn_name(int id, const char* name);

void ui_init(void) {
    C_Widget = ue_find_class("Widget"); C_Panel = ue_find_class("PanelWidget"); C_UserWidget = ue_find_class("UserWidget");
    C_WidgetTree = ue_find_class("WidgetTree"); C_Switcher = ue_find_class("WidgetSwitcher"); C_TextBlock = ue_find_class("TextBlock");
    C_RichText = ue_find_class("RichTextBlock"); C_EditText = ue_find_class("EditableText"); C_EditTextBox = ue_find_class("EditableTextBox");
    C_MLEditText = ue_find_class("MultiLineEditableText"); C_MLEditTextBox = ue_find_class("MultiLineEditableTextBox");
    C_ItemA = ue_find_class("Common_99_ItemA"); C_CharSelItem = ue_find_class("CharacterSelect_Item"); C_Operational = ue_find_class("OperationalWidget");
    C_GameInstance = ue_find_class("SceneMgtGameInstance"); C_ListViewBase = ue_find_class("ListViewBase");
    C_WidgetComp = ue_find_class("WidgetComponent");
    C_OrderSelect = ue_find_class("OrderSelect"); C_OrderSide = ue_find_class("OrderSelectSide"); C_OrderItem = ue_find_class("OrderSelectItem"); C_Image = ue_find_class("Image");
    if (C_OrderSide) O_PlateArray = ue_off(C_OrderSide, "PlateArray");
    if (C_OrderItem) O_PlateBtnSw = ue_off(C_OrderItem, "turn_WidgetSwitcher_btn");
    if (C_Image) O_ImgBrush = ue_off(C_Image, "Brush");
    if (C_WidgetComp) O_WCWidget = ue_off(C_WidgetComp, "Widget");
    if (!C_Widget || !C_UserWidget || !C_TextBlock) { logf("UI: Grundklassen fehlen (Widget %p, UserWidget %p, TextBlock %p)", C_Widget, C_UserWidget, C_TextBlock); return; }
    O_Slot = ue_off(C_Widget, "Slot"); O_Vis = ue_off(C_Widget, "Visibility"); O_Opacity = ue_off(C_Widget, "RenderOpacity");
    void* cSlot = ue_find_class("PanelSlot");
    O_SlotParent = ue_off(cSlot, "Parent"); O_SlotContent = ue_off(cSlot, "Content");
    O_Slots = ue_off(C_Panel, "Slots"); O_SwIndex = ue_off(C_Switcher, "ActiveWidgetIndex");
    O_WTree = ue_off(C_UserWidget, "WidgetTree"); O_UWColor = ue_off(C_UserWidget, "ColorAndOpacity"); O_NamedSlots = ue_off(C_UserWidget, "NamedSlotBindings");
    O_Root = ue_off(C_WidgetTree, "RootWidget");
    O_TBText = ue_off(C_TextBlock, "Text"); O_TBColor = ue_off(C_TextBlock, "ColorAndOpacity");
    O_RTText = ue_off(C_RichText, "Text"); O_ETText = ue_off(C_EditText, "Text"); O_ETHint = ue_off(C_EditText, "HintText"); O_ETBText = ue_off(C_EditTextBox, "Text");
    O_MLText = ue_off(C_MLEditText, "Text"); O_MLBText = ue_off(C_MLEditTextBox, "Text");
    F_IsInViewport = ue_func(C_UserWidget, "IsInViewport");
    F_GetCachedGeometry = ue_func(C_Widget, "GetCachedGeometry");
    F_IsPauseMenu = ue_func(C_GameInstance, "IsOpenPauseMenu");
    F_IsResult = ue_func(C_GameInstance, "IsBattleSceneResult");
    F_GetCurrentScene = ue_func(C_GameInstance, "GetCurrentScene");
    F_GetItemCharacterID = ue_func(C_CharSelItem, "GetItemCharacterID");
    F_GetItemState = ue_func(C_CharSelItem, "GetItemState");
    g_fnKeyPressed = ue_fname_lookup("OnKeyPressed"); g_fnKeyRepeating = ue_fname_lookup("OnKeyRepeating"); g_fnAnimStarted = ue_fname_lookup("OnAnimationStarted");
    logf("UI: Offsets Slot %x Vis %x Opac %x SlotParent %x Content %x Slots %x SwIdx %x WTree %x Root %x TBText %x RTText %x",
        O_Slot, O_Vis, O_Opacity, O_SlotParent, O_SlotContent, O_Slots, O_SwIndex, O_WTree, O_Root, O_TBText, O_RTText);
    logf("UI: Spielklassen ItemA %p CharSelItem %p Operational %p GameInstance %p IsInViewport %p",
        C_ItemA, C_CharSelItem, C_Operational, C_GameInstance, F_IsInViewport);
    g_uiReady = O_Slot >= 0 && O_Vis >= 0 && O_Slots >= 0 && O_WTree >= 0 && O_Root >= 0 && O_TBText >= 0;
    if (!g_uiReady) logf("UI: wichtige Offsets fehlen, Bildschirmtexte aus");
}

// ---------------------------------------------------------------- Klassen-Merkmale (Cache)
#define CF_WIDGET 1
#define CF_USER 2
#define CF_PANEL 4
#define CF_SWITCH 8
#define CF_TEXT 16
#define CF_RICH 32
#define CF_EDIT 64
#define CF_ITEMA 128
#define CF_CHARSEL 256
#define CF_OPER 512
#define CF_TREE 1024
#define CF_MLEDIT 2048
#define CF_EDITBOX 4096
#define CF_MLEDITBOX 8192
#define CF_ORDSEL 16384
#define CF_ORDSIDE 32768
#define CCACHE 32768
static struct { void* cls; u32 flags; } g_cc[CCACHE];
static u32 cls_flags(void* cls) {
    if (!cls) return 0;
    u32 s = (u32)((u64)cls >> 4) % CCACHE;
    for (int k = 0; k < 256; k++) {
        u32 i = (s + k) % CCACHE;
        if (g_cc[i].cls == cls) return g_cc[i].flags;
        if (!g_cc[i].cls) {
            u32 f = 0;
            if (ue_class_isa(cls, C_Widget)) f |= CF_WIDGET;
            if (ue_class_isa(cls, C_UserWidget)) f |= CF_USER;
            if (C_Panel && ue_class_isa(cls, C_Panel)) f |= CF_PANEL;
            if (C_Switcher && ue_class_isa(cls, C_Switcher)) f |= CF_SWITCH;
            if (ue_class_isa(cls, C_TextBlock)) f |= CF_TEXT;
            if (C_RichText && ue_class_isa(cls, C_RichText)) f |= CF_RICH;
            if (C_EditText && ue_class_isa(cls, C_EditText)) f |= CF_EDIT;
            if (C_EditTextBox && ue_class_isa(cls, C_EditTextBox)) f |= CF_EDITBOX;
            if (C_MLEditText && ue_class_isa(cls, C_MLEditText)) f |= CF_MLEDIT;
            if (C_MLEditTextBox && ue_class_isa(cls, C_MLEditTextBox)) f |= CF_MLEDITBOX;
            if (C_ItemA && ue_class_isa(cls, C_ItemA)) f |= CF_ITEMA;
            if (C_CharSelItem && ue_class_isa(cls, C_CharSelItem)) f |= CF_CHARSEL;
            if (C_Operational && ue_class_isa(cls, C_Operational)) f |= CF_OPER;
            if (C_WidgetTree && ue_class_isa(cls, C_WidgetTree)) f |= CF_TREE;
            if (C_OrderSelect && ue_class_isa(cls, C_OrderSelect)) f |= CF_ORDSEL;
            if (C_OrderSide && ue_class_isa(cls, C_OrderSide)) f |= CF_ORDSIDE;
            g_cc[i].cls = cls; g_cc[i].flags = f;
            return f;
        }
    }
    return 0;
}
static u32 obj_flags(void* o) { return o ? cls_flags(OBJ_CLASS(o)) : 0; }

// ---------------------------------------------------------------- Texte lesen
// Rich-Text: <img id="..."/> und Stil-Tags in Sprache übersetzen
static const struct { const char* id; const char* de; const char* en; } g_icons[] = {
    { "R_HADOU", "Viertelkreis rückwärts", "quarter circle back" }, { "HADOU", "Viertelkreis vorwärts", "quarter circle forward" },
    { "R_SHORYU", "rückwärts, runter, schräg rückwärts", "back, down, down-back" }, { "R_SHOURYU", "rückwärts, runter, schräg rückwärts", "back, down, down-back" },
    { "SHOURYU", "vorwärts, runter, schräg vorwärts", "forward, down, down-forward" }, { "SHORYU", "vorwärts, runter, schräg vorwärts", "forward, down, down-forward" },
    { "R_YOGA", "Halbkreis rückwärts", "half circle back" }, { "YOGA", "Halbkreis vorwärts", "half circle forward" },
    { "2_CMD_HOLD", "unten halten", "hold down" }, { "4_CMD_HOLD", "rückwärts halten", "hold back" },
    { "8_CMD", "oben", "up" }, { "9_CMD", "schräg oben vorwärts", "up-forward" }, { "6_CMD", "vorwärts", "forward" }, { "3_CMD", "schräg unten vorwärts", "down-forward" },
    { "2_CMD", "unten", "down" }, { "1_CMD", "schräg unten rückwärts", "down-back" }, { "4_CMD", "rückwärts", "back" }, { "7_CMD", "schräg oben rückwärts", "up-back" },
    { "CENTERPOINT", "neutral", "neutral" }, { "CancelMax", "Max-Abbruch", "max cancel" },
    { "NEARSCREEN_AIR", "in der Luft am Bildschirmrand", "in the air near the edge" }, { "CLOSE_AIR", "nah in der Luft", "close in the air" }, { "ALSO_AIR", "auch in der Luft", "also in the air" },
    { "AIR", "in der Luft", "in the air" }, { "CLOSE", "nah", "close" }, { "RAPIDLY", "schnell wiederholt", "rapidly" }, { "RELEASE", "loslassen", "release" }, { "HOLD", "halten", "hold" },
    { "During_Left", "während links", "during left" }, { "During_Right", "während rechts", "during right" },
    { "PLUS", "plus", "plus" }, { "OR", "oder", "or" }, { "EX", "EX, zwei Tasten gleicher Art", "EX, two buttons of the same kind" },
    { "LP", 0, 0 }, { "LK", 0, 0 }, { "HP", 0, 0 }, { "HK", 0, 0 }, { "Max", "Max-Modus", "max mode" },
    { "Decision", "Bestätigen", "Confirm" }, { "Cancel", "Abbrechen", "Cancel" }, { "Square", "Viereck", "Square" }, { "Triangle", "Dreieck", "Triangle" }, { "Circle", "Kreis", "Circle" }, { "Cross", "Kreuz", "Cross" },
    { "LStick", "linker Stick", "left stick" }, { "RStick", "rechter Stick", "right stick" }, { "Option", "Optionen", "Options" }, { "Touchpad", "Touchpad", "touchpad" },
    { "L1", "L1", "L1" }, { "R1", "R1", "R1" }, { "L2", "L2", "L2" }, { "R2", "R2", "R2" }, { "L3", "L3", "L3" }, { "R3", "R3", "R3" },
    { "UpDown", "hoch oder runter", "up or down" }, { "LeftRight", "links oder rechts", "left or right" }, { "Direction", "Richtung", "direction" },
    { "ArrowLeft", "links", "left" }, { "ArrowRight", "rechts", "right" }, { "ArrowUp", "hoch", "up" }, { "ArrowDown", "runter", "down" },
    { "Up", "hoch", "up" }, { "Down", "runter", "down" }, { "Left", "links", "left" }, { "Right", "rechts", "right" },
};
// ECommandIconID-Nummern
static const struct { int n; const char* id; } g_iconNums[] = {
    { 10, "8_CMD" }, { 11, "9_CMD" }, { 12, "6_CMD" }, { 13, "3_CMD" }, { 14, "2_CMD" }, { 48, "2_CMD_HOLD" }, { 15, "1_CMD" }, { 16, "4_CMD" }, { 49, "4_CMD_HOLD" }, { 17, "7_CMD" },
    { 63, "HADOU" }, { 64, "R_HADOU" }, { 65, "SHOURYU" }, { 66, "R_SHORYU" }, { 67, "YOGA" }, { 68, "R_YOGA" }, { 20, "LP" }, { 21, "LK" }, { 18, "HP" }, { 19, "HK" }, { 22, "EX" },
    { 26, "PLUS" }, { 27, "OR" }, { 41, "CENTERPOINT" }, { 44, "Max" }, { 50, "CancelMax" }, { 28, "CLOSE" }, { 29, "AIR" }, { 30, "CLOSE_AIR" }, { 40, "NEARSCREEN_AIR" }, { 31, "ALSO_AIR" },
    { 34, "RAPIDLY" }, { 37, "HOLD" }, { 38, "RELEASE" }, { 32, "During_Left" }, { 33, "During_Right" },
};
static const char* button_word(const char* id) {
    int abcd = S.btnnames == 1;
    if (str_ieq(id, "LP")) return abcd ? "A" : L("leichter Schlag", "light punch");
    if (str_ieq(id, "LK")) return abcd ? "B" : L("leichter Tritt", "light kick");
    if (str_ieq(id, "HP")) return abcd ? "C" : L("starker Schlag", "heavy punch");
    if (str_ieq(id, "HK")) return abcd ? "D" : L("starker Tritt", "heavy kick");
    return 0;
}
static int g_unknownIcons;
static const struct { const char* k; const char* de; const char* en; } g_keyNames[] = {
    { "Menu", "Menü", "Menu" }, { "View", "Ansicht", "View" }, { "LS", "linker Stick", "left stick" }, { "RS", "rechter Stick", "right stick" },
    { "LStick", "linker Stick", "left stick" }, { "RStick", "rechter Stick", "right stick" }, { "DPadUp", "Steuerkreuz hoch", "d-pad up" }, { "DPadDown", "Steuerkreuz runter", "d-pad down" },
    { "DPadLeft", "Steuerkreuz links", "d-pad left" }, { "DPadRight", "Steuerkreuz rechts", "d-pad right" }, { "DPad", "Steuerkreuz", "d-pad" },
    { "ESC", "Escape", "Escape" }, { "Escape", "Escape", "Escape" }, { "Enter", "Eingabe", "Enter" }, { "Space", "Leertaste", "Space" }, { "SpaceBar", "Leertaste", "Space" },
    { "BackSpace", "Rücktaste", "Backspace" }, { "Tab", "Tabulator", "Tab" }, { "Semicolon", "Semikolon", "semicolon" }, { "Comma", "Komma", "comma" }, { "Period", "Punkt", "period" },
    { "LeftShift", "linke Umschalttaste", "left Shift" }, { "RightShift", "rechte Umschalttaste", "right Shift" }, { "Shift", "Umschalttaste", "Shift" },
    { "LeftControl", "Strg", "Ctrl" }, { "Control", "Strg", "Ctrl" }, { "PageUp", "Bild hoch", "Page Up" }, { "PageDown", "Bild runter", "Page Down" },
    { "Up", "Pfeil hoch", "arrow up" }, { "Down", "Pfeil runter", "arrow down" }, { "Left", "Pfeil links", "arrow left" }, { "Right", "Pfeil rechts", "arrow right" },
    { "Options", "Options", "Options" }, { "Share", "Share", "Share" }, { "Touchpad", "Touchpad", "touchpad" },
};
void icon_to_words(const char* raw, char* out, int cap) {
    out[0] = 0;
    char id[96]; str_cpy(id, sizeof id, raw);
    // Abstandshalter in Tastenhinweisen
    if (str_istarts(id, "Space") && str_len(id) <= 7 && !str_ieq(id, "SpaceBar")) return;
    // Tastensymbole "Orange.XboxA", "Orange.KeyI", "Orange.ESC" ...
    if (str_istarts(id, "Orange.")) {
        const char* k = id + 7;
        const char* plat[] = { "Xbox", "PS5", "PS4", "PS", "Switch", "Steam", "Pad", "Gamepad" };
        int isPad = 0;
        for (unsigned i = 0; i < sizeof plat / sizeof plat[0]; i++) if (str_istarts(k, plat[i])) { k += str_len(plat[i]); isPad = 1; break; }
        int isKey = 0;
        if (!isPad && str_istarts(k, "Key")) { k += 3; isKey = 1; }
        for (unsigned i = 0; i < sizeof g_keyNames / sizeof g_keyNames[0]; i++) if (str_ieq(k, g_keyNames[i].k)) { str_cpy(out, cap, L(g_keyNames[i].de, g_keyNames[i].en)); return; }
        if (isKey && str_len(k) == 1) { fmt(out, cap, L("Taste %s", "key %s"), k); return; }
        str_cpy(out, cap, k);      // A, B, X, Y, LB, RB, LT, RT
        return;
    }
    // reine Zahl -> ECommandIconID
    if (id[0] >= '0' && id[0] <= '9') { int n = atoi_s(id); for (unsigned i = 0; i < sizeof g_iconNums / sizeof g_iconNums[0]; i++) if (g_iconNums[i].n == n) { str_cpy(id, sizeof id, g_iconNums[i].id); break; } }
    // Vorsilben entfernen: ECommandIconID_, ECommandIcon_, EButtonType::, icon_, cmd_
    const char* pre[] = { "ECommandIconID_", "ECommandIcon_", "EButtonType::", "CommandIcon_", "Icon_", "icon_", "Cmd_", "cmd_" };
    for (unsigned i = 0; i < sizeof pre / sizeof pre[0]; i++) if (str_istarts(id, pre[i])) { memmove(id, id + str_len(pre[i]), str_len(id) - str_len(pre[i]) + 1); }
    const char* b = button_word(id);
    if (b) { str_cpy(out, cap, b); return; }
    for (unsigned i = 0; i < sizeof g_icons / sizeof g_icons[0]; i++) {
        if (str_ieq(id, g_icons[i].id) || (str_len(g_icons[i].id) >= 3 && str_has_i(id, g_icons[i].id))) {
            if (!g_icons[i].de) { b = button_word(g_icons[i].id); str_cpy(out, cap, b ? b : id); }
            else str_cpy(out, cap, L(g_icons[i].de, g_icons[i].en));
            return;
        }
    }
    // Kurzform wie "LP" am Ende (z. B. "btn_LP")
    const char* tails[] = { "LP", "LK", "HP", "HK" };
    for (int i = 0; i < 4; i++) if (str_iends(id, tails[i])) { str_cpy(out, cap, button_word(tails[i])); return; }
    if (g_unknownIcons++ < 200) prot_write("symbole", "Unbekanntes Symbol: %s", raw);
    str_cpy(out, cap, id);
}

// Markup und Sonderzeichen in sprechbaren Text wandeln
static void speakable(const char* in, char* out, int cap) {
    int o = 0, icons = 0, lastIcon = 0, leadIcons = 0;
    out[0] = 0;
    for (const char* p = in; *p && o < cap - 8;) {
        if (*p == '<') {
            const char* e = p; while (*e && *e != '>') e++;
            if (!*e) break;
            int idp = str_find_i(p, "id=\"");
            if (idp >= 0 && p + idp < e) {
                const char* s = p + idp + 4; char id[96]; int k = 0;
                while (*s && *s != '"' && k < 95) id[k++] = *s++;
                id[k] = 0;
                char w[128];
                if (S.cmdlist) icon_to_words(id, w, sizeof w); else str_cpy(w, sizeof w, L("Symbol", "symbol"));
                if (!w[0]) { p = e + 1; continue; }
                while (o && out[o - 1] == ' ') o--;
                if (!o && str_istarts(id, "Orange.")) leadIcons = 1;
                else if (!str_istarts(id, "Orange.")) leadIcons = 0;
                if (lastIcon) { out[o++] = ','; }
                if (o) out[o++] = ' ';
                for (const char* q = w; *q && o < cap - 3; q++) out[o++] = *q;
                out[o++] = ' ';
                icons++; lastIcon = 1;
            }
            p = e + 1;
            continue;
        }
        u8 c = (u8)*p;
        // Private-Use-Zeichen (Tastensymbole in Schriftarten): U+E000..U+F8FF = EE 80 80 .. EF A3 BF
        if (c == 0xEE || (c == 0xEF && (u8)p[1] < 0xA4)) {
            u32 cp = ((c & 15) << 12) | (((u8)p[1] & 63) << 6) | ((u8)p[2] & 63);
            prot_write("symbole", "Symbolzeichen U+%04X", cp);
            p += 3; continue;
        }
        if (c == '+' && icons) {
            const char* pl = L(" plus ", " plus ");
            while (o && out[o - 1] == ' ') o--;
            for (const char* q = pl; *q && o < cap - 3; q++) out[o++] = *q;
            lastIcon = 0; p++; continue;
        }
        // Tastenhinweis am Textanfang: "B: Zurück"
        if (c != ' ' && lastIcon && leadIcons) { while (o && out[o - 1] == ' ') o--; out[o++] = ':'; out[o++] = ' '; leadIcons = 0; }
        if (c != ' ') { lastIcon = 0; leadIcons = 0; }
        out[o++] = *p++;
    }
    out[o] = 0;
    str_clean(out);
}

// Platzhalter aus dem Widget-Editor, die das Spiel nie sichtbar anzeigt (@MenuItem, ＠1, Text Block, ItemName ... ArrayIndex 0)
static int is_placeholder(const char* t) {
    while (*t == ' ') t++;
    if (t[0] == '@') return 1;
    if ((u8)t[0] == 0xEF && (u8)t[1] == 0xBC && (u8)t[2] == 0xA0) return 1;     // ＠
    if (str_ieq(t, "Text Block") || str_ieq(t, "TextBlock") || str_ieq(t, "New Text") || str_ieq(t, "Text") || str_ieq(t, "Default")) return 1;
    if (str_has_i(t, "ArrayIndex") || str_has_i(t, "_C_2147") || str_istarts(t, "ItemName ")) return 1;
    return 0;
}
// Text eines Text-Widgets (leer, wenn keins)
static int widget_text(void* w, u32 f, char* out, int cap) {
    out[0] = 0;
    int off = -1;
    if (f & CF_TEXT) off = O_TBText;
    else if (f & CF_RICH) off = O_RTText;
    else if (f & CF_EDIT) off = O_ETText;
    else if (f & CF_EDITBOX) off = O_ETBText;
    else if (f & CF_MLEDIT) off = O_MLText;
    else if (f & CF_MLEDITBOX) off = O_MLBText;
    if (off < 0) return 0;
    char raw[1200];
    ue_text((u8*)w + off, raw, sizeof raw);
    if (!raw[0] && (f & CF_EDIT) && O_ETHint >= 0) ue_text((u8*)w + O_ETHint, raw, sizeof raw);
    if (!raw[0]) return 0;
    speakable(raw, out, cap);
    if (is_placeholder(out)) { out[0] = 0; return 0; }
    return out[0] != 0;
}

// ---------------------------------------------------------------- Sichtbarkeit und Baum
static int self_visible(void* w) {
    u8 v = *((u8*)w + O_Vis);
    if (v == 1 || v == 2) return 0;               // Collapsed, Hidden
    if (O_Opacity >= 0 && *(float*)((u8*)w + O_Opacity) < 0.02f) return 0;
    u32 f = obj_flags(w);
    if ((f & CF_USER) && O_UWColor >= 0 && *(float*)((u8*)w + O_UWColor + 12) < 0.02f) return 0;
    if ((f & CF_TEXT) && O_TBColor >= 0) {
        float a = *(float*)((u8*)w + O_TBColor + 12);
        int rule = *((u8*)w + O_TBColor + 16);
        if (rule == 0 && a < 0.02f) return 0;
    }
    return 1;
}

typedef void (*visit_fn)(void* w, u32 f, void* ctx, int depth);
static void walk(void* w, visit_fn fn, void* ctx, int depth, int visibleOnly) {
    if (!w || depth > 48) return;
    u32 f = obj_flags(w);
    if (!(f & CF_WIDGET)) return;
    if (visibleOnly && !self_visible(w)) return;
    fn(w, f, ctx, depth);
    if (f & CF_USER) {
        void* tree = *(void**)((u8*)w + O_WTree);
        if (tree) walk(*(void**)((u8*)tree + O_Root), fn, ctx, depth + 1, visibleOnly);
        if (O_NamedSlots >= 0) {
            TArray* a = (TArray*)((u8*)w + O_NamedSlots);
            for (int i = 0; i < a->num && i < 16; i++) walk(*(void**)((u8*)a->data + i * 16 + 8), fn, ctx, depth + 1, visibleOnly);
        }
    }
    if ((f & CF_PANEL) && O_Slots >= 0) {
        TArray* a = (TArray*)((u8*)w + O_Slots);
        int only = -1;
        if ((f & CF_SWITCH) && O_SwIndex >= 0 && visibleOnly) only = *(i32*)((u8*)w + O_SwIndex);
        for (int i = 0; i < a->num && i < 512; i++) {
            if (only >= 0 && i != only) continue;
            void* slot = ((void**)a->data)[i];
            if (slot) walk(*(void**)((u8*)slot + O_SlotContent), fn, ctx, depth + 1, visibleOnly);
        }
    }
}

// Ist ein Widget samt Eltern sichtbar? (aufwärts über Slot.Parent und WidgetTree.Outer)
static int is_visible_up(void* w) {
    for (int d = 0; w && d < 64; d++) {
        u32 f = obj_flags(w);
        if (!(f & CF_WIDGET)) return 1;
        if (!self_visible(w)) return 0;
        void* slot = *(void**)((u8*)w + O_Slot);
        if (slot) {
            void* parent = *(void**)((u8*)slot + O_SlotParent);
            if (parent && (obj_flags(parent) & CF_SWITCH)) {
                TArray* a = (TArray*)((u8*)parent + O_Slots);
                int idx = *(i32*)((u8*)parent + O_SwIndex);
                if (idx >= 0 && idx < a->num && ((void**)a->data)[idx] != slot) return 0;
            }
            w = parent;
            continue;
        }
        void* outer = OBJ_OUTER(w);
        if (outer && (obj_flags(outer) & CF_TREE)) { w = OBJ_OUTER(outer); continue; }
        // oberstes Widget: im Viewport oder Widget einer 3D-Komponente?
        if (f & CF_USER) {
            for (int i = 0; i < g_nroots; i++) if (g_roots[i] == w) return g_rootOk[i];
            if (F_IsInViewport) { u8 p[8] = { 0 }; ue_call(w, F_IsInViewport, p); return p[0] != 0; }
            return 0;
        }
        return 1;
    }
    return 1;
}

// Wurde das Widget schon gezeichnet? Nie gezeichnete (verdeckte Fenster, unbenutzte Varianten) haben keine Fläche
static int painted(void* w) {
    if (!F_GetCachedGeometry || !w) return 1;
    u8 g[256]; memset(g, 0, sizeof g);
    ue_call(w, F_GetCachedGeometry, g);
    return ((float*)g)[0] >= 1 && ((float*)g)[1] >= 1;
}

static void* g_pendSel; static u64 g_pendUntil; static char g_pendWhy[96]; static int g_pendScreen;
// Vorwaertsdeklarationen fuer die beobachteten Cursor-Variablen
#define WATCHN 8
typedef struct { void* cls; u8 n; u8 kind[WATCHN]; i32 off[WATCHN]; } WatchInfo;   // 1 Objekt, 2 int, 3 byte, 4 FUnaryCursor, 5 aktives Fenster
static WatchInfo* watch_info(void* cls);
#define MAXWATCH 768
static void* g_watched[MAXWATCH]; static int g_nwatched;

// ---------------------------------------------------------------- Bestandsaufnahme (Wurzeln, Listen)
#define MAXITEMS 1024
static void* g_items[MAXITEMS]; static int g_nitems;   // ItemA und CharSel-Items
static u64 g_lastCensus;
static void census(void) {
    g_nroots = 0; g_nitems = 0; g_nwatched = 0;
    g_orderLayout = 0; g_orderSide[0] = g_orderSide[1] = 0;
    int n = ue_num_objects();
    for (int i = 0; i < n; i++) {
        void* o = ue_object_at(i);
        if (!o || (OBJ_FLAGS(o) & (RF_CDO | RF_ARCHETYPE))) continue;
        u32 f = obj_flags(o);
        if (!(f & CF_WIDGET)) {
            if (C_GameInstance && !g_gameInstance && ue_class_isa(OBJ_CLASS(o), C_GameInstance)) g_gameInstance = o;
            if (C_WidgetComp && O_WCWidget >= 0 && g_nroots < MAXROOTS && ue_class_isa(OBJ_CLASS(o), C_WidgetComp)) {
                void* w = *(void**)((u8*)o + O_WCWidget);
                if (w && ue_valid(w)) { g_rootComp[g_nroots] = 1; g_roots[g_nroots++] = w; }
            }
            continue;
        }
        if ((f & (CF_ITEMA | CF_CHARSEL)) && g_nitems < MAXITEMS) g_items[g_nitems++] = o;
        if (f & CF_ORDSEL) g_orderLayout = o;
        if (f & CF_ORDSIDE) { char on[96]; ue_name(o, on, sizeof on); int l = str_len(on); if (l && (on[l - 1] == 'L' || on[l - 1] == 'l')) g_orderSide[0] = o; else if (l && (on[l - 1] == 'R' || on[l - 1] == 'r')) g_orderSide[1] = o; }
        if ((f & CF_USER) && g_nwatched < MAXWATCH) { WatchInfo* w = watch_info(OBJ_CLASS(o)); if (w && w->n) g_watched[g_nwatched++] = o; }
        if (!(f & CF_USER)) continue;
        if (*(void**)((u8*)o + O_Slot)) continue;
        void* outer = OBJ_OUTER(o);
        if (outer && (obj_flags(outer) & CF_TREE)) continue;
        if (g_nroots < MAXROOTS) { g_rootComp[g_nroots] = 0; g_roots[g_nroots++] = o; }
    }
    // Wurzeln pruefen: im Viewport, sichtbar und mit Flaeche auf dem Bildschirm
    int pauseOpen = 0;
    if (g_gameInstance && F_IsPauseMenu && ue_valid(g_gameInstance)) { u8 p[8] = { 0 }; ue_call(g_gameInstance, F_IsPauseMenu, p); pauseOpen = p[0] != 0; }
    static u32 lastSig;
    u32 sig = 0;
    for (int i = 0; i < g_nroots; i++) {
        void* r = g_roots[i];
        int ok = self_visible(r);
        float sx = -1, sy = -1, px = 0, py = 0;
        if (ok && !g_rootComp[i] && F_IsInViewport) { u8 p[8] = { 0 }; ue_call(r, F_IsInViewport, p); ok = p[0] != 0; }
        if (ok && !g_rootComp[i] && F_GetCachedGeometry) {
            u8 g[256]; memset(g, 0, sizeof g);
            ue_call(r, F_GetCachedGeometry, g);
            sx = ((float*)g)[0]; sy = ((float*)g)[1]; px = ((float*)g)[3]; py = ((float*)g)[4];
            if (sx < 1 || sy < 1) ok = 0;
        }
        // Fenster, die dauerhaft im Hintergrund liegen und vom Hauptbildschirm verdeckt werden
        if (ok && !g_rootComp[i]) {
            char cn[96]; ue_class_name(r, cn, sizeof cn);
            if (str_istarts(cn, "WBP_03_04_OnlineProfile") && g_scene != 9 && g_scene != 1) ok = 0;
            if (str_istarts(cn, "WBP_99_PauseMenu") && !pauseOpen) ok = 0;
        }
        g_rootOk[i] = (u8)ok;
        if (ok) sig = sig * 31 + (u32)((u64)r >> 4);
        if (S.devlog && ok != 2) { (void)px; (void)py; }
    }
    if (S.devlog && sig != lastSig) {
        lastSig = sig;
        for (int i = 0; i < g_nroots; i++) {
            if (!g_rootOk[i]) continue;
            char cn[96]; ue_class_name(g_roots[i], cn, sizeof cn);
            u8 g[256]; memset(g, 0, sizeof g); if (F_GetCachedGeometry && !g_rootComp[i]) ue_call(g_roots[i], F_GetCachedGeometry, g);
            prot_write("wurzeln", "aktiv: %s Größe %d x %d Pos %d/%d%s", cn, (int)((float*)g)[0], (int)((float*)g)[1], (int)((float*)g)[3], (int)((float*)g)[4], g_rootComp[i] ? " (3D)" : "");
        }
        prot_write("wurzeln", "----");
    }
    // Kampf ohne Pause: Menü- und Bildschirmtexte schweigen (Ergebnis erst 8 s nach dem K.O.)
    int quiet = (g_scene == 23 || g_scene == 24) && battle_fighting();
    if (quiet != g_fightQuiet) logf("Menütexte im Kampf %s", quiet ? "stumm" : "aktiv (Pause, Rundenende oder Ergebnis)");
    g_fightQuiet = quiet;
}

// ---------------------------------------------------------------- Textsammlung
typedef struct { void* w[600]; char* t[600]; int n; SB buf; } TextList;
static void tl_add(TextList* l, void* w, const char* t) {
    if (l->n >= 600) return;
    l->w[l->n] = w; l->t[l->n] = str_dup(t); l->n++;
}
static void tl_free(TextList* l) { for (int i = 0; i < l->n; i++) mem_free(l->t[i]); l->n = 0; }
static void collect_cb(void* w, u32 f, void* ctx, int depth) {
    (void)depth;
    if (!(f & (CF_TEXT | CF_RICH | CF_EDIT | CF_EDITBOX | CF_MLEDIT | CF_MLEDITBOX))) return;
    char t[1200];
    if (widget_text(w, f, t, sizeof t)) tl_add((TextList*)ctx, w, t);
}
static void collect_screen(TextList* l) {
    for (int i = 0; i < g_nroots; i++) {
        void* r = g_roots[i];
        if (!g_rootOk[i] || !ue_valid(r)) continue;
        if (!self_visible(r)) continue;
        walk(r, collect_cb, l, 0, 1);
    }
}

// ---------------------------------------------------------------- Ansage-Gedächtnis
#define RECENT 256
static struct { u32 h; u64 t; } g_recent[RECENT];
static int recently_spoken(const char* t, u64 within) {
    u32 h = str_hash(t); u64 now = now_ms();
    for (int i = 0; i < RECENT; i++) if (g_recent[i].h == h && now - g_recent[i].t < within) return 1;
    return 0;
}
static void mark_spoken(const char* t) {
    u32 h = str_hash(t); u64 now = now_ms(); int old = 0;
    for (int i = 0; i < RECENT; i++) { if (g_recent[i].h == h) { old = i; break; } if (g_recent[i].t < g_recent[old].t) old = i; }
    g_recent[old].h = h; g_recent[old].t = now;
}

// Text-Widgets, die gerade mit einer Auswahl angesagt wurden
#define ANN 128
static void* g_annW[ANN]; static int g_nann; static u64 g_annT;

// ---------------------------------------------------------------- Auswahl ansagen
static void* g_selItem; static u64 g_selT; static char g_selText[1500];

// Position eines Eintrags: in einem Objekt-Array eines Eltern-Widgets, sonst unter Geschwistern gleicher Klasse
static int array_pos(void* holder, void* item, int* pos, int* count) {
    for (void* st = OBJ_CLASS(holder); st; st = STRUCT_SUPER(st)) {
        for (void* p = STRUCT_PROPS(st); p; p = PROP_NEXT(p)) {
            char t[48]; ue_prop_type(p, t, sizeof t);
            if (!str_eq(t, "ArrayProperty")) continue;
            void* inner = PROP_X78(p); if (!inner) continue;
            char it[48]; ue_prop_type(inner, it, sizeof it);
            if (!str_eq(it, "ObjectProperty")) continue;
            TArray* a = (TArray*)((u8*)holder + PROP_OFFSET(p));
            if (a->num < 2 || a->num > 256 || !a->data) continue;
            int found = 0;
            for (int i = 0; i < a->num; i++) if (((void**)a->data)[i] == item) found = 1;
            if (!found) continue;
            // nur sichtbare Einträge zählen (ausgeblendete Menüpunkte verschieben sonst die Position)
            int vp = 0, vc = 0;
            for (int i = 0; i < a->num; i++) {
                void* e = ((void**)a->data)[i];
                if (e != item && (!e || !ue_valid(e) || ((obj_flags(e) & CF_WIDGET) && !self_visible(e)))) continue;
                vc++; if (e == item) vp = vc;
            }
            if (vc < 2) { vp = 0; vc = a->num; for (int i = 0; i < a->num; i++) if (((void**)a->data)[i] == item) vp = i + 1; }
            *pos = vp; *count = vc; return 1;
        }
    }
    return 0;
}
static int item_position(void* item, int* pos, int* count) {
    void* w = item;
    for (int d = 0; w && d < 12; d++) {
        void* slot = (obj_flags(w) & CF_WIDGET) ? *(void**)((u8*)w + O_Slot) : 0;
        void* up = slot ? *(void**)((u8*)slot + O_SlotParent) : 0;
        if (!up) { void* outer = OBJ_OUTER(w); up = (outer && (obj_flags(outer) & CF_TREE)) ? OBJ_OUTER(outer) : 0; }
        if (!up) break;
        if ((obj_flags(up) & CF_USER) && array_pos(up, item, pos, count)) return 1;
        w = up;
    }
    // sonst: Geschwister gleicher Klasse im selben Panel
    void* slot = *(void**)((u8*)item + O_Slot);
    void* parent = slot ? *(void**)((u8*)slot + O_SlotParent) : 0;
    if (parent && O_Slots >= 0) {
        TArray* a = (TArray*)((u8*)parent + O_Slots);
        int p = 0, c = 0;
        for (int i = 0; i < a->num && i < 256; i++) {
            void* s = ((void**)a->data)[i]; void* cw = s ? *(void**)((u8*)s + O_SlotContent) : 0;
            if (!cw || OBJ_CLASS(cw) != OBJ_CLASS(item)) continue;
            if (!self_visible(cw)) continue;
            c++; if (cw == item) p = c;
        }
        if (c > 1 && p) { *pos = p; *count = c; return 1; }
    }
    return 0;
}

// n-ter Eintrag unter einem Menue-Widget, wenn kein passendes Array bekannt ist:
// die groesste Gruppe gleichartiger Unter-Widgets (mindestens 2) in Baumreihenfolge
typedef struct { void* w[256]; void* c[256]; u8 d[256]; int n; } NthCtx;
static void nth_cb(void* w, u32 f, void* ctx, int depth) {
    NthCtx* x = (NthCtx*)ctx;
    if (depth == 0 || !(f & CF_USER) || x->n >= 256) return;
    x->w[x->n] = w; x->c[x->n] = OBJ_CLASS(w); x->d[x->n] = (u8)depth; x->n++;
}
static void* nth_item(void* obj, int idx) {
    NthCtx* x = (NthCtx*)mem_alloc(sizeof(NthCtx));
    walk(obj, nth_cb, x, 0, 0);
    void* bestC = 0; int bestN = 0, bestD = 99;
    for (int i = 0; i < x->n; i++) {
        int n = 0; for (int k = 0; k < x->n; k++) if (x->c[k] == x->c[i] && x->d[k] == x->d[i]) n++;
        if (n >= 2 && (x->d[i] < bestD || (x->d[i] == bestD && n > bestN))) { bestC = x->c[i]; bestN = n; bestD = x->d[i]; }
    }
    void* r = 0; int k = 0;
    for (int i = 0; i < x->n && bestC; i++) if (x->c[i] == bestC && x->d[i] == bestD) { if (k == idx) { r = x->w[i]; break; } k++; }
    mem_free(x);
    return r;
}

static void ann_cb(void* w, u32 f, void* ctx, int depth) {
    (void)depth;
    if (!(f & (CF_TEXT | CF_RICH | CF_EDIT | CF_EDITBOX | CF_MLEDIT | CF_MLEDITBOX))) return;
    TextList* l = (TextList*)ctx;
    char t[1200];
    if (widget_text(w, f, t, sizeof t)) {
        for (int i = 0; i < l->n; i++) if (str_eq(l->t[i], t)) return;
        tl_add(l, w, t);
    }
}

static int g_myPlayer = 0;   // 0 = Spieler 1
void ui_set_my_player(int p) { g_myPlayer = p; }

static u64 g_screenT;      // Zeitpunkt der letzten Ansage eines ganzen Menues
// Ganzes Menue ansagen (z. B. wenn ein neues Fenster aktiv wird): nur Texte, die nicht gerade gesagt wurden
static void* parent_of(void* w);
static int is_ancestor(void* a, void* b);
// erste native Klasse (ohne Blueprint-Endung _C)
static void* native_class(void* cls) {
    for (int d = 0; cls && d < 32; d++, cls = STRUCT_SUPER(cls)) { char n[96]; ue_name(cls, n, sizeof n); if (!str_ends(n, "_C")) return cls; }
    return 0;
}
// Liegt der Text in einer Nachbarseite der Auswahl? (z. B. Optionsseite SYSTEM, während ANZEIGE gewählt ist)
// Nachbarseite: beide Zweige ab dem gemeinsamen Vorfahren beginnen mit einem Benutzer-Widget derselben nativen Klasse, aber anderer Blueprint-Klasse
static int in_sibling_page(void* t, void* sel, void* top) {
    void* sp[48]; int ns = 0;
    for (void* x = sel; x && ns < 48; x = parent_of(x)) { sp[ns++] = x; if (x == top) break; }
    void* tp[48]; int nt = 0;
    for (void* x = t; x && nt < 48; x = parent_of(x)) {
        int k; for (k = 0; k < ns; k++) if (sp[k] == x) break;
        if (k < ns) {
            void* a = 0; void* b = 0;
            for (int j = nt - 1; j >= 0; j--) if (obj_flags(tp[j]) & CF_USER) { a = tp[j]; break; }
            for (int j = k - 1; j >= 0; j--) if (obj_flags(sp[j]) & CF_USER) { b = sp[j]; break; }
            if (!a || !b || OBJ_CLASS(a) == OBJ_CLASS(b)) return 0;
            void* na = native_class(OBJ_CLASS(a)); void* nb = native_class(OBJ_CLASS(b));
            if (!na || na != nb) return 0;
            char n[96]; ue_name(na, n, sizeof n);
            return !str_eq(n, "BaseWidget") && !str_eq(n, "PrimaryUserWidget") && !str_eq(n, "UserWidget");
        }
        if (x == top) return 0;
        tp[nt++] = x;
    }
    return 0;
}
static void announce_screen(void* w, const char* why) {
    if (!S.menus || !w || !ue_valid(w)) return;
    TextList l; l.n = 0;
    walk(w, ann_cb, &l, 0, 1);
    u8 vis[600]; int nvis = 0;
    for (int i = 0; i < l.n; i++) { vis[i] = (u8)painted(l.w[i]); nvis += vis[i]; }
    // Texte aus Nachbarseiten der aktuellen Auswahl (verdeckte Optionsseiten) weglassen
    if (g_selItem && ue_valid(g_selItem) && is_ancestor(w, g_selItem))
        for (int i = 0; i < l.n; i++) if (vis[i] && in_sibling_page(l.w[i], g_selItem, w)) { vis[i] = 0; nvis--; }
    SB s = { 0 };
    for (int i = 0; i < l.n && i < 30; i++) {
        if (nvis && !vis[i]) continue;
        if (recently_spoken(l.t[i], 30000)) continue;
        if (s.n) sb_add(&s, ". ");
        sb_add(&s, l.t[i]);
    }
    char path[300]; ue_path(w, path, sizeof path);
    prot_write("auswahl", "Fenster %s | %s | %s", why, path, sb_str(&s));
    if (s.n) {
        say(sb_str(&s), SAY_INTERRUPT | SAY_GAMELANG);
        g_screenT = now_ms();
        g_nann = 0; for (int i = 0; i < l.n && g_nann < ANN; i++) g_annW[g_nann++] = l.w[i];
        g_annT = g_screenT;
        for (int i = 0; i < l.n; i++) mark_spoken(l.t[i]);
    }
    tl_free(&l); sb_free(&s);
}

static void* parent_of(void* w) {
    void* slot = (obj_flags(w) & CF_WIDGET) ? *(void**)((u8*)w + O_Slot) : 0;
    void* up = slot ? *(void**)((u8*)slot + O_SlotParent) : 0;
    if (!up) { void* outer = OBJ_OUTER(w); up = (outer && (obj_flags(outer) & CF_TREE)) ? OBJ_OUTER(outer) : 0; }
    return up;
}
static int is_ancestor(void* a, void* b) {
    for (int d = 0; b && d < 40; d++) { if (b == a) return 1; b = parent_of(b); }
    return 0;
}
// Listeneintrag zu einem inneren Widget: der oberste Vorfahr (bis 6 Ebenen), der im selben Panel
// Geschwister gleicher Klasse hat; Menü-Widgets (OperationalWidget) beenden die Suche
static void* list_item_of(void* w) {
    void* best = 0; void* x = w;
    for (int d = 0; x && d < 6; d++) {
        if (d > 0 && (obj_flags(x) & CF_OPER) && !(obj_flags(x) & CF_ITEMA)) break;
        void* slot = *(void**)((u8*)x + O_Slot);
        void* parent = slot ? *(void**)((u8*)slot + O_SlotParent) : 0;
        if (parent && (obj_flags(x) & CF_USER) && O_Slots >= 0) {
            TArray* a = (TArray*)((u8*)parent + O_Slots); int same = 0;
            for (int i = 0; i < a->num && i < 128; i++) { void* s = ((void**)a->data)[i]; void* c = s ? *(void**)((u8*)s + O_SlotContent) : 0; if (c && OBJ_CLASS(c) == OBJ_CLASS(x)) same++; }
            if (same >= 2) best = x;
        }
        x = parent_of(x);
    }
    return best ? best : w;
}
// nächstes umgebendes Benutzer-Widget (ohne das Widget selbst)
static void* user_owner(void* w) {
    for (void* x = parent_of(w); x; x = parent_of(x)) if (obj_flags(x) & CF_USER) return x;
    return 0;
}
// Liegt w in einem anderen Eintrag gleicher Klasse wie die Auswahl (im selben umgebenden Menü)?
static int in_other_entry(void* w, void* sel) {
    void* owner = user_owner(sel); void* cls = OBJ_CLASS(sel);
    for (void* x = w; x && x != owner; x = parent_of(x)) {
        if (x == sel) return 0;
        if (OBJ_CLASS(x) == cls) return 1;
    }
    return 0;
}
static void* g_selW[ANN]; static int g_nselW;     // Text-Widgets der aktuellen Auswahl (Wertänderungen)

void announce_item(void* item, const char* why, int force) {
    if (!S.menus || !item || !ue_valid(item)) return;
    if (g_fightQuiet && !force) return;
    u64 now = now_ms();
    if (!force && item == g_selItem && now - g_selT < 400) return;
    // dieselbe Auswahl über ein inneres oder äußeres Widget nicht doppelt ansagen
    if (!force && g_selItem && now - g_selT < 600 && (is_ancestor(g_selItem, item) || is_ancestor(item, g_selItem))) return;
    TextList l; l.n = 0;
    walk(item, ann_cb, &l, 0, 1);
    if (!l.n) walk(item, ann_cb, &l, 0, 0);
    SB s = { 0 };
    u32 f = obj_flags(item);
    if ((f & CF_CHARSEL) && F_GetItemCharacterID) {
        u8 p[16] = { 0 }; ue_call(item, F_GetItemCharacterID, p);
        char nm[64]; if (ui_char_name(p[0], nm, sizeof nm)) sb_add(&s, nm);
        if (p[0] != g_lastCharId) { g_prevCharT = g_lastCharT; g_lastCharId = p[0]; }
        g_lastCharT = now;
    }
    for (int i = 0; i < l.n && i < 12; i++) { if (s.n) sb_add(&s, ", "); sb_add(&s, l.t[i]); }
    if (!s.n) { tl_free(&l); sb_free(&s); g_emptySelT = now; return; }   // ohne Text: die neu erscheinenden Texte sind die Auswahl
    int pos = 0, cnt = 0;
    if (item_position(item, &pos, &cnt)) sb_addf(&s, L(", %d von %d", ", %d of %d"), pos, cnt);
    if (S.helptexts && (f & CF_ITEMA)) {
        int o = ue_off(OBJ_CLASS(item), "InfoText");
        if (o >= 0) { char h[800], hs[800]; ue_text((u8*)item + o, h, sizeof h); speakable(h, hs, sizeof hs); if (hs[0] && !str_has_i(sb_str(&s), hs)) { sb_add(&s, ". "); sb_add(&s, hs); } if (hs[0]) mark_spoken(hs); }
    }
    char path[300]; ue_path(item, path, sizeof path);
    prot_write("auswahl", "%s | %s | %s", why, path, sb_str(&s));
    if (s.n) {
        int valJustSaid = item == g_selItem && now - g_valT < 600 && g_valText[0] && str_has_i(sb_str(&s), g_valText);
        if (force || !((item == g_selItem && str_eq(g_selText, sb_str(&s)) && now - g_selT < 1500) || valJustSaid)) {
            // direkt nach dem Vorlesen eines ganzen Fensters anhaengen statt unterbrechen
            int fl = (!force && now - g_screenT < 1500) ? SAY_QUEUE : SAY_INTERRUPT;
            say(sb_str(&s), fl | SAY_GAMELANG);
            mark_spoken(sb_str(&s));
        }
        str_cpy(g_selText, sizeof g_selText, sb_str(&s));
        g_selItem = item; g_selT = now;
        g_nselW = 0; for (int i = 0; i < l.n && g_nselW < ANN; i++) g_selW[g_nselW++] = l.w[i];
        g_nann = 0; for (int i = 0; i < l.n && g_nann < ANN; i++) g_annW[g_nann++] = l.w[i];
        g_annT = now;
        for (int i = 0; i < l.n; i++) mark_spoken(l.t[i]);
    }
    tl_free(&l); sb_free(&s);
}

void ui_repeat_selection(void) {
    if (g_selItem && ue_valid(g_selItem)) announce_item(g_selItem, "F3", 1);
    else if (g_selText[0]) say(g_selText, SAY_INTERRUPT | SAY_GAMELANG);
    else say(L("Keine Auswahl bekannt", "No selection known"), SAY_INTERRUPT);
}

// ---------------------------------------------------------------- Ereignisse aus ProcessEvent
#define EV_IGNORE 0
#define EV_LOG 1
#define EV_SELECT 2
#define EV_TEXT 3
#define EV_TRAVEL 4
#define EV_OPSTART 5
#define EV_ROUNDEND 6
#define EV_ORD_SLOT 7
#define EV_ORD_BTN 8
#define EV_ORD_CANCEL 9
#define NCLS 8192
static struct { u32 idx; u8 code; u16 seen; } g_fc[NCLS];
static int g_fcFull;
// "Hover" nur als Wortanfang (nicht in "SetWidtHOVERride")
static int has_hover(const char* n) {
    for (int i = 0; n[i]; i++) if ((n[i] == 'H' && (i == 0 || n[i - 1] == '_' || (n[i - 1] >= 'a' && n[i - 1] <= 'z'))) && str_starts(n + i, "Hover")) return 1;
    return str_istarts(n, "hover");
}
static int classify_name(const char* n, void* fn) {
    if (str_has_i(n, "Tick") || str_has_i(n, "Ubergraph") || str_has_i(n, "__DelegateSignature") || str_has_i(n, "BlueprintUpdateAnimation") || str_has_i(n, "AnimNotify") || str_istarts(n, "Get") || str_istarts(n, "Is") || str_has_i(n, "Paint")) return EV_IGNORE;
    if (str_istarts(n, "TravelToScene")) return EV_TRAVEL;
    if (str_eq(n, "OnPlayerOperationStart")) return EV_OPSTART;
    if (str_eq(n, "OnRoundEnd")) return EV_ROUNDEND;
    if (str_eq(n, "ConfirmAnimation_SelectOrder")) return EV_ORD_SLOT;
    if (str_eq(n, "ConfirmAnimation_Button")) return EV_ORD_BTN;
    if (str_eq(n, "CancelAnimation_SelectOrder")) return EV_ORD_CANCEL;
    // Animations-Spuren und Bestätigungs-Animationen sind keine Auswahl
    if (str_istarts(n, "SequenceEvent") || str_has_i(n, "Animation_")) return EV_LOG;
    int neg = str_has_i(n, "unsel") || str_has_i(n, "deselect") || str_has_i(n, "unfocus") || str_has_i(n, "lost") || str_has_i(n, "removed") || str_has_i(n, "unhover") || str_has_i(n, "UnSele") || str_has_i(n, "release");
    // Text-Parameter? Objekt-Parameter mit Auswahl-Namen?
    int hasText = 0, selObj = 0;
    for (void* p = STRUCT_PROPS(fn); p; p = PROP_NEXT(p)) {
        if (!(PROP_FLAGS(p) & CPF_PARM) || (PROP_FLAGS(p) & CPF_RETURNPARM)) continue;
        char t[48]; ue_prop_type(p, t, sizeof t);
        if (str_eq(t, "TextProperty") || str_eq(t, "StrProperty")) hasText = 1;
        if (str_eq(t, "ObjectProperty")) {
            char pn[96]; ue_fname_str(PROP_FNAME(p), 0, pn, sizeof pn);
            if (str_has_i(pn, "select") || str_has_i(pn, "focus") || str_has_i(pn, "cursor") || str_has_i(pn, "current")) selObj = 1;
        }
    }
    if (selObj && !neg) return EV_SELECT;
    // nur echte Untertitel/Einblendungen; "UpdateText" u. ä. füllt Listen beim Aufbau (Platzhalter)
    if (hasText && (str_has_i(n, "telop") || str_has_i(n, "jimaku") || str_has_i(n, "subtitle") || str_has_i(n, "caption"))) return EV_TEXT;
    if (!neg && (str_has_i(n, "select") || str_has_i(n, "focus") || has_hover(n) || str_has_i(n, "cursor") || str_has_i(n, "SwitcherIndex") || str_has_i(n, "ItemState") || str_has_i(n, "LastState") || str_has_i(n, "SetState"))) return EV_SELECT;
    return EV_LOG;
}

// Parameter für das Protokoll beschreiben
static void describe_params(void* fn, void* parms, char* out, int cap) {
    out[0] = 0;
    if (!parms) return;
    for (void* p = STRUCT_PROPS(fn); p; p = PROP_NEXT(p)) {
        if (!(PROP_FLAGS(p) & CPF_PARM) || (PROP_FLAGS(p) & CPF_RETURNPARM)) continue;
        char nm[64], t[48], v[400]; v[0] = 0;
        ue_fname_str(PROP_FNAME(p), 0, nm, sizeof nm);
        ue_prop_type(p, t, sizeof t);
        u8* a = (u8*)parms + PROP_OFFSET(p);
        if (str_eq(t, "IntProperty")) fmt(v, sizeof v, "%d", *(i32*)a);
        else if (str_eq(t, "FloatProperty")) fmt(v, sizeof v, "%f", (double)*(float*)a);
        else if (str_eq(t, "BoolProperty")) fmt(v, sizeof v, "%d", ue_prop_bool(p, parms));
        else if (str_eq(t, "ByteProperty") || str_eq(t, "EnumProperty")) { char en[96]; ue_enum_name(ue_prop_enum(p), *a, en, sizeof en); fmt(v, sizeof v, "%d %s", *a, en); }
        else if (str_eq(t, "TextProperty")) ue_text(a, v, sizeof v);
        else if (str_eq(t, "StrProperty")) ue_fstr(a, v, sizeof v);
        else if (str_eq(t, "NameProperty")) ue_fname_str(*(u32*)a, *(u32*)(a + 4), v, sizeof v);
        else if (str_eq(t, "ObjectProperty")) { void* o = *(void**)a; if (o && ue_valid(o)) ue_name(o, v, sizeof v); else str_cpy(v, sizeof v, o ? "?" : "null"); }
        else str_cpy(v, sizeof v, t);
        char part[600]; fmt(part, sizeof part, "%s%s=%s", out[0] ? ", " : "", nm, v);
        str_cat(out, cap, part);
    }
}

static void* object_array_item(void* obj, int idx);
#define EVQ 64
static struct { void* obj; void* fn; u8 parms[96]; int hasParms; u64 t; } g_evq[EVQ];
static int g_evn;
static char g_evText[EVQ][600]; static int g_evTextN;

static void nav_snapshot(int dir);
// Enum-Werte, die das Gegenteil einer Auswahl sind (FFCotWAccess: "NoFocus" enthielt FOCUS und galt als Auswahl)
static int enum_negative(const char* v) {
    const char* c = v; for (const char* q = v; *q; q++) if (q[0] == ':' && q[1] == ':') c = q + 2;
    if (str_istarts(c, "No") && (c[2] == 0 || c[2] == '_' || (c[2] >= 'A' && c[2] <= 'Z'))) return 1;   // NoFocus, No_Select, NONE, NOT…
    if (str_istarts(c, "Not") || str_istarts(c, "None")) return 1;
    if (str_has_i(c, "Unfocus") || str_has_i(c, "Unsel") || str_has_i(c, "Deselect") || str_has_i(c, "Inactive") || str_has_i(c, "Lost") || str_has_i(c, "Disable")) return 1;
    if (str_iends(c, "OFF")) return 1;
    return 0;
}
static struct { u8 kind; i32 player, idx; } g_ord[16]; static int g_nord;
void ui_on_event(void* obj, void* fn, void* parms) {
    if (!g_uiReady || !fn) return;
    u32 idx = OBJ_FNAME(fn);
    // Auswahl-Animation "sel" (SNK-Menüs: sel, unsel, nml, seled; auch auto_sel, switch_sel)
    if (idx && idx == g_fnAnimStarted && parms) {
        void* anim = *(void**)parms;
        if (anim && ue_valid(anim)) {
            char an[96]; ue_name(anim, an, sizeof an);
            int l = str_len(an); if (l > 5 && str_iends(an, "_INST")) an[l - 5] = 0;
            // Kampfansagen: "Go" startet die Runde, K.O./Zeit/Unentschieden beenden sie
            if (str_ieq(an, "go_in")) { char cn[96]; ue_class_name(obj, cn, sizeof cn); if (str_has_i(cn, "ReadyGO")) battle_signal(1); }
            else if (str_ieq(an, "ko_in") || str_ieq(an, "timeup_in") || str_ieq(an, "draw_in") || str_ieq(an, "doubleko_in")) battle_signal(2);
            else if (str_istarts(an, "custom_")) {
                char on[96]; ue_name(obj, on, sizeof on);
                if (str_has_i(on, "charaInfo") && str_iends(on, g_myPlayer == 1 ? "_R" : "_L")) { g_costOpenT = now_ms(); g_costLastCol[0] = g_costLastVal[0] = 0; }
            }
            int sel = str_ieq(an, "sel") || (str_iends(an, "_sel") && !str_iends(an, "_unsel") && !str_istarts(an, "switch")) || str_ieq(an, "focus") || str_ieq(an, "focus_in") || str_ieq(an, "cursor_in");
            if (S.devlog && g_animLogged < 400) { int seen = 0; for (int k = 0; k < g_nanimNames; k++) if (str_eq(g_animNames[k], an)) seen = 1; if (!seen && g_nanimNames < 256) { str_cpy(g_animNames[g_nanimNames++], 32, an); g_animLogged++; char cn[96]; ue_class_name(obj, cn, sizeof cn); prot_write("ereignisse", "Animation %s an %s%s", an, cn, sel ? " (Auswahl)" : ""); } }
            if (sel && g_evn < EVQ) { g_evq[g_evn].obj = obj; g_evq[g_evn].fn = fn; g_evq[g_evn].t = now_ms(); g_evq[g_evn].hasParms = 0; g_evn++; }
        }
    }
    if (idx && (idx == g_fnKeyPressed || idx == g_fnKeyRepeating) && parms) {
        i32 player = *(i32*)parms; u8 op = *((u8*)parms + 4);
        if (op >= 1 && op <= 4 && (player == g_myPlayer || player < 0 || player > 1) && now_ms() - g_navT > 60) nav_snapshot(op);
    }
    u32 s = (idx * 2654435761u) % NCLS; int slot = -1;
    for (int k = 0; k < 32; k++) { u32 i = (s + k) % NCLS; if (g_fc[i].idx == idx) { slot = i; break; } if (!g_fc[i].idx) { slot = i; g_fc[i].idx = idx; char n[160]; ue_fname_str(idx, 0, n, sizeof n); g_fc[i].code = (u8)classify_name(n, fn); break; } }
    if (slot < 0) { g_fcFull = 1; return; }
    u8 code = g_fc[slot].code;
    if (code == EV_IGNORE) return;
    // Protokoll: jede Funktion die ersten 3 Male, Auswahl-/Text-Ereignisse bis 300 Male
    if (S.devlog && (g_fc[slot].seen < 3 || (code >= EV_SELECT && g_fc[slot].seen < 300))) {
        char n[160], cn[128], on[128], ps[1500];
        ue_fname_str(idx, 0, n, sizeof n); ue_class_name(obj, cn, sizeof cn); ue_name(obj, on, sizeof on);
        describe_params(fn, parms, ps, sizeof ps);
        prot_write("ereignisse", "[%d] %s.%s (%s) %s", code, cn, n, on, ps);
    }
    if (g_fc[slot].seen < 60000) g_fc[slot].seen++;
    if (code == EV_TRAVEL) { g_travelT = now_ms(); return; }
    if (code == EV_OPSTART) { battle_signal(1); return; }
    if (code == EV_ROUNDEND) { battle_signal(2); return; }
    if (code >= EV_ORD_SLOT && code <= EV_ORD_CANCEL) {
        if (obj && ue_valid(obj)) g_orderLayoutEv = obj;
        if (parms && g_nord < 16) { g_ord[g_nord].kind = code; g_ord[g_nord].player = *(i32*)parms; g_ord[g_nord].idx = *(i32*)((u8*)parms + 4); g_nord++; }
        return;
    }
    if (code == EV_SELECT && g_evn < EVQ) {
        g_evq[g_evn].obj = obj; g_evq[g_evn].fn = fn; g_evq[g_evn].t = now_ms();
        int ps = FUNC_PARMSSIZE(fn);
        g_evq[g_evn].hasParms = parms && ps > 0 && ps <= 96;
        if (g_evq[g_evn].hasParms) memcpy(g_evq[g_evn].parms, parms, ps);
        g_evn++;
    }
    if (code == EV_TEXT && S.subtitles && parms && g_evTextN < EVQ) {
        char all[600]; all[0] = 0;
        for (void* p = STRUCT_PROPS(fn); p; p = PROP_NEXT(p)) {
            if (!(PROP_FLAGS(p) & CPF_PARM) || (PROP_FLAGS(p) & CPF_RETURNPARM)) continue;
            char t[48]; ue_prop_type(p, t, sizeof t);
            char v[600]; v[0] = 0;
            if (str_eq(t, "TextProperty")) ue_text((u8*)parms + PROP_OFFSET(p), v, sizeof v);
            else continue;
            char sp[600]; speakable(v, sp, sizeof sp);
            if (sp[0] && !is_placeholder(sp)) { if (all[0]) str_cat(all, sizeof all, " "); str_cat(all, sizeof all, sp); }
        }
        if (all[0]) str_cpy(g_evText[g_evTextN++], 600, all);
    }
}

// Objekt-Array-Eigenschaften eines Objekts nach Index durchsuchen
static void* object_array_item(void* obj, int idx) {
    for (void* st = OBJ_CLASS(obj); st; st = STRUCT_SUPER(st)) {
        for (void* p = STRUCT_PROPS(st); p; p = PROP_NEXT(p)) {
            char t[48]; ue_prop_type(p, t, sizeof t);
            if (!str_eq(t, "ArrayProperty")) continue;
            void* inner = PROP_X78(p); if (!inner) continue;
            char it[48]; ue_prop_type(inner, it, sizeof it);
            if (!str_eq(it, "ObjectProperty")) continue;
            TArray* a = (TArray*)((u8*)obj + PROP_OFFSET(p));
            if (idx >= 0 && idx < a->num && a->num < 512) {
                void* o = ((void**)a->data)[idx];
                if (o && ue_valid(o) && (obj_flags(o) & CF_WIDGET)) return o;
            }
        }
    }
    return 0;
}

static void process_events(void) {
    void* lastTarget = 0; char lastWhy[96]; lastWhy[0] = 0;
    for (int e = 0; e < g_evn; e++) {
        void* obj = g_evq[e].obj; void* fn = g_evq[e].fn;
        if (!ue_valid(obj) || !ue_valid(fn)) continue;
        char n[160]; ue_fname_str(OBJ_FNAME(fn), 0, n, sizeof n);
        void* parms = g_evq[e].hasParms ? g_evq[e].parms : 0;
        int nInt = 0, ival = 0, nBool = 0, bval = 0, nEnum = 0, player = -1, hasEnumSel = 0;
        void* selObjParam = 0;
        for (void* p = STRUCT_PROPS(fn); p && parms; p = PROP_NEXT(p)) {
            if (!(PROP_FLAGS(p) & CPF_PARM) || (PROP_FLAGS(p) & (CPF_RETURNPARM | CPF_OUTPARM))) continue;
            char t[48], pn[64]; ue_prop_type(p, t, sizeof t); ue_fname_str(PROP_FNAME(p), 0, pn, sizeof pn);
            u8* a = (u8*)parms + PROP_OFFSET(p);
            if (str_has_i(pn, "PlayerID") || str_has_i(pn, "PlayerIndex")) { player = *(i32*)a; continue; }
            if (str_has_i(pn, "Operation") || str_has_i(pn, "Loop")) continue;
            if (str_eq(t, "ObjectProperty")) {
                void* o = *(void**)a;
                if (o && ue_valid(o) && (obj_flags(o) & CF_WIDGET) && (str_has_i(pn, "select") || str_has_i(pn, "focus") || str_has_i(pn, "cursor") || str_has_i(pn, "current"))) selObjParam = o;
                continue;
            }
            if (str_eq(t, "IntProperty")) { if (!nInt) ival = *(i32*)a; nInt++; }
            else if (str_eq(t, "BoolProperty")) { if (!nBool) bval = ue_prop_bool(p, parms); nBool++; }
            else if (str_eq(t, "ByteProperty") || str_eq(t, "EnumProperty")) {
                void* en = ue_prop_enum(p);
                if (en) {
                    char vn[96]; ue_enum_name(en, *a, vn, sizeof vn);
                    nEnum++;
                    if (!enum_negative(vn) && (str_iends(vn, "SEL") || str_iends(vn, "SELECT") || str_iends(vn, "_ON") || str_has_i(vn, "FOCUS") || str_iends(vn, "ACTIVE"))) hasEnumSel = 1;
                } else { if (!nInt) ival = *a; nInt++; }
            }
        }
        if (player >= 0 && player != g_myPlayer && player < 2) continue;
        void* target = 0;
        if (selObjParam) target = selObjParam;
        else if (nEnum) { if (hasEnumSel) target = obj; else continue; }
        else if (nBool) { if (bval && (str_has_i(n, "focus") || str_has_i(n, "select") || has_hover(n))) target = obj; else continue; }
        else if (nInt) {
            if (str_has_i(n, "cursor") || str_has_i(n, "select") || str_has_i(n, "index")) target = object_array_item(obj, ival);
            if (!target) { prot_write("auswahl", "Cursor-Ereignis ohne Ziel: %s(%d)", n, ival); continue; }
        } else {
            // ohne Parameter nur eindeutige Namen ("ItemStateSelect", "OnFocused", "AnimSelect", Auswahl-Animation),
            // nicht "Section_MemberSelect_Next", "ConfirmAnimation_SelectOrder", "SequenceEvent__...Select..."
            int ok = OBJ_FNAME(fn) == g_fnAnimStarted;
            if (!ok && !str_istarts(n, "SequenceEvent") && !str_istarts(n, "BndEvt") && !str_has_i(n, "normal") && !str_has_i(n, "init"))
                ok = str_iends(n, "Select") || str_iends(n, "Selected") || str_iends(n, "Focus") || str_iends(n, "Focused") || str_iends(n, "FocusReceived") || str_iends(n, "Hovered");
            if (!ok) continue;
            target = obj;
        }
        // ganze Fenster (Menü-Widgets mit mehreren Einträgen) sind keine Auswahl, z. B. MoveCursor_Grid am CPU-Level-Fenster
        if (target && target == obj && str_has_i(n, "MoveCursor") && (obj_flags(target) & CF_OPER) && !(obj_flags(target) & CF_ITEMA) && !(obj_flags(target) & CF_CHARSEL) && nth_item(target, 1)) { prot_write("auswahl", "Fenster statt Eintrag, übergangen: %s", n); continue; }
        if (target && (obj_flags(target) & CF_WIDGET)) { lastTarget = target; str_cpy(lastWhy, sizeof lastWhy, n); }
    }
    g_evn = 0;
    // mehrere Ereignisse im selben Takt (z. B. beim Aufbau eines Fensters): nur das letzte zählt
    if (lastTarget && !g_fightQuiet) {
        void* t = list_item_of(lastTarget);
        if (is_visible_up(t)) announce_item(t, lastWhy, 0);
        else { g_pendSel = t; g_pendScreen = 0; g_pendUntil = now_ms() + 800; str_cpy(g_pendWhy, sizeof g_pendWhy, lastWhy); }
    }
    if (g_pendSel) {
        if (!ue_valid(g_pendSel) || now_ms() > g_pendUntil) { if (S.devlog) prot_write("auswahl", "Unsichtbar, nicht angesagt: %s", g_pendWhy); g_pendSel = 0; }
        else if (is_visible_up(g_pendSel)) { if (g_pendScreen) announce_screen(g_pendSel, g_pendWhy); else announce_item(g_pendSel, g_pendWhy, 0); g_pendSel = 0; }
    }
    for (int i = 0; i < g_evTextN; i++) {
        if (!recently_spoken(g_evText[i], 3000)) { say(g_evText[i], SAY_QUEUE | SAY_GAMELANG); mark_spoken(g_evText[i]); }
    }
    g_evTextN = 0;
}

// ---------------------------------------------------------------- beobachtete Cursor-Variablen (auch in Blueprint-Widgets)
#define WCACHE 8192
static WatchInfo g_wc[WCACHE];
static int g_classReports;
static void class_report(void* cls) {
    if (!S.devlog || g_classReports > 600) return;
    g_classReports++;
    char cn[128], chain[600]; chain[0] = 0;
    ue_name(cls, cn, sizeof cn);
    for (void* st = STRUCT_SUPER(cls); st; st = STRUCT_SUPER(st)) { char b[96]; ue_name(st, b, sizeof b); str_cat(chain, sizeof chain, " < "); str_cat(chain, sizeof chain, b); if (str_eq(b, "UserWidget")) break; }
    prot_write("klassen", "Klasse %s%s", cn, chain);
    int n = 0;
    for (void* st = cls; st && n < 120; st = STRUCT_SUPER(st)) {
        char sn[96]; ue_name(st, sn, sizeof sn);
        if (str_eq(sn, "UserWidget")) break;
        for (void* p = STRUCT_PROPS(st); p && n < 120; p = PROP_NEXT(p), n++) {
            char pn[96], t[48], x[96]; x[0] = 0;
            ue_fname_str(PROP_FNAME(p), 0, pn, sizeof pn); ue_prop_type(p, t, sizeof t);
            if (str_eq(t, "StructProperty") || str_eq(t, "ObjectProperty")) { void* s2 = PROP_X78(p); if (s2) ue_name(s2, x, sizeof x); }
            prot_write("klassen", "    %x %s %s %s", PROP_OFFSET(p), pn, t, x);
        }
    }
}
static WatchInfo* watch_info(void* cls) {
    u32 s = (u32)((u64)cls >> 4) % WCACHE;
    for (int k = 0; k < 128; k++) {
        WatchInfo* w = &g_wc[(s + k) % WCACHE];
        if (w->cls == cls) return w;
        if (!w->cls) {
            w->cls = cls; w->n = 0;
            class_report(cls);
            char cnb[96]; ue_name(cls, cnb, sizeof cnb);
            // Durchgang 0: FUnaryCursor-Strukturen (Cursor-Index des Spiels), Durchgang 1: sonstige Cursor-Variablen
            for (int pass = 0; pass < 2; pass++)
            for (void* st = cls; st && w->n < WATCHN; st = STRUCT_SUPER(st)) {
                for (void* p = STRUCT_PROPS(st); p && w->n < WATCHN; p = PROP_NEXT(p)) {
                    char pn[96], t[48]; ue_fname_str(PROP_FNAME(p), 0, pn, sizeof pn); ue_prop_type(p, t, sizeof t);
                    int kind = 0;
                    if (pass == 0) {
                        if (str_eq(t, "StructProperty") && PROP_X78(p)) { char sn[64]; ue_name(PROP_X78(p), sn, sizeof sn); if (str_eq(sn, "UnaryCursor") && PROP_ARRAYDIM(p) == 1) kind = 4; }
                    } else {
                        int sel = str_has_i(pn, "cursor") || str_has_i(pn, "select") || str_has_i(pn, "focus") || str_istarts(pn, "Current");
                        if (!sel || str_has_i(pn, "Delegate") || str_has_i(pn, "Anim") || str_has_i(pn, "Sound") || str_has_i(pn, "Color") || str_has_i(pn, "Image") || str_has_i(pn, "Texture") || str_has_i(pn, "Class")) continue;
                        if (str_eq(t, "ObjectProperty") && str_has_i(pn, "currentWidget")) kind = 5;
                        else if (str_eq(t, "ObjectProperty") && (str_has_i(pn, "item") || str_has_i(pn, "widget") || str_has_i(pn, "button") || str_has_i(pn, "panel"))) kind = 1;
                        else if (str_eq(t, "IntProperty") && (str_has_i(pn, "index") || str_has_i(pn, "pos") || str_has_i(pn, "num") || str_has_i(pn, "cursor"))) kind = 2;
                        else if (str_eq(t, "ByteProperty") && !ue_prop_enum(p) && (str_has_i(pn, "index") || str_has_i(pn, "pos") || str_has_i(pn, "cursor"))) kind = 3;
                    }
                    if (!kind) continue;
                    w->kind[w->n] = (u8)kind; w->off[w->n] = PROP_OFFSET(p); w->n++;
                    prot_write("auswahl", "Beobachte %s.%s (%s)", cnb, pn, t);
                }
            }
            return w;
        }
    }
    return 0;
}
static struct { void* o; i64 v[WATCHN]; u64 seen; u8 init; } g_wv[4096];
static void poll_watched(void) {
    u64 now = now_ms();
    for (int i = 0; i < g_nwatched; i++) {
        void* o = g_watched[i];
        if (!ue_valid(o)) continue;
        WatchInfo* w = watch_info(OBJ_CLASS(o));
        if (!w || !w->n) continue;
        u32 s = (u32)((u64)o >> 4) % 4096; int slot = -1;
        for (int k = 0; k < 64; k++) { u32 j = (s + k) % 4096; if (g_wv[j].o == o) { slot = j; break; } if (!g_wv[j].o || now - g_wv[j].seen > 10000) { slot = j; g_wv[j].o = o; g_wv[j].init = 0; break; } }
        if (slot < 0) continue;
        g_wv[slot].seen = now;
        for (int k = 0; k < w->n; k++) {
            u8* a = (u8*)o + w->off[k];
            int okr; u64 raw = probe_read64(a, &okr);
            if (!okr) break;
            i64 v = (w->kind[k] == 1 || w->kind[k] == 5) ? (i64)raw : w->kind[k] == 2 ? (i64)(i32)(u32)raw : (i64)(u8)raw;
            i64 old = g_wv[slot].v[k];
            g_wv[slot].v[k] = v;
            if (!g_wv[slot].init || old == v) continue;
            void* target = 0;
            if (w->kind[k] == 1 || w->kind[k] == 5) { target = (void*)v; if (!target || !ue_valid(target) || !(obj_flags(target) & CF_WIDGET)) target = 0; }
            else { target = object_array_item(o, (int)v); if (!target && v >= 0 && v < 256) target = nth_item(o, (int)v); }
            if (g_fightQuiet) target = 0;
            if (target && w->kind[k] == 5) { if (is_visible_up(target)) announce_screen(target, "aktives Fenster"); else { g_pendSel = target; g_pendScreen = 1; g_pendUntil = now + 800; str_cpy(g_pendWhy, sizeof g_pendWhy, "aktives Fenster"); } }
            else if (target && is_visible_up(target)) announce_item(target, w->kind[k] == 4 ? "FUnaryCursor" : "Cursor-Variable", 0);
            else if (S.devlog) { char cn[96]; ue_class_name(o, cn, sizeof cn); prot_write("auswahl", "Cursor-Variable %s geändert auf %lld, kein Ziel", cn, v); }
        }
        g_wv[slot].init = 1;
    }
}

// ---------------------------------------------------------------- Abfrage der Auswahl-Zustände
#define SMAP 2048
static struct { void* o; i32 v; u64 seen; } g_state[SMAP];
typedef struct { void* found; } SwCtx;
static void sw_cb(void* w, u32 f, void* ctx, int depth) { SwCtx* c = (SwCtx*)ctx; if (!c->found && (f & CF_SWITCH) && depth <= 3) c->found = w; }
static void* first_switcher(void* item) { SwCtx c = { 0 }; walk(item, sw_cb, &c, 0, 0); return c.found; }
static i32* state_slot(void* o) {
    u32 s = (u32)((u64)o >> 4) % SMAP;
    for (int k = 0; k < 64; k++) { u32 i = (s + k) % SMAP; if (g_state[i].o == o) { g_state[i].seen = now_ms(); return &g_state[i].v; } if (!g_state[i].o || now_ms() - g_state[i].seen > 10000) { g_state[i].o = o; g_state[i].v = -999; g_state[i].seen = now_ms(); return &g_state[i].v; } }
    return 0;
}
static void poll_items(void) {
    for (int i = 0; i < g_nitems; i++) {
        void* it = g_items[i];
        if (!ue_valid(it)) continue;
        u32 f = obj_flags(it);
        i32 v = -1; int sel = 0;
        if (f & CF_ITEMA) {
            // Zustand steckt im Umschalter des Eintrags (Index = EIteamStateA99: 0 NML, 1 SED, 2 USE, 3 SEL)
            void* sw = first_switcher(it);
            int si = sw ? *(i32*)((u8*)sw + O_SwIndex) : -1;
            void* p = ue_prop(OBJ_CLASS(it), "LastState");
            int ls = p ? *((u8*)it + PROP_OFFSET(p)) : -1;
            v = si * 16 + (ls & 15);
            sel = (si == 3) || (ls == 3);
        } else if ((f & CF_CHARSEL) && F_GetItemState) {
            u8 p[16] = { 0 }; *(i32*)p = g_myPlayer;
            ue_call(it, F_GetItemState, p);
            v = p[4];
            void* rp = ue_prop(F_GetItemState, "ReturnValue");
            char vn[64]; ue_enum_name(rp ? ue_prop_enum(rp) : 0, v, vn, sizeof vn);
            sel = str_ieq(vn, "SEL");
        } else continue;
        i32* st = state_slot(it);
        if (!st) continue;
        int was = *st;
        *st = v;
        if (was == -999 || was == v) continue;
        if (S.devlog && (f & CF_ITEMA)) { char pth[300]; ue_path(it, pth, sizeof pth); prot_write("auswahl", "ItemA-Zustand %d -> %d %s", was, v, pth); }
        if (sel && !g_fightQuiet) {
            void* t = (f & CF_ITEMA) ? list_item_of(it) : it;
            if (is_visible_up(t)) announce_item(t, (f & CF_CHARSEL) ? "Zustand Charakter" : "Zustand ItemA", 0);
        }
    }
}


// ---------------------------------------------------------------- Ersatz: Auswahl aus der Veraenderung nach einem Richtungsdruck
// Beim Druck wird von allen sichtbaren Gruppen gleichartiger Eintraege (Geschwister gleicher Klasse) ein
// Zustandsabdruck genommen (Deckkraft, Sichtbarkeit, Umschalter, Textfarben). 0,3 s spaeter gilt der Eintrag
// als gewaehlt, der sich veraendert hat und in Druckrichtung liegt.
#define NAVMAX 384
static struct { void* w; void* parent; int idx; u32 sig; } g_nav[NAVMAX];
static int g_nnav, g_navDir, g_navPending;
typedef struct { u32 h; int n; } SigCtx;
static void sig_cb(void* w, u32 f, void* ctx, int depth) {
    SigCtx* s = (SigCtx*)ctx;
    if (s->n++ > 80 || depth > 8) return;
    u32 v = *((u8*)w + O_Vis);
    u32 op = (u32)(*(float*)((u8*)w + O_Opacity) * 20.0f);
    v = v * 31 + op;
    if ((f & CF_SWITCH) && O_SwIndex >= 0) v = v * 31 + (u32)*(i32*)((u8*)w + O_SwIndex);
    if ((f & CF_TEXT) && O_TBColor >= 0) { float* c = (float*)((u8*)w + O_TBColor); v = v * 31 + (u32)(c[0] * 16) * 7 + (u32)(c[1] * 16) * 13 + (u32)(c[2] * 16) * 17 + (u32)(c[3] * 16); }
    if ((f & CF_USER) && O_UWColor >= 0) { float* c = (float*)((u8*)w + O_UWColor); v = v * 31 + (u32)(c[3] * 16) + (u32)(c[0] * 16) * 5; }
    s->h = s->h * 16777619u ^ v;
}
static u32 item_sig(void* w) { SigCtx s = { 2166136261u, 0 }; walk(w, sig_cb, &s, 0, 0); return s.h; }
static void nav_groups_cb(void* w, u32 f, void* ctx, int depth) {
    (void)ctx; (void)depth;
    if (!(f & CF_PANEL) || O_Slots < 0 || g_nnav >= NAVMAX) return;
    TArray* a = (TArray*)((u8*)w + O_Slots);
    if (a->num < 2 || a->num > 64) return;
    // nur Panels, deren Kinder gleichartige Benutzer-Widgets sind
    void* cls = 0; int same = 0;
    for (int i = 0; i < a->num; i++) {
        void* s = ((void**)a->data)[i]; void* c = s ? *(void**)((u8*)s + O_SlotContent) : 0;
        if (!c || !(obj_flags(c) & CF_USER)) continue;
        if (!cls) cls = OBJ_CLASS(c);
        if (OBJ_CLASS(c) == cls) same++;
    }
    if (same < 2) return;
    int idx = 0;
    for (int i = 0; i < a->num && g_nnav < NAVMAX; i++) {
        void* s = ((void**)a->data)[i]; void* c = s ? *(void**)((u8*)s + O_SlotContent) : 0;
        if (!c || OBJ_CLASS(c) != cls || !self_visible(c)) continue;
        g_nav[g_nnav].w = c; g_nav[g_nnav].parent = w; g_nav[g_nnav].idx = idx++; g_nav[g_nnav].sig = item_sig(c); g_nnav++;
    }
}
static void nav_snapshot(int dir) {
    g_nnav = 0;
    if (g_fightQuiet) return;
    for (int i = 0; i < g_nroots; i++) {
        void* r = g_roots[i];
        if (!g_rootOk[i] || !ue_valid(r) || !self_visible(r)) continue;
        walk(r, nav_groups_cb, 0, 0, 1);
    }
    g_navDir = dir; g_navT = now_ms(); g_navPending = 1;
}
static void nav_check(void) {
    if (!g_navPending || now_ms() - g_navT < 300) return;
    g_navPending = 0;
    if (g_selT > g_navT || g_screenT > g_navT) return;          // anderes Verfahren war schneller
    void* best = 0; int changedTotal = 0;
    for (int i = 0; i < g_nnav; i++) {
        if (!ue_valid(g_nav[i].w)) continue;
        int changed = item_sig(g_nav[i].w) != g_nav[i].sig;
        if (!changed) continue;
        changedTotal++;
        // geaenderte Eintraege derselben Gruppe sammeln
        int lo = i, hi = i, n = 0, first = -1, last = -1, cnt = 0;
        for (int k = 0; k < g_nnav; k++) if (g_nav[k].parent == g_nav[i].parent) { cnt++; if (ue_valid(g_nav[k].w) && item_sig(g_nav[k].w) != g_nav[k].sig) { n++; if (first < 0) first = k; last = k; } }
        (void)lo; (void)hi;
        if (n == 1) { best = g_nav[first].w; break; }
        if (n == 2) {
            int fwd = (g_navDir == 2 || g_navDir == 3);            // runter oder rechts
            int wrap = g_nav[first].idx == 0 && g_nav[last].idx == cnt - 1 && cnt > 2;
            int pick = fwd ? (wrap ? first : last) : (wrap ? last : first);
            best = g_nav[pick].w; break;
        }
    }
    if (S.devlog) prot_write("auswahl", "Navigation Richtung %d: %d Eintraege beobachtet, %d geaendert", g_navDir, g_nnav, changedTotal);
    if (best && !g_fightQuiet && is_visible_up(best)) announce_item(best, "Navigation", 0);
}

// ---------------------------------------------------------------- Bildschirmtext-Unterschiede
#define TMAP 8192
static struct { void* w; u32 h; u64 seen; u64 changed; u8 changes; u8 hid; u64 mutedUntil; } g_tm[TMAP];
static int g_firstPass = 1;
static char* g_dpend[16]; static int g_ndpend; static u64 g_dpendT;
static int in_sel(void* w) { for (int a = 0; a < g_nselW; a++) if (g_selW[a] == w) return 1; return 0; }
// Hat ein Vorfahr (oder das Widget selbst) diesen Teil im Klassen- bzw. Objektnamen?
static int ancestor_has(void* w, const char* sub, int objName) {
    for (int d = 0; w && d < 40; d++) {
        char n[128]; if (objName) ue_name(w, n, sizeof n); else ue_class_name(w, n, sizeof n);
        if (str_has_i(n, sub)) return 1;
        w = parent_of(w);
    }
    return 0;
}
// Bildschirmtexte, die nie von selbst gesprochen werden
static int diff_blocked(void* w) {
    // Kampf: Ergebnistafel (Bonus, Punkte, Statistik) schweigt, Siegerspruch (telop) bleibt
    if ((g_scene == 23 || g_scene == 24) && ancestor_has(w, "Result", 0) && !ancestor_has(w, "telop", 0)) return 1;
    // Reihenfolge: Namensschilder und Erledigt-Marken sagt der Mod selbst, die Gegnerseite schweigt
    if (g_scene == 17 && g_orderLayout) {
        if (ancestor_has(w, "plate_A", 0) || ancestor_has(w, "replace", 0)) return 1;
        if (ancestor_has(w, g_myPlayer == 1 ? "OrderSelect_side_L" : "OrderSelect_side_R", 1)) return 1;
    }
    return 0;
}
static int cost_text(void* w, char* out, int cap) {
    out[0] = 0;
    if (!w || !ue_valid(w) || !is_visible_up(w) || !painted(w)) return 0;
    char t[200]; if (!widget_text(w, obj_flags(w), t, sizeof t)) return 0;
    str_cpy(out, cap, t); return out[0] != 0;
}
static void costume_announce(u64 now) {
    char col[16], val[64];
    int hasCol = cost_text(g_costColW, col, sizeof col), hasVal = cost_text(g_costValW, val, sizeof val);
    if (!hasCol && !hasVal) return;
    int opening = now - g_costOpenT < 2500;
    SB sb = { 0 };
    int colNum = hasCol && str_is_number(col) ? atoi_s(col) : -1;
    char colS[32]; if (colNum >= 0) fmt(colS, sizeof colS, L("Farbe %d", "color %d"), colNum); else str_cpy(colS, sizeof colS, col);
    if (opening) {
        g_costOpenT = 0;
        if (hasVal) sb_addf(&sb, L("Kostüm und Farbe wählen: Kostüm %s", "Choose costume and color: costume %s"), val);
        else sb_add(&sb, L("Farbauswahl", "Color select"));
        if (hasCol) sb_addf(&sb, ", %s", colS);
        sb_add(&sb, L(". Links und rechts wechseln die Farbe, A bestätigt.", ". Left and right change the color, A confirms."));
    } else {
        if (hasVal && !str_eq(val, g_costLastVal)) sb_addf(&sb, L("Kostüm %s", "costume %s"), val);
        if (hasCol && !str_eq(col, g_costLastCol)) { if (sb.n) sb_add(&sb, ", "); sb_add(&sb, colS); }
    }
    str_cpy(g_costLastCol, sizeof g_costLastCol, hasCol ? col : "");
    str_cpy(g_costLastVal, sizeof g_costLastVal, hasVal ? val : "");
    if (sb.n) {
        say(sb_str(&sb), SAY_INTERRUPT | SAY_GAMELANG); mark_spoken(sb_str(&sb));
        str_cpy(g_selText, sizeof g_selText, sb_str(&sb)); g_selItem = 0; g_selT = now;
        prot_write("auswahl", "Kostüm/Farbe | %s", sb_str(&sb));
    }
    sb_free(&sb);
}
static void diff_screen(void) {
    u64 now = now_ms();
    // zurückgehaltene neue Texte sprechen, falls sie inzwischen nicht mit einer Auswahl gesagt wurden
    if (g_ndpend && now - g_dpendT >= 200) {
        SB s = { 0 }; int n = 0;
        for (int i = 0; i < g_ndpend; i++) {
            if (!g_fightQuiet && !recently_spoken(g_dpend[i], 20000) && n < 8) { if (s.n) sb_add(&s, ". "); sb_add(&s, g_dpend[i]); mark_spoken(g_dpend[i]); n++; }
            mem_free(g_dpend[i]);
        }
        if (n && g_ndpend > 8) sb_add(&s, L(". F2 liest alles.", ". F2 reads everything."));
        g_ndpend = 0;
        if (s.n) say(sb_str(&s), SAY_QUEUE | SAY_GAMELANG);
        sb_free(&s);
    }
    TextList l; l.n = 0;
    collect_screen(&l);
    int newCount = 0;
    char valueText[1300]; valueText[0] = 0;
    char selNew[1300]; selNew[0] = 0;
    for (int i = 0; i < l.n; i++) {
        void* w = l.w[i]; u32 h = str_hash(l.t[i]);
        u32 s = (u32)((u64)w >> 4) % TMAP; int slot = -1;
        for (int k = 0; k < 64; k++) { u32 j = (s + k) % TMAP; if (g_tm[j].w == w) { slot = j; break; } if (!g_tm[j].w || now - g_tm[j].seen > 8000) { slot = j; g_tm[j].w = w; g_tm[j].h = 0; g_tm[j].changes = 0; g_tm[j].hid = 0; g_tm[j].mutedUntil = 0; g_tm[j].changed = 0; g_tm[j].seen = 0; break; } }
        if (slot < 0) continue;
        int changedVisible = g_tm[slot].h && g_tm[slot].h != h && now - g_tm[slot].seen < 1500;
        int isNew = g_tm[slot].h != h || now - g_tm[slot].seen > 1500;
        // noch nie gezeichnet (verdeckt): später erneut prüfen, einmal protokollieren
        if (isNew && !g_firstPass && !painted(w)) {
            if (!g_tm[slot].hid && S.devlog) { char path[300]; ue_path(w, path, sizeof path); prot_write("texte", "(verdeckt) %s | %s", l.t[i], path); }
            g_tm[slot].hid = 1; g_tm[slot].h = 0; g_tm[slot].seen = now;
            continue;
        }
        g_tm[slot].hid = 0;
        if (changedVisible) {
            // Änderung eines sichtbaren Feldes: Zähler erkennen
            if (now - g_tm[slot].changed < 4000) g_tm[slot].changes++; else g_tm[slot].changes = 1;
            g_tm[slot].changed = now;
            // nur Zahlen und sehr kurze Texte gelten als Zähler (Zeit, Punkte), Hilfetexte nie
            if (g_tm[slot].changes > 3 && (str_is_number(l.t[i]) || str_len(l.t[i]) <= 4)) g_tm[slot].mutedUntil = now + 10000;
        }
        g_tm[slot].h = h; g_tm[slot].seen = now;
        if (!isNew) continue;
        newCount++;
        char path[300]; ue_path(w, path, sizeof path);
        prot_write("texte", "%s | %s", l.t[i], path);
        // Charakterauswahl: großer Name der gewählten Figur -> Namen lernen (nur wenn vorher kurz verweilt wurde)
        if (g_scene == 16 && g_lastCharId && now - g_lastCharT < 1500 && g_lastCharT - g_prevCharT > 1200) {
            char on[64]; ue_name(w, on, sizeof on);
            if (str_eq(on, "BP_TextBlock_charaName") && ancestor_has(w, g_myPlayer == 1 ? "charaInfo_R" : "charaInfo_L", 1)) battle_learn_name(g_lastCharId, l.t[i]);
        }
        if (g_firstPass || g_fightQuiet) continue;
        // Kostüm- und Farbauswahl nach der Figurenwahl: eigene Ansage ("Kostüm Standard, Farbe 1")
        if (g_scene == 16) {
            char on[64]; ue_name(w, on, sizeof on);
            int isCol = str_eq(on, "TextBlock_costume_color"), isVal = str_eq(on, "BP_TextBlock_costume_1");
            if (isCol || isVal || str_eq(on, "BP_TextBlock_costume") || str_eq(on, "BP_TextBlock_color")) {
                if (ancestor_has(w, g_myPlayer == 1 ? "charaInfo_R" : "charaInfo_L", 1)) {
                    if (isCol) g_costColW = w;
                    if (isVal) g_costValW = w;
                    g_costDirty = 1;
                }
                continue;
            }
        }
        // geänderter Wert der aktuellen Auswahl (z. B. Lautstärke 70% -> 75%): immer sofort
        if (changedVisible && S.menus && in_sel(w)) { if (valueText[0]) str_cat(valueText, sizeof valueText, ", "); str_cat(valueText, sizeof valueText, l.t[i]); continue; }
        // Auswahl ohne eigenen Text (z. B. Charakterauswahl): die neuen Texte nach der Bewegung sind die Auswahl
        if (S.menus && str_has_letter(l.t[i]) && (now - g_emptySelT < 900 || (g_navT && now - g_navT < 900 && now - g_navT >= 120 && g_selT < g_navT))) {
            int dupv = str_has_i(selNew, l.t[i]);
            if (!dupv && str_len(selNew) + str_len(l.t[i]) < (int)sizeof selNew - 4) { if (selNew[0]) str_cat(selNew, sizeof selNew, ", "); str_cat(selNew, sizeof selNew, l.t[i]); }
            continue;
        }
        if (!S.screentexts) continue;
        if (g_tm[slot].mutedUntil > now) continue;
        if (diff_blocked(w)) continue;
        // Name der gerade angesagten Auswahl nicht noch einmal (Charakterauswahl: "Terry, 46 von 75" und dann "TERRY BOGARD")
        if (g_selText[0] && now - g_selT < 2500) {
            char nm[64]; int k = 0; while (g_selText[k] && g_selText[k] != ',' && k < 63) { nm[k] = g_selText[k]; k++; } nm[k] = 0;
            if (k >= 3 && str_istarts(l.t[i], nm)) continue;
        }
        // weitere Einträge derselben Liste wie die aktuelle Auswahl (Hauptmenü beim Zurückkehren): nur die Auswahl zählt
        if (g_selItem && ue_valid(g_selItem) && in_other_entry(w, g_selItem)) continue;
        int skip = 0;
        if (now - g_annT < 1500) for (int a = 0; a < g_nann; a++) if (g_annW[a] == w) skip = 1;
        if (skip) continue;
        if (!str_has_letter(l.t[i])) continue;              // reine Zahlen/Zeichen
        if (recently_spoken(l.t[i], 20000)) continue;
        int dup = 0; for (int k = 0; k < g_ndpend; k++) if (str_eq(g_dpend[k], l.t[i])) dup = 1;
        if (dup) continue;
        if (g_ndpend < 16) { g_dpend[g_ndpend++] = str_dup(l.t[i]); g_dpendT = now; }
    }
    // Wert gerade schon mit der Auswahl gesagt ("CPU-Level, 1" und dann "1"): nicht wiederholen
    if (valueText[0] && !(now - g_selT < 700 && str_has_i(g_selText, valueText))) { say(valueText, SAY_INTERRUPT | SAY_GAMELANG); mark_spoken(valueText); str_cpy(g_selText, sizeof g_selText, valueText); g_valT = now; str_cpy(g_valText, sizeof g_valText, valueText); }
    if (selNew[0] && !g_fightQuiet) {
        say(selNew, (valueText[0] ? SAY_QUEUE : SAY_INTERRUPT) | SAY_GAMELANG); mark_spoken(selNew);
        str_cpy(g_selText, sizeof g_selText, selNew); g_selItem = 0;
        prot_write("auswahl", "Auswahl über neue Texte: %s", selNew);
    }
    if (newCount && S.devlog) prot_write("texte", "---- %d neue Texte", newCount);
    if (g_costDirty) { g_costDirty = 0; costume_announce(now); }
    g_firstPass = 0;
    tl_free(&l);
}

void ui_read_screen(void) {
    if (!g_uiReady) { say(L("Bildschirm noch nicht lesbar", "Screen not readable yet"), SAY_INTERRUPT); return; }
    TextList l; l.n = 0;
    collect_screen(&l);
    u8 vis[600]; int nvis = 0;
    for (int i = 0; i < l.n; i++) { vis[i] = (u8)painted(l.w[i]); nvis += vis[i]; }
    SB s = { 0 };
    int n = 0;
    for (int i = 0; i < l.n && n < 80; i++) {
        if (nvis && !vis[i]) continue;
        int dup = 0; for (int k = 0; k < i; k++) if (str_eq(l.t[k], l.t[i])) dup = 1;
        if (dup) continue;
        if (s.n) sb_add(&s, ". ");
        sb_add(&s, l.t[i]); n++;
    }
    if (!n) sb_add(&s, L("Kein Text sichtbar", "No text visible"));
    say(sb_str(&s), SAY_INTERRUPT | SAY_GAMELANG);
    prot_write("texte", "F2: %s", sb_str(&s));
    sb_free(&s); tl_free(&l);
}

// Entwickler: kompletten sichtbaren Baum protokollieren
static void dump_cb(void* w, u32 f, void* ctx, int depth) {
    (void)ctx;
    char cn[96], on[96], t[400]; t[0] = 0;
    ue_class_name(w, cn, sizeof cn); ue_name(w, on, sizeof on);
    widget_text(w, f, t, sizeof t);
    char ind[64]; int k = 0; for (; k < depth && k < 60; k++) ind[k] = ' '; ind[k] = 0;
    prot_write("baum", "%s%s (%s) vis=%d %s", ind, on, cn, *((u8*)w + O_Vis), t);
}
void ui_dump(void) {
    int old = S.devlog; S.devlog = 1;
    prot_write("baum", "==== Baum, %d Wurzeln, Szene %d", g_nroots, g_scene);
    for (int i = 0; i < g_nroots; i++) {
        void* r = g_roots[i]; if (!ue_valid(r)) continue;
        u8 p[8] = { 0 }; if (F_IsInViewport) ue_call(r, F_IsInViewport, p);
        char cn[96]; ue_class_name(r, cn, sizeof cn);
        prot_write("baum", "== Wurzel %s viewport=%d komponente=%d", cn, p[0], g_rootComp[i]);
        if (p[0] || g_rootComp[i]) walk(r, dump_cb, 0, 1, 0);
    }
    S.devlog = old;
    say(L("Bildschirmbaum gespeichert", "Screen tree saved"), SAY_INTERRUPT);
}

// ---------------------------------------------------------------- Szene
static int g_lastScene = -2;
static void update_scene(void) {
    if (!g_gameInstance || !ue_valid(g_gameInstance)) { g_gameInstance = 0; return; }
    if (!F_GetCurrentScene) return;
    u8 p[8] = { 0 }; ue_call(g_gameInstance, F_GetCurrentScene, p);
    g_scene = p[0];
    if (g_scene != g_lastScene) {
        void* rp = ue_prop(F_GetCurrentScene, "ReturnValue");
        char vn[64]; ue_enum_name(rp ? ue_prop_enum(rp) : 0, g_scene, vn, sizeof vn);
        logf("Szene: %d %s", g_scene, vn);
        g_lastScene = g_scene;
        g_sceneChangeT = now_ms();
    }
}

// ---------------------------------------------------------------- Reihenfolge der Teamkämpfer (Order Select)
// Jedes Namensschild zeigt eine Taste; die Tasten werden in der gewünschten Reihenfolge gedrückt.
static int g_ordIntro, g_ordSlot = -1, g_ordPick[3];
static u64 g_ordSeenT;
static char g_ordNames[2][3][64];
// Schild über Klasse oder Objektname "WBP_92_02_plate_A_<n>" (n = 0..2 bestimmt den Platz)
static void plate_cb(void* w, u32 f, void* ctx, int depth) {
    (void)f; (void)depth; void** pl = (void**)ctx;
    char on[96]; ue_name(w, on, sizeof on);
    int byName = str_istarts(on, "WBP_92_02_plate_A");
    if (!byName && !(C_OrderItem && ue_isa(w, C_OrderItem))) return;
    int l = str_len(on), k = -1;
    if (byName && l >= 2 && on[l - 2] == '_' && on[l - 1] >= '0' && on[l - 1] <= '2') k = on[l - 1] - '0';
    for (int i = 0; i < 3; i++) if (pl[i] == w) return;
    if (k >= 0 && !pl[k]) { pl[k] = w; return; }
    for (int i = 0; i < 3; i++) if (!pl[i]) { pl[i] = w; return; }
}
static int order_plates(void* side, void** pl) {
    pl[0] = pl[1] = pl[2] = 0;
    if (!side || !ue_valid(side)) return 0;
    // 1. natives Feld PlateArray
    if (O_PlateArray >= 0) {
        TArray* a = (TArray*)((u8*)side + O_PlateArray);
        if (a->data && a->num >= 1 && a->num <= 3) {
            int n = 0; for (int i = 0; i < a->num; i++) { void* x = ((void**)a->data)[i]; if (x && ue_valid(x)) pl[n++] = x; }
            if (n) return n;
        }
    }
    // 2. Felder WBP_92_02_plate_A_0..2 (gleicher Name, Nummer im FName)
    u32 idx = ue_fname_lookup("WBP_92_02_plate_A");
    if (idx) {
        int n = 0;
        for (void* st = OBJ_CLASS(side); st && n < 3; st = STRUCT_SUPER(st))
            for (void* pr = STRUCT_PROPS(st); pr && n < 3; pr = PROP_NEXT(pr)) {
                if (PROP_FNAME(pr) != idx) continue;
                u32 num = *(u32*)((u8*)pr + 0x2C); int k = num >= 1 && num <= 3 ? (int)num - 1 : n;
                void* x = *(void**)((u8*)side + PROP_OFFSET(pr));
                if (x && ue_valid(x) && k < 3 && !pl[k]) { pl[k] = x; n++; }
            }
        if (n) { int m = 0; void* t[3] = { 0, 0, 0 }; for (int i = 0; i < 3; i++) if (pl[i]) t[m++] = pl[i]; for (int i = 0; i < 3; i++) pl[i] = t[i]; return m; }
    }
    // 3. Baum durchsuchen (Klasse oder Name)
    walk(side, plate_cb, pl, 0, 0);
    { int m = 0; void* t[3] = { 0, 0, 0 }; for (int i = 0; i < 3; i++) if (pl[i]) t[m++] = pl[i]; for (int i = 0; i < 3; i++) pl[i] = t[i]; return m; }
}
static void first_text_cb(void* w, u32 f, void* ctx, int depth) {
    (void)depth; char* out = (char*)ctx;
    if (out[0] || !(f & (CF_TEXT | CF_RICH))) return;
    char t[200]; if (widget_text(w, f, t, sizeof t) && str_has_letter(t)) str_cpy(out, 64, t);
}
static void plate_name(void* pl, char* out) {
    out[0] = 0;
    if (!pl || !ue_valid(pl)) return;
    int o = ue_off(OBJ_CLASS(pl), "TextBlock_name");
    if (o >= 0) { void* tb = *(void**)((u8*)pl + o); char t[200]; if (tb && ue_valid(tb) && widget_text(tb, obj_flags(tb), t, sizeof t) && str_has_letter(t)) str_cpy(out, 64, t); }
    if (!out[0]) { o = ue_off(OBJ_CLASS(pl), "CharacterName"); if (o >= 0) { char t[200]; ue_text((u8*)pl + o, t, sizeof t); speakable(t, out, 64); if (!str_has_letter(out) || is_placeholder(out)) out[0] = 0; } }
    if (!out[0]) walk(pl, first_text_cb, out, 0, 0);
}
// Tastenbild des Schildes: Name der Textur (z. B. ..._XSX_A) in Worte, sonst Tastenart nach Index
static void glyph_word(const char* tex, char* out, int cap) {
    out[0] = 0;
    char t[128]; str_cpy(t, sizeof t, tex);
    for (char* q = t; *q; q++) if (*q >= 'A' && *q <= 'Z') *q += 32;
    char* tok[24]; int nt = 0; char* q = t;
    while (*q && nt < 24) { tok[nt++] = q; while (*q && *q != '_' && *q != '-' && *q != ' ') q++; if (*q) *q++ = 0; }
    static const struct { const char* k; const char* de; const char* en; } g[] = {
        { "a", "A", "A" }, { "b", "B", "B" }, { "x", "X", "X" }, { "y", "Y", "Y" }, { "lb", "LB", "LB" }, { "rb", "RB", "RB" }, { "lt", "LT", "LT" }, { "rt", "RT", "RT" },
        { "cross", "Kreuz", "Cross" }, { "circle", "Kreis", "Circle" }, { "square", "Viereck", "Square" }, { "triangle", "Dreieck", "Triangle" },
        { "l1", "L1", "L1" }, { "r1", "R1", "R1" }, { "l2", "L2", "L2" }, { "r2", "R2", "R2" } };
    for (int i = nt - 1; i >= 0; i--) {
        for (unsigned k = 0; k < sizeof g / sizeof g[0]; k++) if (str_eq(tok[i], g[k].k)) { fmt(out, cap, L("Taste %s", "button %s"), L(g[k].de, g[k].en)); return; }
    }
}
static void find_named_cb(void* w, u32 f, void* ctx, int depth) {
    (void)f; (void)depth; void** c = (void**)ctx;
    if (c[1]) return;
    char on[96]; ue_name(w, on, sizeof on);
    if (str_eq(on, (const char*)c[0])) c[1] = w;
}
static void plate_button(void* pl, char* out, int cap) {
    out[0] = 0;
    if (!pl || !ue_valid(pl)) return;
    void* sw = 0;
    if (O_PlateBtnSw >= 0) sw = *(void**)((u8*)pl + O_PlateBtnSw);
    if (!sw) { void* c[2] = { (void*)"turn_WidgetSwitcher_btn", 0 }; walk(pl, find_named_cb, c, 0, 0); sw = c[1]; }
    int idx = -1; char tex[128]; tex[0] = 0;
    if (sw && ue_valid(sw)) {
        idx = *(i32*)((u8*)sw + O_SwIndex);
        TArray* a = (TArray*)((u8*)sw + O_Slots);
        if (idx >= 0 && idx < a->num && a->data) {
            void* slot = ((void**)a->data)[idx]; void* c = slot ? *(void**)((u8*)slot + O_SlotContent) : 0;
            int ob = (c && ue_valid(c)) ? ue_off(OBJ_CLASS(c), "Brush") : -1;
            if (ob >= 0) {
                void* res = *(void**)((u8*)c + ob + 0x48);    // FSlateBrush.ResourceObject
                if (res && ue_valid(res)) ue_name(res, tex, sizeof tex);
            }
        }
    }
    if (tex[0]) glyph_word(tex, out, cap);
    if (!out[0] && idx >= 0 && idx < 4) { static const char* ids[4] = { "LP", "LK", "HP", "HK" }; str_cpy(out, cap, button_word(ids[idx])); }
    if (S.devlog) prot_write("auswahl", "Reihenfolge: Schild Taste Index %d, Bild %s -> %s", idx, tex[0] ? tex : "-", out);
}
// Ersatz: Namen und Schilder direkt aus dem Layout-Baum (TextBlock_name unter plate_A_<n> unter side_L/side_R)
static void* g_ordPlate[2][3];
static void order_layout_cb(void* w, u32 f, void* ctx, int depth) {
    (void)ctx; (void)depth;
    if (!(f & (CF_TEXT | CF_RICH))) return;
    char on[64]; ue_name(w, on, sizeof on);
    if (!str_istarts(on, "TextBlock_name")) return;
    int side = -1, idx = -1; void* plate = 0;
    for (void* x = parent_of(w); x && side < 0; x = parent_of(x)) {
        char n[96]; ue_name(x, n, sizeof n); int l = str_len(n);
        if (!plate && str_istarts(n, "WBP_92_02_plate_A")) { plate = x; idx = (l >= 2 && n[l - 2] == '_' && n[l - 1] >= '0' && n[l - 1] <= '2') ? n[l - 1] - '0' : -1; }
        if (str_has_i(n, "OrderSelect_side_L")) side = 0; else if (str_has_i(n, "OrderSelect_side_R")) side = 1;
    }
    if (side < 0 || idx < 0 || !plate) return;
    char t[200]; if (!widget_text(w, f, t, sizeof t) || !str_has_letter(t)) return;
    str_cpy(g_ordNames[side][idx], 64, t); g_ordPlate[side][idx] = plate;
}
static void order_tick(void) {
    if (g_scene != 17) { g_ordIntro = 0; g_ordSeenT = 0; g_nord = 0; g_ordSlot = -1; g_orderLayoutEv = 0; return; }
    void* lay = g_orderLayout && ue_valid(g_orderLayout) ? g_orderLayout : (g_orderLayoutEv && ue_valid(g_orderLayoutEv) ? g_orderLayoutEv : 0);
    if (!lay) return;
    if (!C_OrderSide) { C_OrderSide = ue_find_class("OrderSelectSide"); if (C_OrderSide) O_PlateArray = ue_off(C_OrderSide, "PlateArray"); }
    if (!C_OrderItem) { C_OrderItem = ue_find_class("OrderSelectItem"); if (C_OrderItem) O_PlateBtnSw = ue_off(C_OrderItem, "turn_WidgetSwitcher_btn"); }
    // Seiten notfalls über die Felder des Layouts
    if (!g_orderSide[0] || !ue_valid(g_orderSide[0])) { int o = ue_off(OBJ_CLASS(lay), "WBP_92_02_OrderSelect_side_L"); g_orderSide[0] = o >= 0 ? *(void**)((u8*)lay + o) : 0; }
    if (!g_orderSide[1] || !ue_valid(g_orderSide[1])) { int o = ue_off(OBJ_CLASS(lay), "WBP_92_02_OrderSelect_side_R"); g_orderSide[1] = o >= 0 ? *(void**)((u8*)lay + o) : 0; }
    u64 now = now_ms();
    if (!g_ordSeenT) { g_ordSeenT = now; g_ordPick[0] = g_ordPick[1] = g_ordPick[2] = -1; memset(g_ordNames, 0, sizeof g_ordNames); memset(g_ordPlate, 0, sizeof g_ordPlate); }
    int me = g_myPlayer == 1 ? 1 : 0;
    // Namen beider Seiten (alle 0,3 s)
    static u64 namesT;
    if (now - namesT > 300) {
        for (int sd = 0; sd < 2; sd++) { void* pl[3]; order_plates(g_orderSide[sd], pl); for (int i = 0; i < 3; i++) { char nm[64]; plate_name(pl[i], nm); if (nm[0]) str_cpy(g_ordNames[sd][i], 64, nm); } }
        if (!g_ordNames[0][0][0] || !g_ordNames[1][0][0]) walk(lay, order_layout_cb, 0, 0, 0);
        namesT = now;
    }
    // Ereignisse: Platz gewählt (SelectOrder), Taste/Kämpfer (Button), zurückgenommen (Cancel)
    for (int e = 0; e < g_nord; e++) {
        if (g_ord[e].player != me) continue;
        int k = g_ord[e].kind, ix = g_ord[e].idx;
        if (k == EV_ORD_SLOT) g_ordSlot = ix;
        else if (k == EV_ORD_BTN && ix >= 0 && ix < 3) {
            int slot = g_ordSlot >= 0 && g_ordSlot < 3 ? g_ordSlot : 0;
            g_ordPick[slot] = ix;
            SB sb = { 0 };
            char nmx[3][64];
            for (int q = 0; q < 3; q++) { if (g_ordNames[me][q][0]) str_cpy(nmx[q], 64, g_ordNames[me][q]); else fmt(nmx[q], 64, L("Kämpfer %d", "fighter %d"), q + 1); }
            sb_addf(&sb, L("%s auf Platz %d", "%s in slot %d"), nmx[ix], slot + 1);
            if (slot == 2 && g_ordPick[0] >= 0 && g_ordPick[1] >= 0)
                sb_addf(&sb, L(". Reihenfolge: %s, %s, %s", ". Order: %s, %s, %s"), nmx[g_ordPick[0]], nmx[g_ordPick[1]], nmx[g_ordPick[2]]);
            say(sb_str(&sb), SAY_INTERRUPT | SAY_GAMELANG); mark_spoken(sb_str(&sb));
            str_cpy(g_selText, sizeof g_selText, sb_str(&sb)); g_selItem = 0; g_selT = now;
            sb_free(&sb);
            g_ordSlot = -1;
        } else if (k == EV_ORD_CANCEL && ix >= 0 && ix < 3) {
            g_ordPick[ix] = -1;
            sayf(SAY_INTERRUPT, L("Platz %d zurückgenommen", "Slot %d undone"), ix + 1);
        }
    }
    g_nord = 0;
    // Einführung, sobald die Schilder beschriftet sind
    static u64 diagT;
    if (now - g_ordSeenT > 900 && now - diagT > 5000 && !g_ordIntro) {
        diagT = now; void* a[3]; void* b[3]; int na = order_plates(g_orderSide[0], a), nb = order_plates(g_orderSide[1], b);
        prot_write("auswahl", "Reihenfolge: Klassen %p/%p/%p PlateArray %x, Layout %p (Zählung %p, Ereignis %p), Seiten %p/%p, Schilder %d/%d, Namen '%s' '%s' '%s' / '%s' '%s' '%s', sichtbar %d",
                   C_OrderSelect, C_OrderSide, C_OrderItem, O_PlateArray, lay, g_orderLayout, g_orderLayoutEv, g_orderSide[0], g_orderSide[1], na, nb, g_ordNames[0][0], g_ordNames[0][1], g_ordNames[0][2], g_ordNames[1][0], g_ordNames[1][1], g_ordNames[1][2], is_visible_up(lay));
    }
    if (!g_ordIntro && now - g_ordSeenT > 900 && g_ordNames[me][0][0]) {
        g_ordIntro = 1;
        void* pl[3]; int n = order_plates(g_orderSide[me], pl);
        if (!n) { n = 0; for (int i = 0; i < 3; i++) if (g_ordPlate[me][i]) pl[n++] = g_ordPlate[me][i]; }
        SB sb = { 0 };
        sb_add(&sb, L("Reihenfolge festlegen: Drücke die Tasten deiner Kämpfer in der gewünschten Reihenfolge, zuerst den, der als Erster kämpft. ",
                      "Set the order: press your fighters' buttons in the order you want, first the one who fights first. "));
        for (int i = 0; i < n; i++) {
            char nm[64], bt[64]; plate_name(pl[i], nm); plate_button(pl[i], bt, sizeof bt);
            if (!nm[0] && i < 3) str_cpy(nm, 64, g_ordNames[me][i]);
            if (!nm[0]) continue;
            sb_addf(&sb, "%s: %s. ", nm, bt[0] ? bt : L("Taste unbekannt", "button unknown"));
        }
        int other = 0; for (int i = 0; i < 3; i++) if (g_ordNames[1 - me][i][0]) other++;
        if (other) {
            sb_add(&sb, L("Gegner: ", "Opponents: "));
            for (int i = 0, k = 0; i < 3; i++) if (g_ordNames[1 - me][i][0]) { if (k++) sb_add(&sb, ", "); sb_add(&sb, g_ordNames[1 - me][i]); }
            sb_add(&sb, ".");
        }
        say(sb_str(&sb), SAY_INTERRUPT | SAY_GAMELANG);
        str_cpy(g_selText, sizeof g_selText, sb_str(&sb)); g_selItem = 0;
        prot_write("auswahl", "Reihenfolge: %s", sb_str(&sb));
        sb_free(&sb);
    }
}

// ---------------------------------------------------------------- Takt
static u64 g_lastDiff, g_lastPoll, g_lastSceneCheck;
void ui_tick(void) {
    if (!g_uiReady) return;
    u64 now = now_ms();
    // Szenenwechsel: Widgets werden abgebaut; kurz nur die Szene prüfen (vermeidet Zugriffsfehler)
    if (now - g_travelT < 1500 || (g_sceneChangeT && now - g_sceneChangeT < 1000)) {
        if (now - g_lastSceneCheck > 300) { g_lastSceneCheck = now; update_scene(); }
        g_evn = 0; g_evTextN = 0; g_pendSel = 0; g_navPending = 0;
        return;
    }
    if (now - g_lastCensus > 700) { census(); g_lastCensus = now; update_scene(); }
    order_tick();
    process_events();
    if (now - g_lastPoll > 120) { poll_items(); poll_watched(); g_lastPoll = now; }
    nav_check();
    if (now - g_lastDiff > 250) { diff_screen(); g_lastDiff = now; }
}
