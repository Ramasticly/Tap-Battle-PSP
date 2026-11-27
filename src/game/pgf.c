/* pgf.c - leitor de fontes PGF (ver pgf.h).
 *
 * Estrutura do arquivo (little-endian):
 *   cabecalho de 392 bytes (+20 na revisao 3)
 *   tabelas de metricas (dimensao, ajuste X, ajuste Y, avanco): pares de s32, 8 bytes por entrada
 *   mapa de sombras (bits), tabelas de compressao do mapa (revisao 3), mapa de caracteres (bits),
 *   ponteiros de glifo (bits; unidade = 4 bytes), dados dos glifos.
 * Tabelas "em bits" sao campos de N bits lidos de um fluxo LSB-first.
 * Glifo: 14 bits (tamanho), w(7) h(7) left(7, com sinal) top(7, com sinal) flags(6),
 *   sombra (2+2+3 bits) e id da sombra (9), depois metricas (indice de 8 bits ou 2 x 32 bits,
 *   conforme as flags), depois o bitmap em RLE de nibbles:
 *     n < 8  -> repete o proximo nibble n+1 vezes
 *     n >= 8 -> 16-n nibbles literais
 *   flags & 3: 1 = bitmap em linhas, 2 = em colunas. */
#include "pgf.h"
#include "../platform/plat.h"
#include <stdlib.h>
#include <string.h>

#define HDR_SIZE 392
#define HDR3_EXTRA 20

#define FLAG_ROWS 1
#define FLAG_COLS 2
#define FLAG_DIM_INDEX 0x04
#define FLAG_BX_INDEX 0x08
#define FLAG_BY_INDEX 0x10
#define FLAG_ADV_INDEX 0x20

struct PgfFont {
    uint8_t *file;
    int32_t size;
    int32_t revision;
    int32_t charMapLength, charPointerLength, charMapBpe, charPointerBpe;
    int32_t hSize, hResolution;
    int32_t firstGlyph;
    int dimLen, xLen, yLen, advLen;
    const uint8_t *advTable;       /* advLen pares s32 (H, V) */
    const uint8_t *charMap;        /* bits */
    const uint8_t *charPtrs;       /* bits */
    const uint8_t *glyphData;
    size_t glyphBits;              /* tamanho dos dados de glifo em bits */
};

static int32_t s32le(const uint8_t *p) {
    return (int32_t)((uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24);
}
static int32_t u16le(const uint8_t *p) { return p[0] | p[1] << 8; }

/* n bits (n <= 32) a partir da posicao 'pos' de um fluxo LSB-first. */
static uint32_t bits(const uint8_t *buf, size_t pos, int n) {
    uint64_t v = 0;
    size_t byte = pos >> 3;
    int shift = (int)(pos & 7), got = 0;
    while (got < n + shift) {
        v |= (uint64_t)buf[byte++] << got;
        got += 8;
    }
    v >>= shift;
    return n >= 32 ? (uint32_t)v : (uint32_t)(v & ((1ULL << n) - 1));
}

static uint32_t take(const uint8_t *buf, size_t *pos, int n) {
    uint32_t v = bits(buf, *pos, n);
    *pos += (size_t)n;
    return v;
}

static size_t table_bytes(int64_t count, int64_t bpe) { return (size_t)(((count * bpe + 31) & ~31LL) / 8); }

PgfFont *pgf_load_mem(uint8_t *d, int32_t size) {
    if (!d || size < HDR_SIZE || memcmp(d + 4, "PGF0", 4) != 0) { free(d); return NULL; }
    PgfFont *f = (PgfFont *)calloc(1, sizeof *f);
    if (!f) { free(d); return NULL; }
    f->file = d;
    f->size = size;
    f->revision = s32le(d + 8);
    f->charMapLength = s32le(d + 16);
    f->charPointerLength = s32le(d + 20);
    f->charMapBpe = s32le(d + 24);
    f->charPointerBpe = s32le(d + 28);
    f->hSize = s32le(d + 36);
    f->hResolution = s32le(d + 44);
    f->firstGlyph = u16le(d + 182);
    f->dimLen = d[258]; f->xLen = d[259]; f->yLen = d[260]; f->advLen = d[261];
    int32_t shadowLen = s32le(d + 364), shadowBpe = s32le(d + 368);
    if (f->charMapLength < 0 || f->charMapLength > 0x100000 || f->charPointerLength < 0 ||
        f->charPointerLength > 0x100000 || f->charMapBpe <= 0 || f->charMapBpe > 32 ||
        f->charPointerBpe <= 0 || f->charPointerBpe > 32 || shadowLen < 0 || shadowLen > 0x10000 ||
        shadowBpe < 0 || shadowBpe > 32) {
        pgf_free(f);
        return NULL;
    }
    size_t p = HDR_SIZE;
    int32_t comp1 = 0, comp2 = 0;
    if (f->revision == 3) {
        if (size < HDR_SIZE + HDR3_EXTRA) { pgf_free(f); return NULL; }
        comp1 = s32le(d + p + 4) & 0xFFFF;
        comp2 = s32le(d + p + 12) & 0xFFFF;
        p += HDR3_EXTRA;
    }
    size_t tables = (size_t)(f->dimLen + f->xLen + f->yLen + f->advLen) * 8;
    size_t need = p + tables + table_bytes(shadowLen, shadowBpe) + (size_t)(comp1 + comp2) * 4 +
                  table_bytes(f->charMapLength, f->charMapBpe) + table_bytes(f->charPointerLength, f->charPointerBpe);
    if (need >= (size_t)size) { pgf_free(f); return NULL; }
    p += (size_t)(f->dimLen + f->xLen + f->yLen) * 8;
    f->advTable = d + p;
    p += (size_t)f->advLen * 8;
    p += table_bytes(shadowLen, shadowBpe);
    p += (size_t)(comp1 + comp2) * 4;
    f->charMap = d + p;
    p += table_bytes(f->charMapLength, f->charMapBpe);
    f->charPtrs = d + p;
    p += table_bytes(f->charPointerLength, f->charPointerBpe);
    f->glyphData = d + p;
    f->glyphBits = (size_t)(size - (int32_t)p) * 8;
    return f;
}

PgfFont *pgf_load(const char *path) {
    int32_t size;
    uint8_t *d = plat_read_file(path, &size);
    if (!d) return NULL;
    PgfFont *f = pgf_load_mem(d, size);
    if (!f) LOGI("PGF", "fonte invalida: %s", path);
    return f;
}

void pgf_free(PgfFont *f) {
    if (!f) return;
    free(f->file);
    free(f);
}

float pgf_em_px(const PgfFont *f) {
    /* hSize em 1/64 pt; resolucao em 1/64 dpi */
    return (f->hSize / 64.0f) * (f->hResolution / 64.0f) / 72.0f;
}

bool pgf_glyph(const PgfFont *f, uint32_t cp, PgfGlyph *g) {
    memset(g, 0, sizeof *g);
    if (!f || cp < (uint32_t)f->firstGlyph) return false;
    uint32_t code = cp - (uint32_t)f->firstGlyph;
    if (code >= (uint32_t)f->charMapLength) return false;
    uint32_t idx = bits(f->charMap, (size_t)code * f->charMapBpe, f->charMapBpe);
    if (idx >= (uint32_t)f->charPointerLength) return false;
    size_t pos = (size_t)bits(f->charPtrs, (size_t)idx * f->charPointerBpe, f->charPointerBpe) * 32;
    if (pos + 1024 > f->glyphBits) return false;
    const uint8_t *gd = f->glyphData;

    pos += 14;                                   /* tamanho do registro */
    int w = (int)take(gd, &pos, 7), h = (int)take(gd, &pos, 7);
    int left = (int)take(gd, &pos, 7), top = (int)take(gd, &pos, 7);
    if (left >= 64) left -= 128;
    if (top >= 64) top -= 128;
    int flags = (int)take(gd, &pos, 6);
    pos += 2 + 2 + 3 + 9;                        /* sombra */
    pos += (flags & FLAG_DIM_INDEX) ? 8 : 64;
    pos += (flags & FLAG_BX_INDEX) ? 8 : 64;
    pos += (flags & FLAG_BY_INDEX) ? 8 : 64;
    int32_t adv;
    if (flags & FLAG_ADV_INDEX) {
        int ai = (int)take(gd, &pos, 8);
        adv = ai < f->advLen ? s32le(f->advTable + ai * 8) : 0;
    } else {
        adv = (int32_t)take(gd, &pos, 32);
        pos += 32;
    }
    g->w = w; g->h = h; g->left = left; g->top = top; g->advance64 = adv;
    if (w <= 0 || h <= 0) return true;           /* espaco: so avanco */
    int dir = flags & 3;
    if (dir != FLAG_ROWS && dir != FLAG_COLS) return true;

    int n = w * h;
    uint8_t *tmp = (uint8_t *)calloc((size_t)n, 1);
    g->alpha = (uint8_t *)calloc((size_t)n, 1);
    if (!tmp || !g->alpha) { free(tmp); free(g->alpha); g->alpha = NULL; return false; }
    int i = 0;
    while (i < n && pos + 8 < f->glyphBits) {
        int nib = (int)take(gd, &pos, 4);
        if (nib < 8) {
            int v = (int)take(gd, &pos, 4);
            for (int k = 0; k <= nib && i < n; k++) tmp[i++] = (uint8_t)v;
        } else {
            for (int k = 0; k < 16 - nib && i < n; k++) tmp[i++] = (uint8_t)take(gd, &pos, 4);
        }
    }
    if (dir == FLAG_ROWS) {
        memcpy(g->alpha, tmp, (size_t)n);
    } else {
        for (int x = 0; x < w; x++)
            for (int y = 0; y < h; y++) g->alpha[y * w + x] = tmp[x * h + y];
    }
    free(tmp);
    return true;
}
