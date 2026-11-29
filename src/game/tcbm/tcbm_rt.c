/* tcbm_rt.c - implementacao do runtime do codigo gerado (ver tcbm_rt.h). */
#include "tcbm_rt.h"
#include "../../platform/plat.h"
#include <stdio.h>
#include <string.h>

JTry *j_try_top;
const char *j_exc_what;

/* Os catch do TCBManajer costumam ser vazios: sem este log uma excecao repetida a cada quadro
 * (ex.: NPE no DrawExec) some sem deixar rastro. Registra cada motivo na 1a vez e em 2^n. */
static void log_throw(const char *what) {
    static struct { char msg[96]; unsigned n; } seen[48];
    int i, free_i = -1;
    for (i = 0; i < 48; i++) {
        if (!seen[i].msg[0]) { if (free_i < 0) free_i = i; continue; }
        if (!strcmp(seen[i].msg, what)) break;
    }
    if (i == 48) {
        if (free_i < 0) return;
        i = free_i;
        snprintf(seen[i].msg, sizeof seen[i].msg, "%s", what);
    }
    unsigned n = ++seen[i].n;
    if ((n & (n - 1)) == 0) LOGI("jexc", "excecao (%ux): %s", n, what);
}

void jthrow(const char *what) {
    j_exc_what = what;
    log_throw(what);
    if (!j_try_top) {
        LOGI("jexc", "excecao sem try: %s", what);
        abort();
    }
    longjmp(j_try_top->jb, 1);
}

/* ---------------- arrays ---------------- */

void *jarr_from(size_t elem, int32_t n, const void *src) {
    void *a = jarr_new(elem, n);
    if (a && n > 0) memcpy(a, src, elem * (size_t)n);
    return a;
}

void *jarr_new2(size_t elem, int32_t a, int32_t b) {
    void **rows = (void **)jarr_new(sizeof(void *), a);
    for (int32_t i = 0; rows && i < a; i++) rows[i] = jarr_new(elem, b);
    return rows;
}

void JArray_copy(const void *src, int32_t sp, void *dst, int32_t dp, int32_t n) {
    /* O tamanho do elemento nao chega aqui; os 3 usos do TCBManajer sao com byte[]. */
    if (!src || !dst) jthrow("NullPointerException (arraycopy)");
    if (sp < 0 || dp < 0 || n < 0 || sp + n > JLEN(src) || dp + n > JLEN(dst))
        jthrow("ArrayIndexOutOfBoundsException (arraycopy)");
    memmove((char *)dst + dp, (const char *)src + sp, (size_t)n);
}

void jthrow_at(const char *what, int line) {
    static char msg[160];
    snprintf(msg, sizeof msg, "%s em tcbm_gen.c:%d", what, line);
    jthrow(msg);
}

void jthrow_idx(int32_t i, int32_t len, int line) {
    /* indice e tamanho no texto, como o Java ("Index 5 out of bounds for length 2") */
    static char msg[160];
    snprintf(msg, sizeof msg, "ArrayIndexOutOfBoundsException (indice %d, tamanho %d) em tcbm_gen.c:%d",
             (int)i, (int)len, line);
    jthrow(msg);
}

int8_t *JCHK_NULL_IO(int8_t *p) {
    if (!p) jthrow("IOException (arquivo ausente)");
    return p;
}

/* ---------------- strings ----------------
 * Strings do Java sao imutaveis e coletadas pelo GC; aqui sao alocadas e nao liberadas.
 * O relatorio do tradutor lista onde ha concatenacao, para checar que nao e por quadro. */

static char *dup_n(const char *s, size_t n) {
    char *r = (char *)malloc(n + 1);
    if (!r) return (char *)"";
    memcpy(r, s, n);
    r[n] = 0;
    return r;
}

const char *JStr_concat(const char *a, const char *b) {
    if (!a) a = "null";
    if (!b) b = "null";
    size_t la = strlen(a), lb = strlen(b);
    char *r = (char *)malloc(la + lb + 1);
    if (!r) return "";
    memcpy(r, a, la);
    memcpy(r + la, b, lb + 1);
    return r;
}

const char *JStr_fromLong(int64_t v) {
    char t[24];
    snprintf(t, sizeof t, "%lld", (long long)v);
    return dup_n(t, strlen(t));
}

const char *JStr_valueOf(int64_t v) { return JStr_fromLong(v); }

const char *JStr_fromChar(uint16_t c) {
    char t[4];
    size_t n;
    if (c < 0x80) { t[0] = (char)c; n = 1; }
    else if (c < 0x800) { t[0] = (char)(0xC0 | c >> 6); t[1] = (char)(0x80 | (c & 63)); n = 2; }
    else { t[0] = (char)(0xE0 | c >> 12); t[1] = (char)(0x80 | (c >> 6 & 63)); t[2] = (char)(0x80 | (c & 63)); n = 3; }
    return dup_n(t, n);
}

const char *JStr_fromDouble(double v) {
    char t[40];
    snprintf(t, sizeof t, "%g", v);
    return dup_n(t, strlen(t));
}

/* length() conta unidades UTF-16; no BMP = numero de caracteres. */
int32_t JStr_length(const char *s) {
    if (!s) jthrow("NullPointerException (String.length)");
    int32_t n = 0;
    for (const unsigned char *p = (const unsigned char *)s; *p; p++)
        if ((*p & 0xC0) != 0x80) n += (*p >= 0xF0) ? 2 : 1;
    return n;
}

bool JStr_equals(const char *a, const char *b) {
    if (!a) jthrow("NullPointerException (String.equals)");
    return b && strcmp(a, b) == 0;
}

bool JStr_startsWith(const char *s, const char *p) {
    if (!s || !p) jthrow("NullPointerException (startsWith)");
    return strncmp(s, p, strlen(p)) == 0;
}

/* split(regex): os usos do TCBManajer sao com um separador literal de 1 caractere ("," "\n" "\t"...)
 * ou "\\." etc. Implementa o caso literal e as regras do Java para vazios no fim. */
const char **JStr_split(const char *s, const char *regex) {
    if (!s || !regex) jthrow("NullPointerException (split)");
    char sep;
    if (regex[0] == '\\' && regex[1] && !regex[2]) sep = regex[1];
    else if (regex[0] && !regex[1]) sep = regex[0];
    else { LOGI("JStr", "split com regex nao suportada: %s", regex); jthrow("split regex"); }
    int32_t n = 1;
    for (const char *p = s; *p; p++) n += *p == sep;
    const char **parts = (const char **)jarr_new(sizeof(char *), n);
    int32_t k = 0;
    const char *start = s;
    for (const char *p = s;; p++) {
        if (*p == sep || *p == 0) {
            parts[k++] = dup_n(start, (size_t)(p - start));
            if (*p == 0) break;
            start = p + 1;
        }
    }
    /* o Java remove vazios no final */
    while (k > 0 && parts[k - 1][0] == 0) k--;
    if (k == 0 && s[0] == 0) k = 1;      /* "".split(x) -> [""] */
    ((JArrHdr *)parts)[-1].len = k;
    return parts;
}

uint16_t *JStr_toCharArray(const char *s) {
    int32_t n = JStr_length(s);
    uint16_t *a = JNEW(uint16_t, n);
    const unsigned char *p = (const unsigned char *)s;
    for (int32_t i = 0; i < n && *p; i++) {
        uint32_t c = *p++;
        if (c >= 0xE0) { c = (c & 15) << 12 | (p[0] & 63) << 6 | (p[1] & 63); p += 2; }
        else if (c >= 0xC0) { c = (c & 31) << 6 | (p[0] & 63); p += 1; }
        a[i] = (uint16_t)c;
    }
    return a;
}

const char *JStr_trim(const char *s) {
    if (!s) jthrow("NullPointerException (trim)");
    while (*s && (unsigned char)*s <= ' ') s++;
    size_t n = strlen(s);
    while (n > 0 && (unsigned char)s[n - 1] <= ' ') n--;
    return dup_n(s, n);
}

/* substring em indices de caractere (ASCII nos usos do jogo) */
const char *JStr_substring(const char *s, int32_t a, int32_t b) {
    if (!s) jthrow("NullPointerException (substring)");
    int32_t n = (int32_t)strlen(s);
    if (a < 0 || b > n || a > b) jthrow("StringIndexOutOfBoundsException");
    return dup_n(s + a, (size_t)(b - a));
}

const char *JStr_fromBytesJ(const int8_t *b, const char *charset) {
    if (!b) jthrow("NullPointerException (new String)");
    char *r = JStr_fromBytes(b, 0, JLEN(b), charset);
    if (!r) jthrow("UnsupportedEncodingException");
    return r;
}

int32_t JInteger_parseInt(const char *s) {
    if (!s) jthrow("NumberFormatException: null");
    const char *p = s;
    bool neg = false;
    if (*p == '-' || *p == '+') { neg = *p == '-'; p++; }
    if (!*p) jthrow("NumberFormatException");
    int64_t v = 0;
    for (; *p; p++) {
        if (*p < '0' || *p > '9') jthrow("NumberFormatException");
        v = v * 10 + (*p - '0');
        if (v > (neg ? 2147483648LL : 2147483647LL)) jthrow("NumberFormatException: overflow");
    }
    return (int32_t)(neg ? -v : v);
}

JStrBuf *JStrBuf_new(const char *init) {
    JStrBuf *b = (JStrBuf *)calloc(1, sizeof *b);
    if (!b) return NULL;
    return JStrBuf_append(b, init ? init : "");
}

JStrBuf *JStrBuf_append(JStrBuf *b, const char *s) {
    if (!s) s = "null";
    size_t n = strlen(s);
    if (b->len + n + 1 > b->cap) {
        size_t cap = (b->len + n + 1) * 2;
        char *nb = (char *)realloc(b->buf, cap);
        if (!nb) return b;
        b->buf = nb;
        b->cap = cap;
    }
    memcpy(b->buf + b->len, s, n + 1);
    b->len += n;
    return b;
}

const char *JStrBuf_toString(JStrBuf *b) { return dup_n(b->buf ? b->buf : "", b->len); }

/* ---------------- objetos ---------------- */

RectF JRectF_last;
RectF *JRectF_tmp(bool ok) {
    if (!ok) return NULL;
    RectF *r = (RectF *)malloc(sizeof(RectF));   /* "new RectF()" do drawString */
    if (r) *r = JRectF_last;
    return r;
}
float JRectF_width(const RectF *r) { return r->right - r->left; }
float JRectF_height(const RectF *r) { return r->bottom - r->top; }

StringTexture *StringTexture_alloc(void) {
    StringTexture *s = (StringTexture *)calloc(1, sizeof *s);
    if (s) StringTexture_New(s);
    return s;
}
bool StringTexture_CreateBitmap(StringTexture *st, int32_t w, int32_t h) {
    (void)st; (void)w; (void)h;      /* sempre 512x512 (StringTexture_New) */
    return true;
}
AndroidGLTexture *AndroidGLTexture_alloc(void) {
    AndroidGLTexture *t = (AndroidGLTexture *)calloc(1, sizeof *t);
    if (t) AndroidGLTexture_New(t);
    return t;
}
Controller *Controller_alloc(void) {
    Controller *c = (Controller *)calloc(1, sizeof *c);
    if (c) Controller_New(c);
    return c;
}
offscreen *offscreen_alloc(void) {
    offscreen *o = (offscreen *)calloc(1, sizeof *o);
    if (o) offscreen_New(o);
    return o;
}
NewsData *NewsData_alloc(const char *csv) {
    NewsData *n = (NewsData *)calloc(1, sizeof *n);
    if (n) NewsData_New(n, csv ? csv : "");
    return n;
}
TCB *TCB_alloc(void) {
    TCB *t = (TCB *)malloc(sizeof *t);
    if (t) TCB_Init(t);
    return t;
}
ObjReq *ObjReq_alloc(void) {
    ObjReq *o = (ObjReq *)malloc(sizeof *o);
    if (o) ObjReq_Init(o);
    return o;
}

const char **GlobalH_dataFolder(void) {
    static const char **a;
    static const char *names[] = { "common", "select0", "back", "back", "bobj", "bobj", "char", "chardemo", "charf",
                                   "effect", "demo_00", "demo_08", "font00", "card_preview", "gamedata", "text00", "card" };
    if (!a) a = (const char **)jarr_from(sizeof(char *), 17, names);
    return a;
}

int8_t *JStub_http2data(const char *url) {
    (void)url;
    static const int8_t one[1] = { '1' };            /* Utility.http2data devolve {'1'} */
    return (int8_t *)jarr_from(1, 1, one);
}

void JThread_sleep(int64_t ms) { plat_sleep_ms((int)ms); }
