// Unreal Engine 4.26: Objektliste, Namen, Reflexion, ProcessEvent
#include "ue.h"

int g_ueReady;
void* g_processEvent;
void (*o_ProcessEvent)(void*, void*, void*);
volatile int g_inOwnCall;
static u8* g_objChunksPtr;   // Adresse von FChunkedFixedUObjectArray::Objects
static i32* g_objNum;
static u8* g_namePool;
static u8* g_textBase; static u64 g_textSize;
static u8* g_rdataBase; static u64 g_rdataSize;

void ui_on_event(void* obj, void* fn, void* parms);   // ui.c

// ---------------------------------------------------------------- Mustersuche
static void sections(void) {
    u8* b = (u8*)GetModuleHandleW(0);
    u32 pe = *(u32*)(b + 0x3C);
    u16 n = *(u16*)(b + pe + 6), opt = *(u16*)(b + pe + 20);
    u8* sh = b + pe + 24 + opt;
    for (int i = 0; i < n; i++, sh += 40) {
        u32 vs = *(u32*)(sh + 8), va = *(u32*)(sh + 12);
        if (!memcmp(sh, ".text", 6)) { g_textBase = b + va; g_textSize = vs; }
        if (!memcmp(sh, ".rdata", 7)) { g_rdataBase = b + va; g_rdataSize = vs; }
    }
}
// Muster als Text "40 55 ?? 57"
static int parse_pat(const char* s, u8* pat, u8* mask) {
    int n = 0;
    while (*s) {
        while (*s == ' ') s++;
        if (!*s) break;
        if (*s == '?') { pat[n] = 0; mask[n] = 0; n++; s++; if (*s == '?') s++; continue; }
        int v = 0;
        for (int k = 0; k < 2; k++) { char c = *s++; v = v * 16 + (c >= 'a' ? c - 'a' + 10 : c >= 'A' ? c - 'A' + 10 : c - '0'); }
        pat[n] = (u8)v; mask[n] = 1; n++;
    }
    return n;
}
static u8* scan(u8* from, u8* to, const char* ps, int nth) {
    u8 pat[128], mask[128]; int n = parse_pat(ps, pat, mask);
    for (u8* p = from; p + n <= to; p++) {
        if (p[0] != pat[0]) continue;
        int k = 1; while (k < n && (!mask[k] || p[k] == pat[k])) k++;
        if (k == n) { if (nth-- == 0) return p; }
    }
    return 0;
}
static u8* rip(u8* insn, int dispOff, int len) { return insn + len + *(i32*)(insn + dispOff); }

// ---------------------------------------------------------------- Objekte
int ue_num_objects(void) { return g_objNum ? *g_objNum : 0; }
static u8* item_at(int i) {
    u8** chunks = *(u8***)g_objChunksPtr;
    if (!chunks) return 0;
    u8* chunk = chunks[i >> 16];
    if (!chunk) return 0;
    return chunk + (i & 0xFFFF) * 24;
}
void* ue_object_at(int i) {
    if (i < 0 || i >= ue_num_objects()) return 0;
    u8* it = item_at(i); if (!it) return 0;
    void* o = *(void**)it;
    if (!o) return 0;
    u32 fl = *(u32*)(it + 8);
    if (fl & ((1u << 29) | (1u << 28))) return 0;   // PendingKill, Unreachable
    return o;
}
int ue_valid(void* obj) {
    if (!obj || (u64)obj < 0x10000 || (u64)obj > 0x7FFFFFFFFFFFull) return 0;
    int ok; u64 v = probe_read64((u8*)obj + 0x8, &ok);   // Flags und Index, ohne Absturz bei freigegebenem Speicher
    if (!ok) return 0;
    i32 i = (i32)(v >> 32);
    return ue_object_at(i) == obj;
}

// ---------------------------------------------------------------- Namen
int ue_fname_str(u32 idx, u32 num, char* out, int cap) {
    out[0] = 0;
    if (!g_namePool) return 0;
    u32 block = idx >> 16, off = (idx & 0xFFFF) * 2;
    if (block >= 8192) return 0;
    u8* bp = ((u8**)(g_namePool + 0x10))[block];
    if (!bp) return 0;
    u8* e = bp + off;
    u16 h = *(u16*)e;
    int wide = h & 1, len = h >> 6;
    int o = 0;
    if (wide) { o = w_to_u8((wchar*)(e + 2), len, out, cap); }
    else { for (int i = 0; i < len && o < cap - 1; i++) out[o++] = (char)e[2 + i]; out[o] = 0; }
    if (num) { char t[16]; fmt(t, 16, "_%u", num - 1); str_cat(out, cap, t); o = str_len(out); }
    return o;
}
const char* ue_name(void* obj, char* buf, int cap) { ue_fname_str(OBJ_FNAME(obj), OBJ_FNUM(obj), buf, cap); return buf; }
const char* ue_class_name(void* obj, char* buf, int cap) { void* c = OBJ_CLASS(obj); if (!c) { buf[0] = 0; return buf; } return ue_name(c, buf, cap); }
int ue_name_is(void* obj, const char* s) { char b[256]; ue_name(obj, b, sizeof b); return str_eq(b, s); }

// FName-Index zu einem Text suchen (linear durch den Namensspeicher)
// Namensindex: alle ANSI-Namen des FNamePool in einer Hashtabelle (ohne Groß-/Kleinschreibung), wird fortlaufend ergaenzt
#define NH_CAP (1u << 21)
static u32* g_nh; static u32 g_nhCount; static u32 g_nhBlock, g_nhOff; static int g_nhFull;
static u32 lhash(const u8* p, int n) { u32 h = 2166136261u; for (int i = 0; i < n; i++) { u8 c = p[i]; if (c >= 'A' && c <= 'Z') c += 32; h ^= c; h *= 16777619u; } return h; }
static int ieq_n(const u8* a, const char* b, int n) { for (int i = 0; i < n; i++) { u8 x = a[i], y = (u8)b[i]; if (x >= 'A' && x <= 'Z') x += 32; if (y >= 'A' && y <= 'Z') y += 32; if (x != y) return 0; } return 1; }
static void nh_update(void) {
    if (!g_namePool || g_nhFull) return;
    if (!g_nh) { g_nh = (u32*)mem_alloc(NH_CAP * 4); if (!g_nh) { g_nhFull = 1; return; } }
    u8** blocks = (u8**)(g_namePool + 0x10);
    for (;;) {
        u32 curBlock = *(volatile u32*)(g_namePool + 8), cursor = *(volatile u32*)(g_namePool + 12);
        if (g_nhBlock > curBlock || g_nhBlock >= 8192) return;
        u8* bp = blocks[g_nhBlock];
        if (!bp) return;
        u32 end = (g_nhBlock == curBlock) ? cursor : 0x20000;
        while (g_nhOff + 2 <= end) {
            u16 h = *(volatile u16*)(bp + g_nhOff);
            int wide = h & 1, len = h >> 6;
            if (!len) break;
            if (!wide) {
                if (g_nhCount > NH_CAP / 10 * 7) { g_nhFull = 1; logf("UE: Namensindex voll"); return; }
                u32 hv = lhash(bp + g_nhOff + 2, len), slot = hv & (NH_CAP - 1);
                while (g_nh[slot]) slot = (slot + 1) & (NH_CAP - 1);
                g_nh[slot] = ((g_nhBlock << 16) | (g_nhOff >> 1)) + 1;
                g_nhCount++;
            }
            g_nhOff += (2 + (wide ? len * 2 : len) + 1) & ~1u;
        }
        if (g_nhBlock == curBlock) return;          // später weiter
        g_nhBlock++; g_nhOff = 0;
    }
}
static u32 fname_lookup_linear(const char* s);
u32 ue_fname_lookup(const char* s) {
    if (!g_namePool) return 0;
    int sl = str_len(s);
    if (g_nhFull) return fname_lookup_linear(s);
    nh_update();
    u32 hv = lhash((const u8*)s, sl), slot = hv & (NH_CAP - 1);
    u8** blocks = (u8**)(g_namePool + 0x10);
    while (g_nh && g_nh[slot]) {
        u32 idx = g_nh[slot] - 1;
        u8* e = blocks[idx >> 16] + (idx & 0xFFFF) * 2;
        u16 h = *(u16*)e;
        if ((h >> 6) == sl && ieq_n(e + 2, s, sl)) return idx;
        slot = (slot + 1) & (NH_CAP - 1);
    }
    return g_nhFull ? fname_lookup_linear(s) : 0;
}
static u32 fname_lookup_linear(const char* s) {
    if (!g_namePool) return 0;
    int sl = str_len(s);
    u32 curBlock = *(u32*)(g_namePool + 8);
    for (u32 b = 0; b <= curBlock && b < 8192; b++) {
        u8* bp = ((u8**)(g_namePool + 0x10))[b];
        if (!bp) break;
        u32 end = (b == curBlock) ? *(u32*)(g_namePool + 12) : 0x20000;
        u32 o = 0;
        while (o + 2 <= end) {
            u16 h = *(u16*)(bp + o);
            int wide = h & 1, len = h >> 6;
            if (len == 0) break;
            if (!wide && len == sl && ieq_n(bp + o + 2, s, sl)) return (b << 16) | (o >> 1);
            u32 sz = 2 + (wide ? len * 2 : len);
            o += (sz + 1) & ~1u;
        }
    }
    return 0;
}

void ue_path(void* obj, char* out, int cap) {
    void* chain[16]; int n = 0;
    for (void* o = obj; o && n < 16; o = OBJ_OUTER(o)) chain[n++] = o;
    out[0] = 0;
    for (int i = n - 1; i >= 0; i--) {
        char b[128]; ue_name(chain[i], b, sizeof b);
        if (out[0]) str_cat(out, cap, i == n - 2 ? "." : ":");
        str_cat(out, cap, b);
    }
}

// ---------------------------------------------------------------- Klassen und Eigenschaften
#define CLS_CACHE 256
static struct { u32 h; void* cls; } g_clsCache[CLS_CACHE];
void* ue_find_class(const char* name) {
    u32 h = str_hash(name);
    for (int i = 0; i < CLS_CACHE; i++) {
        if (!g_clsCache[i].h) break;
        if (g_clsCache[i].h == h && ue_valid(g_clsCache[i].cls)) return g_clsCache[i].cls;
    }
    u32 idx = ue_fname_lookup(name);
    if (!idx) return 0;
    int n = ue_num_objects();
    for (int i = 0; i < n; i++) {
        void* o = ue_object_at(i);
        if (!o || OBJ_FNAME(o) != idx || OBJ_FNUM(o)) continue;
        void* c = OBJ_CLASS(o);
        if (!c) continue;
        char cn[64]; ue_name(c, cn, sizeof cn);
        if (!str_ends(cn, "Class")) continue;
        for (int k = 0; k < CLS_CACHE; k++) if (!g_clsCache[k].h || g_clsCache[k].h == h) { g_clsCache[k].h = h; g_clsCache[k].cls = o; break; }
        return o;
    }
    return 0;
}
int ue_class_isa(void* cls, void* base) {
    for (int d = 0; cls && d < 64; d++, cls = STRUCT_SUPER(cls)) if (cls == base) return 1;
    return 0;
}
int ue_isa(void* obj, void* cls) { return obj && cls && ue_class_isa(OBJ_CLASS(obj), cls); }
int ue_class_isa_name(void* cls, const char* name) {
    u32 idx = ue_fname_lookup(name);
    if (!idx) return 0;
    for (int d = 0; cls && d < 64; d++, cls = STRUCT_SUPER(cls)) if (OBJ_FNAME(cls) == idx) return 1;
    return 0;
}

void* ue_prop(void* st, const char* name) {
    u32 idx = ue_fname_lookup(name);
    if (!idx) return 0;
    for (int d = 0; st && d < 64; d++, st = STRUCT_SUPER(st)) {
        for (void* p = STRUCT_PROPS(st); p; p = PROP_NEXT(p)) if (PROP_FNAME(p) == idx) return p;
    }
    return 0;
}
const char* ue_prop_type(void* prop, char* buf, int cap) {
    void* fc = PROP_CLASS(prop);
    if (!fc) { buf[0] = 0; return buf; }
    ue_fname_str(*(u32*)fc, 0, buf, cap);
    return buf;
}

#define OFF_CACHE 1024
static struct { void* cls; u32 h; i32 off; } g_offCache[OFF_CACHE];
int ue_off(void* cls, const char* name) {
    if (!cls) return -1;
    u32 h = str_hash(name);
    u32 slot = (u32)(((u64)cls >> 4) ^ h) % OFF_CACHE;
    for (int k = 0; k < 8; k++) {
        u32 s = (slot + k) % OFF_CACHE;
        if (g_offCache[s].cls == cls && g_offCache[s].h == h) return g_offCache[s].off;
        if (!g_offCache[s].cls) {
            void* p = ue_prop(cls, name);
            int off = p ? PROP_OFFSET(p) : -1;
            g_offCache[s].cls = cls; g_offCache[s].h = h; g_offCache[s].off = off;
            return off;
        }
    }
    void* p = ue_prop(cls, name);
    return p ? PROP_OFFSET(p) : -1;
}

void* ue_func(void* cls, const char* name) {
    u32 idx = ue_fname_lookup(name);
    if (!idx) return 0;
    for (int d = 0; cls && d < 64; d++, cls = STRUCT_SUPER(cls)) {
        for (void* f = STRUCT_CHILDREN(cls); f; f = FIELD_NEXT(f)) if (OBJ_FNAME(f) == idx) return f;
    }
    return 0;
}

void* ue_prop_enum(void* prop) {
    char t[64]; ue_prop_type(prop, t, sizeof t);
    if (str_eq(t, "ByteProperty")) return PROP_X78(prop);
    if (str_eq(t, "EnumProperty")) return PROP_X80(prop);
    return 0;
}
int ue_prop_bool(void* prop, void* base) {
    u8* p = (u8*)prop;
    u8 byteOff = p[0x79], fieldMask = p[0x7B];
    return (((u8*)base)[PROP_OFFSET(prop) + byteOff] & fieldMask) != 0;
}

// UEnum: Names = TArray<TPair<FName,int64>> bei +0x40
const char* ue_enum_name(void* en, i64 v, char* buf, int cap) {
    buf[0] = 0;
    if (!en) return buf;
    TArray* a = (TArray*)((u8*)en + 0x40);
    if (a->num < 0 || a->num > 4096 || !a->data) return buf;
    for (int i = 0; i < a->num; i++) {
        u8* e = (u8*)a->data + i * 16;
        if (*(i64*)(e + 8) == v) {
            ue_fname_str(*(u32*)e, *(u32*)(e + 4), buf, cap);
            // "EFoo::BAR" -> "BAR"
            int k = str_find_i(buf, "::");
            if (k >= 0) memmove(buf, buf + k + 2, str_len(buf + k + 2) + 1);
            return buf;
        }
    }
    return buf;
}

void* ue_first_instance(void* cls) {
    if (!cls) return 0;
    int n = ue_num_objects();
    for (int i = 0; i < n; i++) {
        void* o = ue_object_at(i);
        if (!o || (OBJ_FLAGS(o) & (RF_CDO | RF_ARCHETYPE))) continue;
        if (ue_class_isa(OBJ_CLASS(o), cls)) return o;
    }
    return 0;
}
void* ue_cdo(void* cls) {
    if (!cls) return 0;
    int n = ue_num_objects();
    for (int i = 0; i < n; i++) {
        void* o = ue_object_at(i);
        if (o && OBJ_CLASS(o) == cls && (OBJ_FLAGS(o) & RF_CDO)) return o;
    }
    return 0;
}

int ue_call(void* obj, void* fn, void* parms) {
    if (!obj || !fn || !o_ProcessEvent) return 0;
    g_inOwnCall++;
    o_ProcessEvent(obj, fn, parms);
    g_inOwnCall--;
    return 1;
}

int ue_fstr(void* fs, char* out, int cap) {
    FString* s = (FString*)fs;
    out[0] = 0;
    if (!s || !s->data || s->num <= 0 || s->num > 100000) return 0;
    // Zeichen sicher prüfen (Anfang und Ende), bevor sie gelesen werden
    int ok; probe_read64(s->data, &ok); if (!ok) return 0;
    if (s->num > 4) { probe_read64((u8*)(s->data + s->num) - 8, &ok); if (!ok) return 0; }
    return w_to_u8(s->data, s->num - 1, out, cap);
}
int ue_text(void* ft, char* out, int cap) {
    out[0] = 0;
    if (!ft) return 0;
    int ok; void* data = (void*)probe_read64(ft, &ok);     // sicheres Lesen (FFCotWAccess 0.1.1)
    if (!ok || !data) return 0;
    void** vt = (void**)probe_read64(data, &ok);
    if (!ok) return 0;
    if ((u8*)vt < g_rdataBase || (u8*)vt >= g_rdataBase + g_rdataSize) return 0;
    void* fnp = vt[2];
    if ((u8*)fnp < g_textBase || (u8*)fnp >= g_textBase + g_textSize) return 0;
    FString* s = ((FString * (*)(void*))fnp)(data);
    if (!s) return 0;
    return ue_fstr(s, out, cap);
}

// ---------------------------------------------------------------- ProcessEvent-Hook
static void hk_ProcessEvent(void* obj, void* fn, void* parms) {
    if (!g_inOwnCall && g_gameThread && GetCurrentThreadId() == g_gameThread) guarded_call((void*)ui_on_event, obj, fn, parms);
    o_ProcessEvent(obj, fn, parms);
}

int ue_init(void) {
    sections();
    if (!g_textBase) { logf("UE: .text nicht gefunden"); return 0; }
    // ProcessEvent (UE 4.26)
    u8* pe = scan(g_textBase, g_textBase + g_textSize,
        "40 55 56 57 41 54 41 55 41 56 41 57 48 81 EC ?? ?? 00 00 48 8D 6C 24 ?? 48 89 9D ?? ?? 00 00 48 8B 05 ?? ?? ?? ?? 48 33 C5 48 89 85 ?? ?? 00 00 8B 41 0C", 0);
    if (!pe) { logf("UE: ProcessEvent nicht gefunden"); return 0; }
    g_processEvent = pe;
    logf("UE: ProcessEvent bei %p (RVA %x)", pe, (u32)(pe - (u8*)GetModuleHandleW(0)));
    // im ProcessEvent: cmp eax,[rip+NumElements] und mov rax,[rip+Objects]; mov rcx,[rax+rcx*8]
    for (u8* p = pe + 0x30; p < pe + 0xA0; p++) {
        if (!g_objNum && p[0] == 0x3B && p[1] == 0x05) g_objNum = (i32*)rip(p, 2, 6);
        if (!g_objChunksPtr && p[0] == 0x48 && p[1] == 0x8B && p[2] == 0x05 && p[7] == 0x48 && p[8] == 0x8B && p[9] == 0x0C && p[10] == 0xC8) g_objChunksPtr = rip(p, 3, 7);
    }
    if (!g_objNum || !g_objChunksPtr) { logf("UE: GUObjectArray nicht gefunden"); return 0; }
    logf("UE: Objekte: %d (Liste %p)", *g_objNum, g_objChunksPtr);
    // FNamePool: lea rcx,[Pool]; call Ctor; mov byte [..],1 - Ctor verweist auf "ByteProperty"
    u8* bpStr = scan(g_rdataBase, g_rdataBase + g_rdataSize, "00 42 79 74 65 50 72 6F 70 65 72 74 79 00", 0);
    if (bpStr) bpStr++;
    u8* from = g_textBase;
    for (int k = 0; k < 256 && bpStr && !g_namePool; k++) {
        u8* p = scan(from, g_textBase + g_textSize, "48 8D 0D ?? ?? ?? ?? E8 ?? ?? ?? ?? C6 05 ?? ?? ?? ?? 01", 0);
        if (!p) break;
        from = p + 1;
        u8* ctor = rip(p + 7, 1, 5);
        if (ctor < g_textBase || ctor >= g_textBase + g_textSize) continue;
        for (u8* q = ctor; q < ctor + 0x400; q++) {
            if ((q[0] == 0x48 || q[0] == 0x4C) && q[1] == 0x8D && (q[2] & 0xC7) == 0x05 && rip(q, 3, 7) == bpStr) { g_namePool = rip(p, 3, 7); break; }
        }
    }
    if (!g_namePool) { logf("UE: FNamePool nicht gefunden"); return 0; }
    // Prüfung: Objekt 0 heißt meist "/Script/CoreUObject"
    void* o0 = ue_object_at(0);
    char nb[128]; nb[0] = 0;
    if (o0) ue_name(o0, nb, sizeof nb);
    char cn[64]; ue_fname_str(ue_fname_lookup("Class"), 0, cn, sizeof cn);
    logf("UE: FNamePool %p, Objekt 0 = %s, Test 'Class' = %s", g_namePool, nb, cn);
    if (!str_eq(cn, "Class")) { logf("UE: Namensspeicher passt nicht"); return 0; }
    // ProcessEvent einhaken (Prolog: 7 Push-Befehle + sub rsp,imm32 = 19 Bytes)
    static const u8 prolog[] = { 0x40, 0x55, 0x56, 0x57, 0x41, 0x54, 0x41, 0x55, 0x41, 0x56, 0x41, 0x57, 0x48, 0x81, 0xEC };
    if (!memcmp(pe, prolog, sizeof prolog) && hook_inline(pe, 19, (void*)hk_ProcessEvent, (void**)&o_ProcessEvent)) logf("UE: ProcessEvent eingehakt");
    else { logf("UE: ProcessEvent-Hook fehlgeschlagen"); o_ProcessEvent = (void (*)(void*, void*, void*))pe; }
    g_ueReady = 1;
    return 1;
}
