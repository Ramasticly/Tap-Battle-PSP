/* gfx_common.c - pilha de matrizes e tabela de texturas (independentes do backend). */
#include "gfx_internal.h"
#include <string.h>

GfxTex g_tex[GFX_MAX_TEX];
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
    memset(t->pixels, 0, (size_t)t->pw * t->ph * 4);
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
            t->pixels[(size_t)y * t->pw + x] =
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
        t->pixels = (uint32_t *)gfx_backend_alloc((size_t)t->pw * t->ph * 4);
        if (!t->pixels) return 0;
        t->used = true;
        fill_pixels(t, rgba);
        return id;
    }
    return 0;
}

void gfx_tex_update_rgba(int id, const uint8_t *rgba) {
    if (id > 0 && id < GFX_MAX_TEX && g_tex[id].used && rgba) fill_pixels(&g_tex[id], rgba);
}

void gfx_tex_delete(int id) {
    if (id <= 0 || id >= GFX_MAX_TEX || !g_tex[id].used) return;
    gfx_backend_free(g_tex[id].pixels);
    memset(&g_tex[id], 0, sizeof g_tex[id]);
    if (g_bound_tex == id) g_bound_tex = 0;
}

void gfx_tex_bind(int id) {
    g_bound_tex = (id > 0 && id < GFX_MAX_TEX && g_tex[id].used) ? id : 0;
}

int gfx_tex_width(int id) { return (id > 0 && id < GFX_MAX_TEX && g_tex[id].used) ? g_tex[id].w : 0; }
int gfx_tex_height(int id) { return (id > 0 && id < GFX_MAX_TEX && g_tex[id].used) ? g_tex[id].h : 0; }
