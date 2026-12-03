// Mini-Laufzeit: Speicher, Zeichenketten, Formatierung, UTF-8/UTF-16
#include "mod.h"

int _fltused = 0;

void* memset(void* d, int c, size_t n) { u8* p = (u8*)d; while (n--) *p++ = (u8)c; return d; }
void* memcpy(void* d, const void* s, size_t n) { u8* a = (u8*)d; const u8* b = (const u8*)s; while (n--) *a++ = *b++; return d; }
void* memmove(void* d, const void* s, size_t n) {
    u8* a = (u8*)d; const u8* b = (const u8*)s;
    if (a < b) { while (n--) *a++ = *b++; }
    else { a += n; b += n; while (n--) *--a = *--b; }
    return d;
}
int memcmp(const void* x, const void* y, size_t n) {
    const u8* a = (const u8*)x; const u8* b = (const u8*)y;
    for (size_t i = 0; i < n; i++) if (a[i] != b[i]) return a[i] - b[i];
    return 0;
}

static HANDLE g_heap;
void* mem_alloc(size_t n) { if (!g_heap) g_heap = GetProcessHeap(); return HeapAlloc(g_heap, 8 /*ZERO*/, n ? n : 1); }
void mem_free(void* p) { if (p) HeapFree(g_heap, 0, p); }
void* mem_realloc(void* p, size_t n) { if (!p) return mem_alloc(n); return HeapReAlloc(g_heap, 8, p, n ? n : 1); }

int str_len(const char* s) { int n = 0; if (!s) return 0; while (s[n]) n++; return n; }
int wstr_len(const wchar* s) { int n = 0; if (!s) return 0; while (s[n]) n++; return n; }
int str_cmp(const char* a, const char* b) { while (*a && *a == *b) { a++; b++; } return (u8)*a - (u8)*b; }
int str_eq(const char* a, const char* b) { return a && b && str_cmp(a, b) == 0; }
static char lc(char c) { return (c >= 'A' && c <= 'Z') ? c + 32 : c; }
int str_ieq(const char* a, const char* b) {
    if (!a || !b) return 0;
    while (*a && lc(*a) == lc(*b)) { a++; b++; }
    return *a == 0 && *b == 0;
}
int str_starts(const char* s, const char* p) { while (*p) { if (*s++ != *p++) return 0; } return 1; }
int str_istarts(const char* s, const char* p) { while (*p) { if (lc(*s++) != lc(*p++)) return 0; } return 1; }
int str_ends(const char* s, const char* e) { int a = str_len(s), b = str_len(e); return a >= b && str_cmp(s + a - b, e) == 0; }
int str_iends(const char* s, const char* e) { int a = str_len(s), b = str_len(e); return a >= b && str_ieq(s + a - b, e); }
int str_find_i(const char* s, const char* sub) {
    int n = str_len(s), m = str_len(sub);
    for (int i = 0; i + m <= n; i++) {
        int k = 0; while (k < m && lc(s[i + k]) == lc(sub[k])) k++;
        if (k == m) return i;
    }
    return -1;
}
int str_has_i(const char* s, const char* sub) { return str_find_i(s, sub) >= 0; }
void str_cpy(char* d, int cap, const char* s) {
    int i = 0; if (cap <= 0) return;
    if (s) while (s[i] && i < cap - 1) { d[i] = s[i]; i++; }
    d[i] = 0;
}
void str_cat(char* d, int cap, const char* s) { int n = str_len(d); if (n < cap) str_cpy(d + n, cap - n, s); }
char* str_dup(const char* s) { int n = str_len(s); char* p = (char*)mem_alloc(n + 1); memcpy(p, s, n); p[n] = 0; return p; }
u32 str_hash(const char* s) { u32 h = 2166136261u; while (s && *s) { h ^= (u8)*s++; h *= 16777619u; } return h; }

// UTF-16 -> UTF-8
int w_to_u8(const wchar* w, int wl, char* out, int cap) {
    int o = 0;
    if (wl < 0) wl = wstr_len(w);
    for (int i = 0; i < wl && w[i]; i++) {
        u32 c = w[i];
        if (c >= 0xD800 && c < 0xDC00 && i + 1 < wl) { u32 d = w[i + 1]; if (d >= 0xDC00 && d < 0xE000) { c = 0x10000 + ((c - 0xD800) << 10) + (d - 0xDC00); i++; } }
        if (c < 0x80) { if (o + 1 >= cap) break; out[o++] = (char)c; }
        else if (c < 0x800) { if (o + 2 >= cap) break; out[o++] = 0xC0 | (c >> 6); out[o++] = 0x80 | (c & 63); }
        else if (c < 0x10000) { if (o + 3 >= cap) break; out[o++] = 0xE0 | (c >> 12); out[o++] = 0x80 | ((c >> 6) & 63); out[o++] = 0x80 | (c & 63); }
        else { if (o + 4 >= cap) break; out[o++] = 0xF0 | (c >> 18); out[o++] = 0x80 | ((c >> 12) & 63); out[o++] = 0x80 | ((c >> 6) & 63); out[o++] = 0x80 | (c & 63); }
    }
    if (cap > 0) out[o < cap ? o : cap - 1] = 0;
    return o;
}
// UTF-8 -> UTF-16
int u8_to_w(const char* s, wchar* out, int cap) {
    int o = 0; const u8* p = (const u8*)s;
    while (p && *p && o < cap - 1) {
        u32 c = *p++;
        if (c >= 0xF0 && p[0] && p[1] && p[2]) { c = ((c & 7) << 18) | ((p[0] & 63) << 12) | ((p[1] & 63) << 6) | (p[2] & 63); p += 3; }
        else if (c >= 0xE0 && p[0] && p[1]) { c = ((c & 15) << 12) | ((p[0] & 63) << 6) | (p[1] & 63); p += 2; }
        else if (c >= 0xC0 && p[0]) { c = ((c & 31) << 6) | (p[0] & 63); p += 1; }
        if (c >= 0x10000) { if (o + 2 >= cap) break; c -= 0x10000; out[o++] = 0xD800 + (c >> 10); out[o++] = 0xDC00 + (c & 1023); }
        else out[o++] = (wchar)c;
    }
    out[o] = 0;
    return o;
}

// ---------------------------------------------------------------- Formatierung

typedef struct { char* p; int n, cap; } FB;
static void fb_c(FB* b, char c) { if (b->n < b->cap - 1) b->p[b->n] = c; b->n++; }
static void fb_s(FB* b, const char* s, int width, int left) {
    int l = str_len(s);
    if (!left) for (int i = l; i < width; i++) fb_c(b, ' ');
    while (*s) fb_c(b, *s++);
    if (left) for (int i = l; i < width; i++) fb_c(b, ' ');
}
static void fb_u(FB* b, u64 v, int base, int width, char pad, int upper) {
    char t[32]; int n = 0; const char* dg = upper ? "0123456789ABCDEF" : "0123456789abcdef";
    do { t[n++] = dg[v % base]; v /= base; } while (v);
    for (int i = n; i < width; i++) fb_c(b, pad);
    while (n) fb_c(b, t[--n]);
}

int fmt_v(char* buf, int cap, const char* f, va_list ap) {
    FB b = { buf, 0, cap };
    while (*f) {
        if (*f != '%') { fb_c(&b, *f++); continue; }
        f++;
        int left = 0, width = 0, prec = -1, lng = 0; char pad = ' ';
        if (*f == '-') { left = 1; f++; }
        if (*f == '0') { pad = '0'; f++; }
        while (*f >= '0' && *f <= '9') width = width * 10 + (*f++ - '0');
        if (*f == '.') { f++; prec = 0; while (*f >= '0' && *f <= '9') prec = prec * 10 + (*f++ - '0'); }
        while (*f == 'l' || *f == 'z' || *f == 'h') { if (*f == 'l' || *f == 'z') lng++; f++; }
        char c = *f++;
        switch (c) {
        case 'd': case 'i': {
            i64 v = lng ? va_arg(ap, i64) : va_arg(ap, int);
            if (v < 0) { fb_c(&b, '-'); v = -v; if (width) width--; }
            fb_u(&b, (u64)v, 10, width, pad, 0); break; }
        case 'u': { u64 v = lng ? va_arg(ap, u64) : va_arg(ap, unsigned); fb_u(&b, v, 10, width, pad, 0); break; }
        case 'x': case 'X': { u64 v = lng ? va_arg(ap, u64) : va_arg(ap, unsigned); fb_u(&b, v, 16, width, pad, c == 'X'); break; }
        case 'p': { u64 v = (u64)va_arg(ap, void*); fb_s(&b, "0x", 0, 0); fb_u(&b, v, 16, 1, '0', 0); break; }
        case 'c': fb_c(&b, (char)va_arg(ap, int)); break;
        case 's': { const char* s = va_arg(ap, const char*); fb_s(&b, s ? s : "(null)", width, left); break; }
        case 'S': { const wchar* w = va_arg(ap, const wchar*); char t[1024]; w_to_u8(w ? w : (const wchar*)L"(null)", -1, t, sizeof t); fb_s(&b, t, width, left); break; }
        case 'f': {
            double v = va_arg(ap, double);
            if (prec < 0) prec = 2;
            if (v != v) { fb_s(&b, "nan", 0, 0); break; }
            if (v < 0) { fb_c(&b, '-'); v = -v; }
            u64 mul = 1; for (int i = 0; i < prec; i++) mul *= 10;
            u64 iv = (u64)(v * mul + 0.5);
            fb_u(&b, iv / mul, 10, 1, '0', 0);
            if (prec) { fb_c(&b, '.'); fb_u(&b, iv % mul, 10, prec, '0', 0); }
            break; }
        case '%': fb_c(&b, '%'); break;
        default: fb_c(&b, '%'); fb_c(&b, c); break;
        }
    }
    if (cap > 0) buf[b.n < cap ? b.n : cap - 1] = 0;
    return b.n;
}
int fmt(char* buf, int cap, const char* f, ...) { va_list ap; va_start(ap, f); int n = fmt_v(buf, cap, f, ap); va_end(ap); return n; }

// Zahl gesprochen mit Komma (eine Nachkommastelle unter 10)
void fmt_dec(char* out, int cap, float v, int de) {
    int neg = v < 0; if (neg) v = -v;
    if (v >= 10) fmt(out, cap, "%s%d", neg ? "-" : "", (int)(v + 0.5f));
    else { int t = (int)(v * 10 + 0.5f); fmt(out, cap, "%s%d%c%d", neg ? "-" : "", t / 10, de ? ',' : '.', t % 10); }
}

// ---------------------------------------------------------------- dynamischer Text
void sb_add(SB* s, const char* t) {
    int l = str_len(t);
    if (s->n + l + 1 > s->cap) { int nc = (s->cap ? s->cap * 2 : 256); while (nc < s->n + l + 1) nc *= 2; s->p = (char*)mem_realloc(s->p, nc); s->cap = nc; }
    memcpy(s->p + s->n, t, l); s->n += l; s->p[s->n] = 0;
}
void sb_addf(SB* s, const char* f, ...) { char t[2048]; va_list ap; va_start(ap, f); fmt_v(t, sizeof t, f, ap); va_end(ap); sb_add(s, t); }
void sb_clear(SB* s) { s->n = 0; if (s->p) s->p[0] = 0; }
void sb_free(SB* s) { mem_free(s->p); s->p = 0; s->n = s->cap = 0; }
const char* sb_str(SB* s) { return s->p ? s->p : ""; }

// trimmt Leerraum und fasst Zeilenumbrueche zu Leerzeichen zusammen (in place)
void str_clean(char* s) {
    char* o = s; int sp = 1;
    for (char* p = s; *p; p++) {
        char c = *p;
        if (c == '\r' || c == '\n' || c == '\t') c = ' ';
        if (c == ' ') { if (sp) continue; sp = 1; }
        else sp = 0;
        *o++ = c;
    }
    while (o > s && o[-1] == ' ') o--;
    *o = 0;
}
int str_is_number(const char* s) {
    int digits = 0;
    for (; *s; s++) {
        if (*s >= '0' && *s <= '9') digits++;
        else if (*s == ' ' || *s == '.' || *s == ',' || *s == ':' || *s == '/' || *s == '-' || *s == '+' || *s == '%' || *s == 'x' || *s == 'X') continue;
        else return 0;
    }
    return digits > 0;
}
int str_has_letter(const char* s) {
    for (const u8* p = (const u8*)s; *p; p++) if ((*p >= 'A' && *p <= 'Z') || (*p >= 'a' && *p <= 'z') || *p >= 0x80) return 1;
    return 0;
}
int atoi_s(const char* s) { int neg = 0, v = 0; while (*s == ' ') s++; if (*s == '-') { neg = 1; s++; } while (*s >= '0' && *s <= '9') v = v * 10 + (*s++ - '0'); return neg ? -v : v; }

u64 now_ms(void) { return GetTickCount64(); }

// __chkstk fuer grosse Stack-Rahmen
__asm__(
    ".globl __chkstk\n"
    "__chkstk:\n"
    "  push %rcx\n"
    "  push %rax\n"
    "  cmp $0x1000, %rax\n"
    "  lea 24(%rsp), %rcx\n"
    "  jb 1f\n"
    "2:\n"
    "  sub $0x1000, %rcx\n"
    "  test %rcx, (%rcx)\n"
    "  sub $0x1000, %rax\n"
    "  cmp $0x1000, %rax\n"
    "  ja 2b\n"
    "1:\n"
    "  sub %rax, %rcx\n"
    "  test %rcx, (%rcx)\n"
    "  pop %rax\n"
    "  pop %rcx\n"
    "  ret\n");
