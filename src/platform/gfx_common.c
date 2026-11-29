/* gfx_common.c - pilha de matrizes e tabela de texturas (independentes do backend). */
#include "gfx_internal.h"
#include <string.h>

GfxTex g_tex[GFX_MAX_TEX];
uint32_t g_gfx_tris, g_gfx_draws;
int g_bound_tex;
GfxMat g_proj, g_mv;
bool g_matrix_dirty = true;
int g_blend_src = GFX_SRC_ALPHA, g_blend_dst = GFX_ONE_MINUS_SRC_ALPHA;

static GfxMat g_stack[GFX_STACK_MAX];
static int g_sp;

void gfx_mat_identity(GfxMat *m) {
    memset(m, 0, sizeof *m);
    m->m[0] = m->m[5] = m->m[10] = m->m[15] = 1.f;
}

void gfx_mat_mul(GfxMat *out, const GfxMat *a, const GfxMat *b) {
    GfxMat r;
    for (int c = 0; c < 4; c++)
        for (int rr = 0; rr < 4; rr++) {
            float s = 0;
            for (int k = 0; k < 4; k++) s += a->m[k * 4 + rr] * b->m[c * 4 + k];
            r.m[c * 4 + rr] = s;
        }
    *out = r;
}

void gfx_projection_ortho(float l, float r, float b, float t, float n, float f) {
    gfx_mat_identity(&g_proj);
    g_proj.m[0] = 2.f / (r - l);
    g_proj.m[5] = 2.f / (t - b);
    g_proj.m[10] = -2.f / (f - n);
    g_proj.m[12] = -(r + l) / (r - l);
    g_proj.m[13] = -(t + b) / (t - b);
    g_proj.m[14] = -(f + n) / (f - n);
    g_matrix_dirty = true;
}

void gfx_modelview_identity(void) { gfx_mat_identity(&g_mv); g_sp = 0; g_matrix_dirty = true; }

void gfx_push(void) { if (g_sp < GFX_STACK_MAX) g_stack[g_sp++] = g_mv; }
void gfx_pop(void) { if (g_sp > 0) { g_mv = g_stack[--g_sp]; g_matrix_dirty = true; } }

void gfx_translate(float x, float y, float z) {
    GfxMat t;
    gfx_mat_identity(&t);
    t.m[12] = x; t.m[13] = y; t.m[14] = z;
    gfx_mat_mul(&g_mv, &g_mv, &t);
    g_matrix_dirty = true;
}

void gfx_scale(float x, float y, float z) {
    GfxMat s;
    gfx_mat_identity(&s);
    s.m[0] = x; s.m[5] = y; s.m[10] = z;
    gfx_mat_mul(&g_mv, &g_mv, &s);
    g_matrix_dirty = true;
}

void gfx_blend(int src, int dst) { g_blend_src = src; g_blend_dst = dst; }

/* ---- texturas ---- */

static int pow2(int v) { int p = 8; while (p < v) p <<= 1; return p; }

/* Converte RGBA (bytes R,G,B,A) para ABGR uint32 e reduz por media de caixa se passar de 512. */
static void fill_pixels(GfxTex *t, const uint8_t *rgba) {
    uint32_t *px = (uint32_t *)t->pixels;
    if (t->sw == t->w && t->sh == t->h) {          /* sem reducao: copia direta (StringTexture) */
        for (int y = 0; y < t->h; y++) {
            const uint8_t *s = rgba + (size_t)y * t->w * 4;
            uint32_t *d = px + (size_t)y * t->pw;
            for (int x = 0; x < t->w; x++, s += 4)
                d[x] = (uint32_t)s[3] << 24 | (uint32_t)s[2] << 16 | (uint32_t)s[1] << 8 | s[0];
            if (t->pw > t->w) memset(d + t->w, 0, (size_t)(t->pw - t->w) * 4);
        }
        if (t->ph > t->h) memset(px + (size_t)t->h * t->pw, 0, (size_t)(t->ph - t->h) * t->pw * 4);
        gfx_backend_tex_changed(t);
        return;
    }
    memset(px, 0, (size_t)t->pw * t->ph * 4);
    for (int y = 0; y < t->sh; y++) {
        int y0 = y * t->h / t->sh, y1 = (y + 1) * t->h / t->sh;
        if (y1 <= y0) y1 = y0 + 1;
        for (int x = 0; x < t->sw; x++) {
            int x0 = x * t->w / t->sw, x1 = (x + 1) * t->w / t->sw;
            if (x1 <= x0) x1 = x0 + 1;
            unsigned r = 0, g = 0, b = 0, a = 0, n = 0;
            for (int yy = y0; yy < y1; yy++)
                for (int xx = x0; xx < x1; xx++) {
                    const uint8_t *p = rgba + ((size_t)yy * t->w + xx) * 4;
                    r += p[0]; g += p[1]; b += p[2]; a += p[3]; n++;
                }
            px[(size_t)y * t->pw + x] =
                (a / n) << 24 | (b / n) << 16 | (g / n) << 8 | (r / n);
        }
    }
    gfx_backend_tex_changed(t);
}

int gfx_tex_create_rgba(int w, int h, const uint8_t *rgba, bool linear) {
    if (w <= 0 || h <= 0 || !rgba) return 0;
    for (int id = 1; id < GFX_MAX_TEX; id++) {
        GfxTex *t = &g_tex[id];
        if (t->used) continue;
        memset(t, 0, sizeof *t);
        t->w = w; t->h = h;
        t->sw = w > GFX_TEX_MAX ? GFX_TEX_MAX : w;
        t->sh = h > GFX_TEX_MAX ? GFX_TEX_MAX : h;
        t->pw = pow2(t->sw); t->ph = pow2(t->sh);
        t->us = (float)t->sw / t->pw; t->vs = (float)t->sh / t->ph;
        t->linear = linear;
        t->fmt = GFX_FMT_8888;
        t->size = (size_t)t->pw * t->ph * 4;
        t->pixels = gfx_backend_alloc(t->size);
        if (!t->pixels) return 0;
        t->used = true;
        fill_pixels(t, rgba);
        return id;
    }
    return 0;
}

void gfx_tex_update_rgba(int id, const uint8_t *rgba) {
    if (id > 0 && id < GFX_MAX_TEX && g_tex[id].used && rgba &&
        g_tex[id].fmt == GFX_FMT_8888 && !g_tex[id].swizzled)
        fill_pixels(&g_tex[id], rgba);
}

static bool is_pow2(int v) { return v > 0 && (v & (v - 1)) == 0; }

int gfx_tex_create_raw(int w, int h, int sw, int sh, int pw, int ph, int fmt, bool swizzled,
                       const void *pixels, size_t size, const uint32_t *clut, int clut_colors, bool linear) {
    int bits = fmt == GFX_FMT_8888 ? 32 : fmt == GFX_FMT_CLUT8 ? 8 : fmt == GFX_FMT_CLUT4 ? 4 : 0;
    if (!bits || w <= 0 || h <= 0 || sw <= 0 || sh <= 0 || sw > pw || sh > ph ||
        pw > GFX_TEX_MAX || ph > GFX_TEX_MAX || !is_pow2(pw) || !is_pow2(ph) || !pixels)
        return 0;
    size_t need = (size_t)pw * ph * bits / 8;
    if (size < need) return 0;
    if (swizzled && (((size_t)pw * bits / 8) % 16 != 0 || ph % 8 != 0)) return 0;
    int want_colors = fmt == GFX_FMT_CLUT8 ? 256 : fmt == GFX_FMT_CLUT4 ? 16 : 0;
    if (want_colors && (!clut || clut_colors < want_colors)) return 0;
    for (int id = 1; id < GFX_MAX_TEX; id++) {
        GfxTex *t = &g_tex[id];
        if (t->used) continue;
        memset(t, 0, sizeof *t);
        t->w = w; t->h = h; t->sw = sw; t->sh = sh; t->pw = pw; t->ph = ph;
        t->us = (float)sw / pw; t->vs = (float)sh / ph;
        t->fmt = fmt; t->swizzled = swizzled; t->linear = linear;
        t->size = need;
        t->pixels = gfx_backend_alloc(need);
        if (!t->pixels) return 0;
        memcpy(t->pixels, pixels, need);
        if (want_colors) {
            t->clut = (uint32_t *)gfx_backend_alloc((size_t)want_colors * 4);
            if (!t->clut) { gfx_backend_free(t->pixels); return 0; }
            memcpy(t->clut, clut, (size_t)want_colors * 4);
            t->clut_colors = want_colors;
        }
        t->used = true;
        gfx_backend_tex_changed(t);
        return id;
    }
    return 0;
}

uint32_t gfx_tex_texel(const GfxTex *t, int x, int y) {
    int bits = t->fmt == GFX_FMT_8888 ? 32 : t->fmt == GFX_FMT_CLUT8 ? 8 : 4;
    size_t row = (size_t)t->pw * bits / 8;
    size_t xb = (size_t)x * bits / 8;            /* byte da coluna dentro da linha */
    size_t off;
    if (t->swizzled)
        off = (size_t)(y / 8) * row * 8 + (xb / 16) * 128 + (size_t)(y % 8) * 16 + (xb % 16);
    else
        off = (size_t)y * row + xb;
    const uint8_t *p = (const uint8_t *)t->pixels + off;
    switch (t->fmt) {
    case GFX_FMT_CLUT8: return t->clut[*p];
    case GFX_FMT_CLUT4: return t->clut[(x & 1) ? (*p >> 4) : (*p & 15)];
    default: return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
    }
}

void gfx_tex_set_crop(int id, int cx, int cy, int cw, int ch) {
    if (id <= 0 || id >= GFX_MAX_TEX || !g_tex[id].used || cw <= 0 || ch <= 0) return;
    GfxTex *t = &g_tex[id];
    float kx = (float)t->sw / cw, ky = (float)t->sh / ch;
    t->us = t->w * kx / t->pw;
    t->vs = t->h * ky / t->ph;
    t->uo = -cx * kx / t->pw;
    t->vo = -cy * ky / t->ph;
    gfx_backend_tex_changed(t);
}

size_t gfx_tex_bytes(void) {
    size_t n = 0;
    for (int id = 1; id < GFX_MAX_TEX; id++)
        if (g_tex[id].used) n += g_tex[id].size + (size_t)g_tex[id].clut_colors * 4;
    return n;
}

void gfx_tex_delete(int id) {
    if (id <= 0 || id >= GFX_MAX_TEX || !g_tex[id].used) return;
    gfx_backend_tex_deleted(&g_tex[id]);
    gfx_backend_free(g_tex[id].pixels);
    gfx_backend_free(g_tex[id].clut);
    memset(&g_tex[id], 0, sizeof g_tex[id]);
    if (g_bound_tex == id) g_bound_tex = 0;
}

void gfx_tex_bind(int id) {
    g_bound_tex = (id > 0 && id < GFX_MAX_TEX && g_tex[id].used) ? id : 0;
}

int gfx_tex_width(int id) { return (id > 0 && id < GFX_MAX_TEX && g_tex[id].used) ? g_tex[id].w : 0; }
int gfx_tex_height(int id) { return (id > 0 && id < GFX_MAX_TEX && g_tex[id].used) ? g_tex[id].h : 0; }
