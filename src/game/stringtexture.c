/* stringtexture.c - port de StringTexture.java (ver stringtexture.h). */
#include "stringtexture.h"
#include "graphics2d.h"
#include "../platform/gfx.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

#define SZ STRINGTEXTURE_SIZE
/* FontMetrics da Roboto (fonte padrao do Android): yMax 2163 e yMin -555 em 2048 unidades/em. */
#define ROBOTO_TOP (-2163.0f / 2048.0f)
#define ROBOTO_BOTTOM (555.0f / 2048.0f)

static PgfFont *g_font;

void StringTexture_SetFont(PgfFont *font) { g_font = font; }
PgfFont *StringTexture_Font(void) { return g_font; }

void StringTexture_New(StringTexture *st) {
    memset(st, 0, sizeof *st);
    st->base = (uint8_t *)calloc((size_t)SZ * SZ, 4);   /* CreateBitmap(512, 512) */
}

int StringTexture_GetImage(const StringTexture *st) { return st->tex; }
int StringTexture_GetWidth(const StringTexture *st) { return st->base ? SZ : 0; }
int StringTexture_GetHeight(const StringTexture *st) { return st->base ? SZ : 0; }

void StringTexture_Dispose(StringTexture *st) {
    if (st->tex) gfx_tex_delete(st->tex);
    st->tex = 0;
    free(st->base);
    st->base = NULL;
}

/* Proximo codigo Unicode de uma string UTF-8 (bytes invalidos viram U+FFFD). */
static uint32_t next_cp(const unsigned char **ps) {
    const unsigned char *s = *ps;
    uint32_t c = *s++;
    int extra = 0;
    if (c >= 0xF0) { c &= 7; extra = 3; }
    else if (c >= 0xE0) { c &= 15; extra = 2; }
    else if (c >= 0xC0) { c &= 31; extra = 1; }
    else if (c >= 0x80) { *ps = s; return 0xFFFD; }
    for (int i = 0; i < extra; i++) {
        if ((*s & 0xC0) != 0x80) { *ps = s; return 0xFFFD; }
        c = c << 6 | (*s++ & 63);
    }
    *ps = s;
    return c;
}

/* Glifo do caractere, com substitutos para o que a fonte nao tem. */
static bool glyph_for(uint32_t cp, PgfGlyph *g) {
    if (pgf_glyph(g_font, cp, g)) return true;
    if (pgf_glyph(g_font, 0x25A1, g)) return true;   /* quadrado branco, como a "caixa" do Android */
    return pgf_glyph(g_font, '?', g);
}

/* Compoe a cobertura (0..1) com a cor premultiplicada (src over). */
static void blend(uint8_t *px, float cov, const float col[4]) {
    if (cov <= 0.f) return;
    if (cov > 1.f) cov = 1.f;
    float sa = col[3] * cov;
    for (int k = 0; k < 3; k++) {
        float v = col[k] * sa + px[k] / 255.f * (1.f - sa);
        px[k] = (uint8_t)(v * 255.f + .5f);
    }
    float a = sa + px[3] / 255.f * (1.f - sa);
    px[3] = (uint8_t)(a * 255.f + .5f);
}

/* Desenha um glifo escalado (amostragem bilinear da cobertura de 4 bits). */
static void draw_glyph(uint8_t *base, const PgfGlyph *g, float penx, float baseline, float s, const float col[4]) {
    if (!g->alpha) return;
    float gx0 = penx + g->left * s, gy0 = baseline - g->top * s;
    int x0 = (int)floorf(gx0), y0 = (int)floorf(gy0);
    int x1 = (int)ceilf(gx0 + g->w * s), y1 = (int)ceilf(gy0 + g->h * s);
    for (int y = y0; y < y1; y++) {
        if (y < 0 || y >= SZ) continue;
        for (int x = x0; x < x1; x++) {
            if (x < 0 || x >= SZ) continue;
            /* centro do pixel de destino em coordenadas do glifo */
            float u = (x + .5f - gx0) / s - .5f, v = (y + .5f - gy0) / s - .5f;
            int iu = (int)floorf(u), iv = (int)floorf(v);
            float fu = u - iu, fv = v - iv, acc = 0.f;
            for (int j = 0; j < 2; j++)
                for (int i = 0; i < 2; i++) {
                    int sx = iu + i, sy = iv + j;
                    if (sx < 0 || sy < 0 || sx >= g->w || sy >= g->h) continue;
                    acc += g->alpha[sy * g->w + sx] / 15.f * (i ? fu : 1 - fu) * (j ? fv : 1 - fv);
                }
            blend(base + ((size_t)y * SZ + x) * 4, acc, col);
        }
    }
}

bool StringTexture_drawString(StringTexture *st, const char *str, int size, int r, int g, int b, int a, RectF *out) {
    if (st->ypos >= SZ || !st->base || !str) return false;
    /* Paint.getFontMetrics + Math.ceil, como no Java */
    int ctop = (int)ceilf(ROBOTO_TOP * size + 0.0f);
    int cbot = (int)ceilf(ROBOTO_BOTTOM * size + 0.0f);
    float baseline = (float)(st->ypos - ctop);
    float col[4] = { r / 255.f, g / 255.f, b / 255.f, a / 255.f };
    float s = g_font ? size / pgf_em_px(g_font) : 1.f;
    float pen = 0.f;
    const unsigned char *p = (const unsigned char *)str;
    while (*p) {
        uint32_t cp = next_cp(&p);
        if (g_font) {
            PgfGlyph gl;
            if (glyph_for(cp, &gl)) {
                draw_glyph(st->base, &gl, pen, baseline, s, col);
                pen += gl.advance64 / 64.f * s;
                free(gl.alpha);
            }
        } else {
            pen += size * 0.5f;    /* sem fonte: so a largura aproximada */
        }
    }
    if (out) {
        out->left = 0.f;
        out->right = pen;
        out->top = (float)st->ypos;
        out->bottom = (float)(st->ypos + abs(ctop) + abs(cbot));
    }
    st->ypos += abs(ctop) + abs(cbot);
    st->drawCount++;
    return true;
}

void StringTexture_clear(StringTexture *st) {
    if (st->base) memset(st->base, 0, (size_t)SZ * SZ * 4);   /* eraseColor(0) */
    st->ypos = 0;
    st->drawCount = 0;
}

void StringTexture_flash(StringTexture *st) {
    if (!st->base) return;
    if (st->bFirstFlash) {
        if (st->drawCount > 0) {
            G2D_bindTexture(st->tex);                /* como no Java: muda o estado do lote */
            gfx_tex_update_rgba(st->tex, st->base);
        }
        st->drawCount = 0;
        return;
    }
    /* Primeiro flash: o Java limpa o bitmap (apaga o que foi escrito antes!) e cria a textura. */
    StringTexture_clear(st);
    st->tex = gfx_tex_create_rgba(SZ, SZ, st->base, true);
    st->bFirstFlash = true;
}
