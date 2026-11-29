/* jstring.c - new String(bytes, charset) -> UTF-8. */
#include "jstring.h"
#include "../platform/plat.h"
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <strings.h>

extern const uint16_t g_sjis_single[256];
extern const uint8_t g_sjis_lead_index[256];
extern const uint16_t g_sjis_pair[][256];

#define NOPAIR 0xFFFF
#define REPL 0xFFFD

static char *put_cp(char *o, uint32_t cp) {
    if (cp < 0x80) { *o++ = (char)cp; }
    else if (cp < 0x800) { *o++ = (char)(0xC0 | cp >> 6); *o++ = (char)(0x80 | (cp & 63)); }
    else if (cp < 0x10000) {
        *o++ = (char)(0xE0 | cp >> 12); *o++ = (char)(0x80 | (cp >> 6 & 63)); *o++ = (char)(0x80 | (cp & 63));
    } else {
        *o++ = (char)(0xF0 | cp >> 18); *o++ = (char)(0x80 | (cp >> 12 & 63));
        *o++ = (char)(0x80 | (cp >> 6 & 63)); *o++ = (char)(0x80 | (cp & 63));
    }
    return o;
}

static char *from_sjis(const uint8_t *p, int32_t n) {
    char *out = (char *)malloc((size_t)n * 3 + 1), *o = out;   /* cada byte gera no maximo 3 bytes UTF-8 */
    if (!out) return NULL;
    for (int32_t i = 0; i < n;) {
        uint8_t l = p[i];
        uint8_t row = g_sjis_lead_index[l];
        if (row != 0xFF && i + 1 < n) {
            uint16_t c = g_sjis_pair[row][p[i + 1]];
            if (c != NOPAIR) { o = put_cp(o, c); i += 2; continue; }
        }
        o = put_cp(o, g_sjis_single[l]);
        i++;
    }
    *o = 0;
    return out;
}

/* UTF-8 como o decodificador do Java: cada trecho invalido maximo que poderia iniciar uma sequencia
 * valida vira um U+FFFD ("maior subparte"); excecao: um surrogate codificado (ED A0..BF xx) e lido
 * inteiro e vira um unico U+FFFD. */
static char *from_utf8(const uint8_t *p, int32_t n) {
    char *out = (char *)malloc((size_t)n * 3 + 1), *o = out;
    if (!out) return NULL;
    for (int32_t i = 0; i < n;) {
        uint8_t b = p[i];
        if (b < 0x80) { *o++ = (char)b; i++; continue; }
        int need;
        uint32_t cp;
        uint8_t lo = 0x80, hi = 0xBF;    /* faixa permitida do 2o byte */
        if (b >= 0xC2 && b <= 0xDF) { need = 1; cp = b & 0x1F; }
        else if (b >= 0xE0 && b <= 0xEF) {
            need = 2; cp = b & 0x0F;
            if (b == 0xE0) lo = 0xA0;
            /* ED A0..BF (surrogates): o Java le os 3 bytes e troca o conjunto por UM U+FFFD */
        } else if (b >= 0xF0 && b <= 0xF4) {
            need = 3; cp = b & 0x07;
            if (b == 0xF0) lo = 0x90;
            if (b == 0xF4) hi = 0x8F;
        } else { o = put_cp(o, REPL); i++; continue; }
        int32_t j = i + 1;
        int got = 0;
        while (got < need && j < n) {
            uint8_t c = p[j];
            uint8_t l2 = got == 0 ? lo : 0x80, h2 = got == 0 ? hi : 0xBF;
            if (c < l2 || c > h2) break;
            cp = cp << 6 | (c & 63);
            got++;
            j++;
        }
        if (got == need) o = put_cp(o, (cp >= 0xD800 && cp <= 0xDFFF) ? REPL : cp);
        else o = put_cp(o, REPL);
        i = j;
    }
    *o = 0;
    return out;
}

/* UTF-8 estrito (sem sobrelongos/surrogates) e com pelo menos 2 sequencias multibyte (uma so
 * aparece por acaso em Shift_JIS curto, ex.: DF 93). */
static bool looks_utf8(const uint8_t *p, int32_t n) {
    int multi = 0;
    for (int32_t i = 0; i < n;) {
        uint8_t b = p[i];
        if (b < 0x80) { i++; continue; }
        int need;
        uint8_t lo = 0x80, hi = 0xBF;
        if (b >= 0xC2 && b <= 0xDF) need = 1;
        else if (b >= 0xE0 && b <= 0xEF) { need = 2; if (b == 0xE0) lo = 0xA0; if (b == 0xED) hi = 0x9F; }
        else if (b >= 0xF0 && b <= 0xF4) { need = 3; if (b == 0xF0) lo = 0x90; if (b == 0xF4) hi = 0x8F; }
        else return false;
        for (int k = 1; k <= need; k++) {
            if (i + k >= n) return false;
            uint8_t c = p[i + k];
            if (c < (k == 1 ? lo : 0x80) || c > (k == 1 ? hi : 0xBF)) return false;
        }
        multi++;
        i += need + 1;
    }
    return multi >= 2;
}

char *JStr_fromBytes(const int8_t *b, int32_t off, int32_t len, const char *charset) {
    if (!b || off < 0 || len < 0) return NULL;
    const uint8_t *p = (const uint8_t *)b + off;
    if (!charset) charset = "utf-8";
    if (strcasecmp(charset, "Shift_JIS") == 0) {
        /* Desvio do Java, de proposito: os .pac gerados pelo Compiler do mod gravam o texto dos
         * personagens (charf) em UTF-8, mas o codigo decodifica como Shift_JIS e sairia ilegivel.
         * Texto japones em Shift_JIS quase nunca forma UTF-8 valido; entao, se os bytes sao UTF-8
         * valido com algum caractere nao-ASCII, decodifica como UTF-8. */
        if (looks_utf8(p, len)) return from_utf8(p, len);
        return from_sjis(p, len);
    }
    if (strcasecmp(charset, "utf-8") == 0) return from_utf8(p, len);
    LOGI("JStr", "charset nao suportado: %s", charset);
    return NULL;
}
