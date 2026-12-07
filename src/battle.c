// Kampfhilfen: Ortung, Treffer, Energie, Power, Status
#include "ue.h"

extern int g_scene;
void ui_set_my_player(int p);
static void *C_Hud, *C_Actor, *C_GState, *C_GInst;
static void *g_hud, *g_gstate, *g_ginst;
static void *F_HP, *F_Power, *F_Stun, *F_Guard, *F_IsStun, *F_GCrash, *F_Combo, *F_InCombo, *F_Round, *F_Time, *F_Wins, *F_Max, *F_CharID, *F_Order, *F_Counter, *F_StunPow;
static void *F_PlayerID, *F_Visible, *F_Loc, *F_Pause;
static int O_P1Op = -1, O_P2Op = -1;
static int g_bReady;
static u64 g_lastFind;

typedef struct { float x, y, z; } V3;
typedef struct {
    int active;
    float hp[2], power[2]; int stocks[2], maxmode[2], stun[2], gcrash[2], combo[2], incombo[2], counter[2];
    int round, time, wins[2], chars[2], order[2];
    V3 pos[2]; int havePos;
} BState;
static BState B, P;           // aktuell, vorher
static int g_me;              // 0/1
static int g_axis = 0;        // 0 = x, 1 = y
static float g_orient = 1;    // +1: Achse wächst nach rechts
static int g_orientKnown;
static float g_startDist = 0, g_maxDist = 0, g_groundZ[2];
static int g_side = 0;        // -1 Gegner links, +1 rechts
static int g_sidePend; static u64 g_sidePendT;   // neue Seite muss 150 ms stabil sein
// Seitenwechsel: drei helle Glockentöne (G6) aus der Richtung des Gegners (wie FFCotWAccess)
static void side_bells(int side, int delay) {
    float pan = side > 0 ? 0.95f : -0.95f;
    for (int i = 0; i < 3; i++) tone(1568, 260, pan, 0.6f * (S.locvol / 100.0f), 4, 1568, delay + i * 170);
}
static u64 g_nextLoc, g_sideSaidT, g_lowPulseT, g_hitT, g_dmgT;
static int g_lowSaid[2], g_lastRoundAnn = -1, g_jumpState, g_timeMax;
static int g_paused; static u64 g_pauseCheckT;
static int g_inBattlePrev;
static void* g_actors[2];
// Kampfbeginn: Ortung erst nach "Ready, Go" (Ansage-Animation go_in bzw. OnPlayerOperationStart der Bühne)
static int g_fightOn; static u64 g_roundStartT; static V3 g_startPos[2];
void battle_signal(int what) {
    if (what == 1 && !g_fightOn) { g_fightOn = 1; logf("Kampfbeginn (Go)"); }
    else if (what == 2 && g_fightOn) { g_fightOn = 0; logf("Rundenende (K.O. oder Zeit)"); }
}

// Namen aus dem Spiel. 0.1.5 bekam von GetShortCharaNameText nur "<missing String Table Entry>".
// Reihenfolge: GamePlayGameInstanceSubsystem.GetCharacterName (FullName), GetShortCharaNameText, in der Charakterauswahl gelernte Namen, eigene Tabelle.
static char g_cname[160][48]; static u8 g_cnameTried[160];
static int name_ok(const char* t) { return str_has_letter(t) && !str_has_i(t, "missing") && !str_has_i(t, "<") && !str_has_i(t, "String Table"); }
static void title_case(char* t) {
    int allUp = 1; for (char* q = t; *q; q++) if (*q >= 'a' && *q <= 'z') allUp = 0;
    if (!allUp) return;
    int start = 1;
    for (char* q = t; *q; q++) { if (*q >= 'A' && *q <= 'Z' && !start) *q += 32; start = (*q == ' ' || *q == '-' || *q == '.'); }
}
// Charakterauswahl: großer Name zur gerade gewählten Figur (ui.c)
void battle_learn_name(int id, const char* name) {
    if (id <= 0 || id >= 160 || !name_ok(name)) return;
    char t[48]; str_cpy(t, sizeof t, name); title_case(t);
    if (!str_eq(g_cname[id], t)) { str_cpy(g_cname[id], 48, t); logf("Name Figur %d gelernt: %s", id, t); }
}
static int game_char_name(int id, char* out, int cap) {
    if (id <= 0 || id >= 160) return 0;
    if (!g_cnameTried[id] && !g_cname[id][0]) {
        g_cnameTried[id] = 1;
        char t[96]; t[0] = 0;
        static void *fnFull, *sub, *subCls, *fnShort, *lib; static int init;
        if (!init) {
            init = 1;
            subCls = ue_find_class("GamePlayGameInstanceSubsystem"); if (subCls) fnFull = ue_func(subCls, "GetCharacterName");
            void* libCls = ue_find_class("UIBlueprintFunctionLibrary"); if (libCls) { fnShort = ue_func(libCls, "GetShortCharaNameText"); lib = ue_cdo(libCls); }
        }
        if (fnFull && subCls && (!sub || !ue_valid(sub))) sub = ue_first_instance(subCls);
        if (fnFull && sub && FUNC_PARMSSIZE(fnFull) <= 0x60) {
            u8 p[0x60]; memset(p, 0, sizeof p); p[0] = (u8)id;
            ue_call(sub, fnFull, p);
            char a[96], b[96]; ue_text(p + 0x38, t, sizeof t); ue_text(p + 0x8, a, sizeof a); ue_text(p + 0x20, b, sizeof b);
            str_clean(t); str_clean(a); str_clean(b);
            logf("Name Figur %d (GetCharacterName): voll '%s', vorn '%s', hinten '%s'", id, t, a, b);
            if (!name_ok(t) && name_ok(a)) { str_cpy(t, sizeof t, a); if (name_ok(b)) { str_cat(t, sizeof t, " "); str_cat(t, sizeof t, b); } }
        }
        if (!name_ok(t) && fnShort && lib && FUNC_PARMSSIZE(fnShort) <= 64) {
            u8 p[64]; memset(p, 0, sizeof p); p[0] = (u8)id;
            ue_call(lib, fnShort, p);
            ue_text(p + 8, t, sizeof t); str_clean(t);
        }
        if (name_ok(t)) { title_case(t); str_cpy(g_cname[id], 48, t); logf("Name Figur %d: %s", id, t); }
    }
    if (!g_cname[id][0]) return 0;
    str_cpy(out, cap, g_cname[id]);
    return 1;
}

int ui_char_name(int id, char* out, int cap) {
    if (game_char_name(id, out, cap)) return 1;
    static const char* names[] = { "", "Benimaru", "Shun'ei", "Meitenkun", "Heidern", "Isla", "Dolores", "Kyo", "Iori", "Chizuru", "Kukri", "Ash", "Elisabeth",
        "Krohnen", "Kula", "Angel", "Yashiro", "Shermie", "Chris", "K'", "Maxima", "Whip", "Ramon", "King of Dinosaurs", "Antonov", "Leona", "Ralf", "Clark",
        "Terry", "Andy", "Joe", "Ryo", "Robert", "King", "Yuri", "Mai", "Athena", "Luong", "Blue Mary", "Vanessa", "", "", "", "Rock Howard", "B. Jenet" };
    out[0] = 0;
    if (id > 0 && id < (int)(sizeof names / sizeof names[0]) && names[id][0]) { str_cpy(out, cap, names[id]); return 1; }
    if (id >= 43) { fmt(out, cap, L("Zusatzkämpfer %d", "DLC fighter %d"), id - 42); return 1; }
    if (id == 40 || id == 41 || id == 42) { str_cpy(out, cap, L("Endgegner", "Boss")); return 1; }
    return 0;
}

static void find_funcs(void) {
    C_Hud = ue_find_class("BattleHudValueGetter");
    C_Actor = ue_find_class("BattleActor");
    C_GState = ue_find_class("FightingGameState");
    C_GInst = ue_find_class("SceneMgtGameInstance");
    if (C_Hud) {
        F_HP = ue_func(C_Hud, "GetGaugeHP"); F_Power = ue_func(C_Hud, "GetPowerGauge"); F_Stun = ue_func(C_Hud, "IsStun"); F_Guard = ue_func(C_Hud, "GetGuard");
        F_IsStun = F_Stun; F_GCrash = ue_func(C_Hud, "IsGuardCrash"); F_Combo = ue_func(C_Hud, "GetCombo"); F_InCombo = ue_func(C_Hud, "IsDuringCombo");
        F_Round = ue_func(C_Hud, "GetCurrentRound"); F_Time = ue_func(C_Hud, "GetCurrentBattleTime"); F_Wins = ue_func(C_Hud, "GetWinCount");
        F_Max = ue_func(C_Hud, "IsClimaxMode"); F_CharID = ue_func(C_Hud, "GetCharacterID"); F_Order = ue_func(C_Hud, "GetOrder"); F_Counter = ue_func(C_Hud, "IsCounterDamaged");
        F_StunPow = ue_func(C_Hud, "GetStunPower");
    }
    if (C_Actor) { F_PlayerID = ue_func(C_Actor, "GetPlayerID"); F_Visible = ue_func(C_Actor, "IsActorVisible"); F_Loc = ue_func(C_Actor, "K2_GetActorLocation"); }
    if (C_GState) { O_P1Op = ue_off(C_GState, "P1OperationType"); O_P2Op = ue_off(C_GState, "P2OperationType"); }
    if (C_GInst) F_Pause = ue_func(C_GInst, "IsOpenPauseMenu");
    logf("Kampf: Hud %p HP %p Power %p Actor %p Loc %p PlayerID %p GameState %p (Op %x/%x)", C_Hud, F_HP, F_Power, C_Actor, F_Loc, F_PlayerID, C_GState, O_P1Op, O_P2Op);
    g_bReady = C_Hud && F_HP && C_Actor && F_Loc && F_PlayerID;
}

// zwei Floats/Bools/Ints p1,p2 aus einer Getter-Funktion
static int call2(void* fn, u8* out, int sz) {
    if (!fn || !g_hud) return 0;
    memset(out, 0, sz);
    return ue_call(g_hud, fn, out);
}
static void bool2(void* fn, int* a, int* b) {
    u8 p[16]; *a = *b = 0;
    if (!fn || !call2(fn, p, 16)) return;
    void* pa = 0; void* pb = 0; int k = 0;
    for (void* pr = STRUCT_PROPS(fn); pr; pr = PROP_NEXT(pr)) { if (k == 0) pa = pr; else if (k == 1) pb = pr; k++; }
    if (pa) *a = ue_prop_bool(pa, p);
    if (pb) *b = ue_prop_bool(pb, p);
}

static int g_wantChar[2];
static void find_objects(void) {
    if (!C_Hud) find_funcs();
    if (!g_bReady) return;
    if (!g_hud || !ue_valid(g_hud)) { g_hud = ue_first_instance(C_Hud); if (!g_hud) g_hud = ue_cdo(C_Hud); }
    if (C_GState && (!g_gstate || !ue_valid(g_gstate))) g_gstate = ue_first_instance(C_GState);
    if (C_GInst && (!g_ginst || !ue_valid(g_ginst))) g_ginst = ue_first_instance(C_GInst);
    g_actors[0] = g_actors[1] = 0;
    static int offChar = -2;
    if (offChar == -2) offChar = ue_off(C_Actor, "m_characterID");
    void* vis1[2] = { 0, 0 };
    int n = ue_num_objects();
    for (int i = 0; i < n; i++) {
        void* o = ue_object_at(i);
        if (!o || (OBJ_FLAGS(o) & (RF_CDO | RF_ARCHETYPE))) continue;
        if (!ue_class_isa(OBJ_CLASS(o), C_Actor)) continue;
        u8 p[8] = { 0 }; ue_call(o, F_PlayerID, p);
        int id = p[0];
        if (id > 1) continue;
        // Teamkampf: den Kämpfer nehmen, dessen Figur das HUD gerade meldet
        if (offChar >= 0 && g_wantChar[id] && *((u8*)o + offChar) == g_wantChar[id]) { g_actors[id] = o; continue; }
        int vis = 1;
        if (F_Visible) { u8 q[8] = { 0 }; ue_call(o, F_Visible, q); vis = q[0]; }
        if (vis && !vis1[id]) vis1[id] = o;
    }
    for (int k = 0; k < 2; k++) if (!g_actors[k]) g_actors[k] = vis1[k];
}

static int my_side(void) {
    if (S.myside == 1) return 0;
    if (S.myside == 2) return 1;
    if (g_gstate && ue_valid(g_gstate) && O_P1Op >= 0) {
        int a = *((u8*)g_gstate + O_P1Op), b = *((u8*)g_gstate + O_P2Op);
        static int la = -1, lb = -1;
        if (a != la || b != lb) { logf("Steuerung: Spieler 1 Typ %d, Spieler 2 Typ %d (0 Mensch, 1 online, 2 CPU)", a, b); la = a; lb = b; }
        if (a == 0) return 0;                    // Mensch
        if (b == 0) return 1;
    }
    return 0;
}

int battle_active(void) { return B.active; }
// Kampf läuft wirklich (nicht Pause, nicht nach dem K.O.): für die Stummschaltung der Menütexte
static u64 g_koSince;
int battle_fighting(void) {
    if (!B.active || g_paused) return 0;
    if (B.hp[0] > 0 && B.hp[1] > 0) { g_koSince = 0; return 1; }
    if (!g_koSince) g_koSince = now_ms();
    return now_ms() - g_koSince < 8000;    // Rundenwechsel: weiter still; danach Ergebnisbildschirm
}
int battle_online(void) {
    if (g_gstate && ue_valid(g_gstate) && O_P1Op >= 0) return *((u8*)g_gstate + O_P1Op) == 1 || *((u8*)g_gstate + O_P2Op) == 1;
    return 0;
}

static int read_state(BState* s) {
    memset(s, 0, sizeof *s);
    if (!g_bReady || !g_hud) return 0;
    if (g_scene != 23 && g_scene != 24 && g_scene != -1) return 0;
    if (!g_actors[0] || !g_actors[1] || !ue_valid(g_actors[0]) || !ue_valid(g_actors[1])) return 0;
    u8 p[64];
    if (call2(F_HP, p, 16)) { s->hp[0] = ((float*)p)[0]; s->hp[1] = ((float*)p)[1]; }
    if (F_Power && call2(F_Power, p, 32)) {
        s->power[0] = ((float*)p)[0]; s->power[1] = ((float*)p)[1]; s->stocks[0] = ((i32*)p)[2]; s->stocks[1] = ((i32*)p)[3];
    }
    bool2(F_IsStun, &s->stun[0], &s->stun[1]);
    bool2(F_GCrash, &s->gcrash[0], &s->gcrash[1]);
    bool2(F_Max, &s->maxmode[0], &s->maxmode[1]);
    bool2(F_InCombo, &s->incombo[0], &s->incombo[1]);
    bool2(F_Counter, &s->counter[0], &s->counter[1]);
    if (F_Combo && call2(F_Combo, p, 16)) { s->combo[0] = ((i32*)p)[0]; s->combo[1] = ((i32*)p)[1]; }
    if (F_Round && call2(F_Round, p, 8)) s->round = ((i32*)p)[0];
    if (F_Time && call2(F_Time, p, 8)) s->time = ((i32*)p)[0];
    if (F_Wins && call2(F_Wins, p, 16)) { s->wins[0] = ((i32*)p)[0]; s->wins[1] = ((i32*)p)[1]; }
    if (F_CharID && call2(F_CharID, p, 8)) { s->chars[0] = p[0]; s->chars[1] = p[1]; }
    if (F_Order && call2(F_Order, p, 16)) { s->order[0] = ((i32*)p)[0]; s->order[1] = ((i32*)p)[1]; }
    for (int k = 0; k < 2; k++) {
        u8 q[16] = { 0 }; ue_call(g_actors[k], F_Loc, q);
        s->pos[k] = *(V3*)q;
    }
    s->havePos = 1;
    s->active = 1;
    return 1;
}

static float fabsf_(float v) { return v < 0 ? -v : v; }
static float axis_of(V3 v) { return g_axis == 0 ? v.x : v.y; }
static float lvol(void) { return (float)S.locvol / 100.0f; }

static int g_roundPending;
// ---------------------------------------------------------------- Ducken des Gegners
static int rel_side(void);
// Das Spiel meldet kein Ducken. Darum Kopfhöhe am Skelett des Gegners (wie FFCotWAccess 0.1.5):
// Höhe = GetSocketLocation(Kopfknochen).z - K2_GetComponentLocation.z; Stehhöhe = größte Höhe am Boden je Runde.
static void *C_Skel, *F_Owner, *F_NumBones, *F_BoneName, *F_Sock, *F_CompLoc;
static int O_BoneIdx = -1, O_BoneRet = -1, O_SockName = -1, O_SockRet = -1, O_NumRet = -1, O_OwnRet = -1, O_CompRet = -1, g_crInit;
static void* g_crMesh; static void* g_crActor; static u32 g_crHead[2];
static float g_crH, g_crH0; static int g_crState, g_crSearched; static u64 g_crLowT;
static void crouch_init(void) {
    if (g_crInit) return; g_crInit = 1;
    C_Skel = ue_find_class("SkeletalMeshComponent");
    void* c = ue_find_class("ActorComponent"); if (c) F_Owner = ue_func(c, "GetOwner");
    c = ue_find_class("SkinnedMeshComponent"); if (c) { F_NumBones = ue_func(c, "GetNumBones"); F_BoneName = ue_func(c, "GetBoneName"); }
    c = ue_find_class("SceneComponent"); if (c) { F_Sock = ue_func(c, "GetSocketLocation"); F_CompLoc = ue_func(c, "K2_GetComponentLocation"); }
    if (F_BoneName) { O_BoneIdx = ue_off(F_BoneName, "BoneIndex"); O_BoneRet = ue_off(F_BoneName, "ReturnValue"); }
    if (F_Sock) { O_SockName = ue_off(F_Sock, "InSocketName"); O_SockRet = ue_off(F_Sock, "ReturnValue"); }
    if (F_NumBones) O_NumRet = ue_off(F_NumBones, "ReturnValue");
    if (F_Owner) O_OwnRet = ue_off(F_Owner, "ReturnValue");
    if (F_CompLoc) O_CompRet = ue_off(F_CompLoc, "ReturnValue");
    logf("Ducken: Skelett %p Owner %p Knochen %p/%p Socket %p (%x/%x) Komponente %p", C_Skel, F_Owner, F_NumBones, F_BoneName, F_Sock, O_SockName, O_SockRet, F_CompLoc);
}
static int crouch_ready(void) { return C_Skel && F_NumBones && F_BoneName && F_Sock && F_CompLoc && O_BoneIdx >= 0 && O_BoneRet >= 0 && O_SockName >= 0 && O_SockRet >= 0 && O_NumRet >= 0 && O_CompRet >= 0; }
static void crouch_round_reset(void) { g_crH0 = 0; g_crState = 0; g_crLowT = 0; }
// Skelett des Gegners mit den meisten Knochen und einem Kopfknochen suchen
static void crouch_find(void* actor) {
    g_crMesh = 0; g_crActor = actor; g_crSearched = 1; crouch_round_reset();
    crouch_init();
    if (!crouch_ready() || !actor) { logf("Ducken: Funktionen fehlen"); return; }
    void* best = 0; int bestBones = 0; u32 bestHead[2] = { 0, 0 }; char bestName[64] = "";
    int n = ue_num_objects();
    for (int i = 0; i < n; i++) {
        void* o = ue_object_at(i);
        if (!o || (OBJ_FLAGS(o) & (RF_CDO | RF_ARCHETYPE)) || !ue_isa(o, C_Skel)) continue;
        void* own = OBJ_OUTER(o);
        if (own != actor && F_Owner && O_OwnRet >= 0) { u8 p[16] = { 0 }; if (ue_call(o, F_Owner, p)) own = *(void**)(p + O_OwnRet); }
        if (own != actor) continue;
        u8 p[16] = { 0 }; if (!ue_call(o, F_NumBones, p)) continue;
        int nb = *(i32*)(p + O_NumRet);
        if (nb <= bestBones || nb > 2000) continue;
        // Kopfknochen: Name endet auf "head"
        u32 head[2] = { 0, 0 }; char hn[64] = "";
        for (int b = 0; b < nb && b < 600; b++) {
            u8 q[32] = { 0 }; *(i32*)(q + O_BoneIdx) = b;
            if (!ue_call(o, F_BoneName, q)) break;
            u32 idx = *(u32*)(q + O_BoneRet), num = *(u32*)(q + O_BoneRet + 4);
            char bn[64]; if (!ue_fname_str(idx, num, bn, sizeof bn)) continue;
            if (str_iends(bn, "head")) { head[0] = idx; head[1] = num; str_cpy(hn, sizeof hn, bn); break; }
        }
        if (!head[0]) continue;
        best = o; bestBones = nb; bestHead[0] = head[0]; bestHead[1] = head[1]; str_cpy(bestName, sizeof bestName, hn);
    }
    if (!best) { logf("Ducken: kein Skelett mit Kopfknochen beim Gegner gefunden"); return; }
    g_crMesh = best; g_crHead[0] = bestHead[0]; g_crHead[1] = bestHead[1];
    char mn[96]; ue_name(best, mn, sizeof mn);
    logf("Ducken: Gegner-Mesh %s, %d Knochen, Kopf %s", mn, bestBones, bestName);
}
static int crouch_height(float* h) {
    if (!g_crMesh || !ue_valid(g_crMesh)) return 0;
    u8 p[64] = { 0 }; *(u32*)(p + O_SockName) = g_crHead[0]; *(u32*)(p + O_SockName + 4) = g_crHead[1];
    if (!ue_call(g_crMesh, F_Sock, p)) return 0;
    V3 head = *(V3*)(p + O_SockRet);
    u8 q[32] = { 0 }; if (!ue_call(g_crMesh, F_CompLoc, q)) return 0;
    V3 base = *(V3*)(q + O_CompRet);
    *h = head.z - base.z;
    return 1;
}
// je Takt: Ducken erkennen und Ton von der Seite des Gegners
static void crouch_tick(u64 now) {
    int op = 1 - g_me;
    void* act = g_actors[op];
    if (!act) return;
    if (act != g_crActor || (g_crMesh && !ue_valid(g_crMesh))) crouch_find(act);
    if (!g_crMesh) return;
    float h; if (!crouch_height(&h)) return;
    g_crH = h;
    float dz = B.pos[op].z - g_groundZ[op];
    int ground = dz < 15;
    int recentHit = now - g_hitT < 1500;      // nach Treffern (Niederschlag) keine Fehlalarme
    if (ground && !g_crState && !recentHit && h > g_crH0) g_crH0 = h;
    if (!S.crouchtone || !g_fightOn || g_crH0 < 20 || B.hp[op] <= 0) { if (!ground) g_crState = 0; return; }
    if (!g_crState) {
        if (ground && !recentHit && h < g_crH0 * 0.70f) {
            if (!g_crLowT) g_crLowT = now;
            else if (now - g_crLowT >= 60) { g_crState = 1; g_crLowT = 0; tone(380, 120, rel_side() * 0.8f, 0.6f * lvol(), 1, 170, 0); }
        } else g_crLowT = 0;
    } else if (!ground || h > g_crH0 * 0.80f) g_crState = 0;
}

static void round_start(void) {
    // erst wenn Figuren und Positionen gesetzt sind (beim Laden und Kämpferwechsel stehen sie kurz bei 0)
    float dx = B.pos[1].x - B.pos[0].x, dy = B.pos[1].y - B.pos[0].y;
    int zero = (fabsf_(B.pos[0].x) < 1 && fabsf_(B.pos[0].y) < 1) || (fabsf_(B.pos[1].x) < 1 && fabsf_(B.pos[1].y) < 1);
    if (!B.chars[0] || !B.chars[1] || zero || (fabsf_(dx) < 1 && fabsf_(dy) < 1)) { g_roundPending = 1; return; }
    g_roundPending = 0;
    // Ausrichtung nur einmal je Kampf lernen, aus einer echten Startaufstellung:
    // Spieler 1 steht links, beide gleich weit von der Mitte, 100 bis 500 Einheiten auseinander
    if (!g_orientKnown) {
        int ax = fabsf_(dx) >= fabsf_(dy) ? 0 : 1;
        float d = ax == 0 ? dx : dy;
        float mid = ax == 0 ? B.pos[0].x + B.pos[1].x : B.pos[0].y + B.pos[1].y;
        if (fabsf_(d) >= 100 && fabsf_(d) <= 500 && fabsf_(mid) < fabsf_(d) * 0.25f) {
            g_axis = ax; g_orient = d > 0 ? 1.0f : -1.0f; g_orientKnown = 1; g_startDist = fabsf_(d);
            if (g_maxDist < g_startDist * 2.5f) g_maxDist = g_startDist * 2.5f;
            logf("Ausrichtung gelernt: Achse %c, Richtung %d, Startabstand %d", ax ? 'y' : 'x', (int)g_orient, (int)g_startDist);
        } else { g_roundPending = 1; return; }
    }
    g_groundZ[0] = B.pos[0].z; g_groundZ[1] = B.pos[1].z;
    g_lowSaid[0] = g_lowSaid[1] = 0;
    g_side = 0; g_sidePend = 0; g_timeMax = B.time;
    crouch_round_reset();
    g_roundStartT = now_ms(); g_startPos[0] = B.pos[0]; g_startPos[1] = B.pos[1];
    logf("Rundenbeginn %d: Achse %c, Richtung %d, Abstand %d, P1 (%d %d %d) P2 (%d %d %d), Figuren %d/%d, ich P%d",
        B.round + 1, g_axis ? 'y' : 'x', (int)g_orient, (int)g_startDist, (int)B.pos[0].x, (int)B.pos[0].y, (int)B.pos[0].z, (int)B.pos[1].x, (int)B.pos[1].y, (int)B.pos[1].z, B.chars[0], B.chars[1], g_me + 1);
    if (S.roundinfo && B.round != g_lastRoundAnn) {
        char a[64], b[64];
        ui_char_name(B.chars[g_me], a, sizeof a); ui_char_name(B.chars[1 - g_me], b, sizeof b);
        if (a[0] && b[0]) sayf(SAY_QUEUE, L("Runde %d: %s gegen %s", "Round %d: %s versus %s"), B.round + 1, a, b);
        else sayf(SAY_QUEUE, L("Runde %d", "Round %d"), B.round + 1);
        g_lastRoundAnn = B.round;
    }
}

static int rel_side(void) {
    float d = (axis_of(B.pos[1 - g_me]) - axis_of(B.pos[g_me])) * g_orient;
    if (d > 8) return 1;
    if (d < -8) return -1;
    return 0;
}
static float rel_dist(void) { return fabsf_(axis_of(B.pos[1 - g_me]) - axis_of(B.pos[g_me])); }

static const char* dist_word(float d) {
    if (g_startDist <= 0) return "";
    float r = d / g_startDist;
    if (r < 0.45f) return L("ganz nah", "very close");
    if (r < 0.8f) return L("nah", "close");
    if (r < 1.4f) return L("mittel", "mid range");
    return L("weit", "far");
}

// Tonhöhe des Peiltons: voller Gegner hoch, geschwächter Gegner tief
static float loc_freq(float hp) {
    if (!S.locpitch) return 520;
    if (hp < 0) hp = 0; if (hp > 1) hp = 1;
    return 260 + 420 * hp;                  // 680 Hz voll ... 260 Hz fast besiegt
}
// Abstand zwischen zwei Peiltönen: ganz nah 60 ms, Startabstand 360 ms, weit bis 1 s
static int loc_interval(float d) {
    float sd = g_startDist > 50 ? g_startDist : 240;
    int iv = 60 + (int)(300.0f * d / sd);
    return iv > 1000 ? 1000 : iv;
}
static void locator(u64 now) {
    if (!S.locator || g_paused || !g_orientKnown || !g_fightOn) return;
    if (B.hp[0] <= 0 || B.hp[1] <= 0) return;
    if (now < g_nextLoc) return;
    float d = rel_dist();
    float mx = g_maxDist > 1 ? g_maxDist : 1000;
    float r = d / mx; if (r > 1) r = 1;
    g_nextLoc = now + loc_interval(d);
    int side = rel_side();
    float pan = side * (0.35f + 0.6f * (r * 1.6f > 1 ? 1 : r * 1.6f));
    float f = loc_freq(B.hp[1 - g_me]);
    float dz = B.pos[1 - g_me].z - g_groundZ[1 - g_me];
    if (dz > 40) f *= 1.5f;                 // Gegner in der Luft: höher
    tone(f, 45, pan, 0.55f * lvol(), 0, f * 0.8f, 0);
}

static void check_events(u64 now) {
    int me = g_me, op = 1 - g_me;
    // Seitenwechsel
    int side = g_fightOn ? rel_side() : 0;
    if (side && !g_side) g_side = side;
    if (side && side != g_side) {
        if (g_sidePend != side) { g_sidePend = side; g_sidePendT = now; }
        else if (now - g_sidePendT >= 150) {
            g_side = side; g_sidePend = 0;
            if (S.sideswitch) side_bells(side, 0);
            if (S.sideswitch >= 2 && now - g_sideSaidT > 1200) { say(side > 0 ? L("Gegner rechts", "Opponent right") : L("Gegner links", "Opponent left"), SAY_INTERRUPT | SAY_NOREPEAT); g_sideSaidT = now; }
        }
    } else g_sidePend = 0;
    // Sprung des Gegners
    float dz = B.pos[op].z - g_groundZ[op];
    if (B.pos[op].z < g_groundZ[op]) g_groundZ[op] = B.pos[op].z;
    if (S.jumptone && g_fightOn) {
        if (!g_jumpState && dz > 60) { g_jumpState = 1; tone(500, 90, rel_side() * 0.8f, 0.6f * lvol(), 0, 950, 0); }
        else if (g_jumpState && dz < 15) g_jumpState = 0;
    }
    // Treffer
    if (S.hittones) {
        if (B.hp[me] < P.hp[me] - 0.001f && now - g_dmgT > 90) { tone(190, 110, 0, 0.6f, 2, 120, 0); g_dmgT = now; }
        if (B.hp[op] < P.hp[op] - 0.001f && now - g_hitT > 90) { tone(900, 55, rel_side() * 0.7f, 0.45f, 1, 700, 0); g_hitT = now; }
    }
    // wenig Energie
    if (S.healthwarn) {
        if (B.hp[me] > 0 && B.hp[me] < 0.25f && !g_lowSaid[me]) { g_lowSaid[me] = 1; say(L("Wenig Energie", "Low health"), SAY_QUEUE | SAY_NOREPEAT); }
        if (B.hp[op] > 0 && B.hp[op] < 0.25f && !g_lowSaid[op]) { g_lowSaid[op] = 1; say(L("Gegner fast besiegt", "Opponent almost defeated"), SAY_QUEUE | SAY_NOREPEAT); }
        if (S.lowpulse && B.hp[me] > 0 && B.hp[me] < 0.25f && now - g_lowPulseT > 2500) { tone(110, 160, 0, 0.5f, 0, 100, 0); g_lowPulseT = now; }
    }
    // Power-Balken
    if (S.powerinfo) {
        if (B.stocks[me] > P.stocks[me]) { tone(880, 70, 0, 0.5f, 0, 0, 0); tone(1320, 90, 0, 0.5f, 0, 0, 70); sayf(SAY_QUEUE | SAY_NOREPEAT, L("Power %d", "Power %d"), B.stocks[me]); }
        if (B.maxmode[me] && !P.maxmode[me]) { tone(660, 80, 0, 0.6f, 1, 1320, 0); say(L("MAX-Modus", "MAX mode"), SAY_QUEUE | SAY_NOREPEAT); }
        if (!B.maxmode[me] && P.maxmode[me]) tone(990, 120, 0, 0.4f, 1, 440, 0);
        if (B.maxmode[op] && !P.maxmode[op]) say(L("Gegner im MAX-Modus", "Opponent in MAX mode"), SAY_QUEUE | SAY_NOREPEAT);
    }
    // Benommen, Deckung gebrochen
    if (S.stuninfo) {
        if (B.stun[op] && !P.stun[op]) say(L("Gegner benommen! Angreifen!", "Opponent stunned! Attack!"), SAY_INTERRUPT | SAY_NOREPEAT);
        if (B.stun[me] && !P.stun[me]) say(L("Benommen! Schnell Tasten drücken!", "Stunned! Mash buttons!"), SAY_INTERRUPT | SAY_NOREPEAT);
        if (B.gcrash[op] && !P.gcrash[op]) say(L("Deckung des Gegners gebrochen", "Opponent guard crushed"), SAY_INTERRUPT | SAY_NOREPEAT);
        if (B.gcrash[me] && !P.gcrash[me]) say(L("Deckung gebrochen", "Guard crushed"), SAY_INTERRUPT | SAY_NOREPEAT);
    }
    // Combo
    if (S.comboinfo) {
        static int best[2];
        for (int k = 0; k < 2; k++) if (B.combo[k] > best[k]) best[k] = B.combo[k];
        if (P.incombo[me] && !B.incombo[me]) { if (best[me] >= S.combomin) sayf(SAY_QUEUE | SAY_NOREPEAT, L("%d Treffer", "%d hits"), best[me]); best[me] = 0; }
        if (P.incombo[op] && !B.incombo[op]) best[op] = 0;
    }
    // Zeit
    if (B.time > g_timeMax) g_timeMax = B.time;
    if (S.timewarn && B.time != P.time && g_timeMax > 0 && g_timeMax <= 100) {
        if (P.time > 30 && B.time <= 30 && B.time > 0) say(L("Noch 30 Sekunden", "30 seconds left"), SAY_QUEUE | SAY_NOREPEAT);
        if (P.time > 10 && B.time <= 10 && B.time > 0) say(L("Noch 10 Sekunden", "10 seconds left"), SAY_QUEUE | SAY_NOREPEAT);
    }
    // Rundenende über Siege
    if (S.roundinfo) {
        if (B.wins[me] > P.wins[me]) say(L("Runde gewonnen", "Round won"), SAY_QUEUE | SAY_NOREPEAT);
        if (B.wins[op] > P.wins[op]) say(L("Runde verloren", "Round lost"), SAY_QUEUE | SAY_NOREPEAT);
    }
    // Rohdaten für die Auswertung
    if (B.stun[0] != P.stun[0] || B.stun[1] != P.stun[1] || B.counter[0] != P.counter[0] || B.counter[1] != P.counter[1] || B.stocks[0] != P.stocks[0] || B.stocks[1] != P.stocks[1] || B.wins[0] != P.wins[0] || B.wins[1] != P.wins[1] || B.round != P.round)
        prot_write("kampf", "HP %d/%d Power %d/%d Max %d/%d Stun %d/%d Crash %d/%d Konter %d/%d Combo %d/%d (%d/%d) Runde %d Zeit %d Siege %d/%d Pos P1 %d %d %d P2 %d %d %d",
            (int)(B.hp[0] * 100), (int)(B.hp[1] * 100), B.stocks[0], B.stocks[1], B.maxmode[0], B.maxmode[1], B.stun[0], B.stun[1], B.gcrash[0], B.gcrash[1], B.counter[0], B.counter[1],
            B.combo[0], B.combo[1], B.incombo[0], B.incombo[1], B.round, B.time, B.wins[0], B.wins[1],
            (int)B.pos[0].x, (int)B.pos[0].y, (int)B.pos[0].z, (int)B.pos[1].x, (int)B.pos[1].y, (int)B.pos[1].z);
}

static u64 g_lastTick;
void battle_tick(void) {
    u64 now = now_ms();
    if (now - g_lastTick < 30) return;
    g_lastTick = now;
    int sceneBattle = (g_scene == 23 || g_scene == 24 || g_scene == -1);
    if (!sceneBattle) { if (B.active) logf("Kampf beendet"); B.active = 0; g_inBattlePrev = 0; g_orientKnown = 0; g_lastRoundAnn = -1; g_maxDist = 0; g_fightOn = 0; g_roundStartT = 0; g_crActor = 0; g_crMesh = 0; return; }
    if (!g_actors[0] || !g_actors[1] || !ue_valid(g_actors[0]) || !ue_valid(g_actors[1]) || now - g_lastFind > 3000) { find_objects(); g_lastFind = now; }
    if (!g_bReady) return;
    if (now - g_pauseCheckT > 400) {
        g_pauseCheckT = now; g_paused = 0;
        if (F_Pause && g_ginst && ue_valid(g_ginst)) { u8 p[8] = { 0 }; ue_call(g_ginst, F_Pause, p); g_paused = p[0] != 0; }
    }
    if (g_menuOpen) g_paused = 1;
    static BState T; static u64 lastValid;
    if (!read_state(&T)) { if (now - lastValid > 2000) B.active = 0; return; }
    // Übergang (Kämpferwechsel, Laden): Positionen 0 - Daten verwerfen, letzten gültigen Stand behalten
    int zeroPos = (fabsf_(T.pos[0].x) < 1 && fabsf_(T.pos[0].y) < 1 && fabsf_(T.pos[0].z) < 1) || (fabsf_(T.pos[1].x) < 1 && fabsf_(T.pos[1].y) < 1 && fabsf_(T.pos[1].z) < 1);
    g_wantChar[0] = T.chars[0]; g_wantChar[1] = T.chars[1];
    if (B.active && (T.chars[0] != B.chars[0] || T.chars[1] != B.chars[1])) { find_objects(); g_lastFind = now; }
    if (zeroPos && B.active) return;
    lastValid = now;
    P = B;
    B = T;
    g_me = my_side();
    ui_set_my_player(g_me);
    if (!g_inBattlePrev || !P.active) { if (!g_inBattlePrev) { logf("Kampf erkannt, ich bin Spieler %d", g_me + 1); g_fightOn = 0; } g_inBattlePrev = 1; P = B; round_start(); return; }
    // neue Runde: Rundenzahl geändert oder beide Energien wieder voll
    if (B.round != P.round || (B.hp[0] >= 0.999f && B.hp[1] >= 0.999f && (P.hp[0] < 0.99f || P.hp[1] < 0.99f))) round_start();
    if (!g_orientKnown || g_roundPending) round_start();
    if (rel_dist() > g_maxDist) g_maxDist = rel_dist();
    // Rundenende: K.O. oder Zeit abgelaufen
    if (g_fightOn && (B.hp[0] <= 0 || B.hp[1] <= 0 || (B.time == 0 && P.time > 0 && g_timeMax > 0))) battle_signal(2);
    // Ersatz, falls keine Go-Ansage kommt (z. B. Training): Schaden, eigene Bewegung oder 25 s nach Rundenbeginn
    if (!g_fightOn && g_orientKnown && !g_roundPending && g_roundStartT && B.hp[0] > 0 && B.hp[1] > 0 && P.hp[0] > 0 && P.hp[1] > 0) {
        float mv = fabsf_(axis_of(B.pos[g_me]) - axis_of(g_startPos[g_me]));
        const char* why = 0;
        if (B.hp[0] < P.hp[0] - 0.001f || B.hp[1] < P.hp[1] - 0.001f) why = "Schaden";
        else if (mv > 40) why = "Bewegung";
        else if (now - g_roundStartT > 25000) why = "Zeit";
        if (why) { g_fightOn = 1; logf("Kampfbeginn erkannt über %s", why); }
    }
    if (!g_paused) { check_events(now); locator(now); crouch_tick(now); }
}

void battle_status(void) {
    if (!B.active) { say(L("Kein Kampf", "Not in battle"), SAY_INTERRUPT); return; }
    int me = g_me, op = 1 - g_me;
    char a[64], b[64]; ui_char_name(B.chars[me], a, sizeof a); ui_char_name(B.chars[op], b, sizeof b);
    SB s = { 0 };
    sb_addf(&s, L("Du%s%s: %d Prozent, Power %d", "You%s%s: %d percent, power %d"), a[0] ? " " : "", a, (int)(B.hp[me] * 100 + 0.5f), B.stocks[me]);
    if (B.maxmode[me]) sb_add(&s, L(", MAX-Modus", ", MAX mode"));
    sb_addf(&s, L(". Gegner%s%s: %d Prozent, Power %d", ". Opponent%s%s: %d percent, power %d"), b[0] ? " " : "", b, (int)(B.hp[op] * 100 + 0.5f), B.stocks[op]);
    if (B.maxmode[op]) sb_add(&s, L(", MAX-Modus", ", MAX mode"));
    sb_addf(&s, L(". Runde %d", ". Round %d"), B.round + 1);
    if (B.time > 0 && B.time < 1000) sb_addf(&s, L(", Zeit %d", ", time %d"), B.time);
    sb_addf(&s, L(", Siege %d zu %d", ", wins %d to %d"), B.wins[me], B.wins[op]);
    say(sb_str(&s), SAY_INTERRUPT);
    sb_free(&s);
}

void battle_position(void) {
    if (!B.active) { say(L("Kein Kampf", "Not in battle"), SAY_INTERRUPT); return; }
    int side = rel_side();
    float dz = B.pos[1 - g_me].z - g_groundZ[1 - g_me];
    char t[200];
    fmt(t, sizeof t, "%s, %s%s%s", side > 0 ? L("Gegner rechts", "Opponent right") : side < 0 ? L("Gegner links", "Opponent left") : L("Gegner direkt bei dir", "Opponent on top of you"),
        dist_word(rel_dist()), dz > 40 ? L(", in der Luft", ", in the air") : "", g_crState ? L(", duckt", ", crouching") : "");
    say(t, SAY_INTERRUPT);
    logf("Position: Abstand %d (Start %d, max %d), Höhe Gegner %d, Kopf %d/%d duckt %d", (int)rel_dist(), (int)g_startDist, (int)g_maxDist, (int)dz, (int)g_crH, (int)g_crH0, g_crState);
}

void battle_tone_test(void) {
    say(L("Gegner links, weit, volle Energie", "Opponent left, far, full health"), SAY_INTERRUPT);
    float f0 = loc_freq(1.0f), f1 = loc_freq(0.15f);
    int t = 1800;
    for (int i = 0; i < 3; i++) { tone(f0, 45, -0.9f, 0.55f * lvol(), 0, f0 * 0.8f, t); t += 900; }
    for (int i = 0; i < 6; i++) { tone(f0, 45, 0.5f, 0.55f * lvol(), 0, f0 * 0.8f, t); t += 150; }
    for (int i = 0; i < 8; i++) { tone(f0, 45, 0.35f, 0.55f * lvol(), 0, f0 * 0.8f, t); t += 70; }
    tone(f0 * 1.5f, 45, 0.5f, 0.55f * lvol(), 0, f0 * 1.2f, t + 200); t += 900;
    for (int i = 0; i < 5; i++) { tone(f1, 45, 0.5f, 0.55f * lvol(), 0, f1 * 0.8f, t); t += 150; }
    t += 700;
    side_bells(-1, t); t += 1200;
    tone(380, 120, 0.8f, 0.6f * lvol(), 1, 170, t); t += 900;
    tone(500, 90, 0.8f, 0.6f * lvol(), 0, 950, t); t += 900;
    tone(900, 55, 0.7f, 0.45f, 1, 700, t); t += 700;
    tone(190, 110, 0, 0.6f, 2, 120, t); t += 800;
    tone(880, 70, 0, 0.5f, 0, 0, t); tone(1320, 90, 0, 0.5f, 0, 0, t + 70);
    say(S.locpitch ? L("Danach rechts mittel, rechts nah, ganz nah, Gegner in der Luft, dann Gegner fast besiegt: tiefer Ton. Je näher, desto schneller. Dann Seitenwechsel: drei Glocken, Gegner duckt, Gegner springt, Treffer, eigener Schaden, Power-Balken.",
                       "Then right mid range, close, very close, opponent in the air, then opponent almost defeated: lower tone. The closer, the faster. Then side switch: three bells, opponent crouches, opponent jumps, hit, damage taken, power stock.")
                     : L("Danach rechts mittel, rechts nah, ganz nah, Gegner in der Luft. Je näher, desto schneller. Dann Seitenwechsel: drei Glocken, Gegner duckt, Gegner springt, Treffer, eigener Schaden, Power-Balken.",
                       "Then right mid range, close, very close, opponent in the air. The closer, the faster. Then side switch: three bells, opponent crouches, opponent jumps, hit, damage taken, power stock."), SAY_QUEUE);
}
