/* gfx_soft.c - rasterizador por software (PC). Reproduz o que o GU faz para o caso 2D do jogo:
 * transformacao proj*modelview, triangulos com cor por vertice, textura MODULATE com
 * filtro nearest/bilinear e CLAMP, e blend GL. Serve para testes e capturas de tela. */
#ifndef __PSP__
#include "gfx_internal.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

static uint32_t g_fb[GFX_SCREEN_W * GFX_SCREEN_H];   /* ABGR */

void *gfx_backend_alloc(size_t size) { return malloc(size); }
void gfx_backend_free(void *p) { free(p); }
void gfx_backend_tex_deleted(GfxTex *t) { (void)t; }
void gfx_backend_tex_changed(GfxTex *t) { (void)t; }

bool gfx_init(void) { memset(g_fb, 0, sizeof g_fb); return true; }
void gfx_shutdown(void) {}
void gfx_begin_frame(void) {}
void gfx_end_frame(void) {}

void gfx_clear(uint32_t abgr) {
    for (int i = 0; i < GFX_SCREEN_W * GFX_SCREEN_H; i++) g_fb[i] = abgr;
}

typedef struct { float x, y, u, v, c[4]; } SV;   /* vertice ja em coordenadas de tela */

static int clampi(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }

static void unpack(uint32_t c, float o[4]) {
    o[0] = (c & 255) / 255.f; o[1] = (c >> 8 & 255) / 255.f;
    o[2] = (c >> 16 & 255) / 255.f; o[3] = (c >> 24 & 255) / 255.f;
}

static void sample(const GfxTex *t, float u, float v, float o[4]) {
    /* u,v ja em coordenadas do buffer (u*us + uo), normalizadas por pw x ph */
    float fx = u * t->pw - 0.5f, fy = v * t->ph - 0.5f;
    if (!t->linear) {
        int x = (int)floorf(u * t->pw), y = (int)floorf(v * t->ph);
        x = clampi(x, 0, t->pw - 1);
        y = clampi(y, 0, t->ph - 1);
        unpack(gfx_tex_texel(t, x, y), o);
        return;
    }
    int x0 = (int)floorf(fx), y0 = (int)floorf(fy);
    float ax = fx - x0, ay = fy - y0;
    float acc[4] = {0, 0, 0, 0};
    for (int j = 0; j < 2; j++)
        for (int i = 0; i < 2; i++) {
            int x = x0 + i, y = y0 + j;
            x = clampi(x, 0, t->pw - 1);
            y = clampi(y, 0, t->ph - 1);
            float w = (i ? ax : 1 - ax) * (j ? ay : 1 - ay), p[4];
            unpack(gfx_tex_texel(t, x, y), p);
            for (int k = 0; k < 4; k++) acc[k] += p[k] * w;
        }
    memcpy(o, acc, sizeof acc);
}

static float factor(int f, const float s[4], int k) {
    switch (f) {
    case GFX_ONE: return 1.f;
    case GFX_SRC_ALPHA: return s[3];
    case GFX_ONE_MINUS_SRC_ALPHA: return 1.f - s[3];
    default: (void)k; return 0.f;
    }
}

static void plot(int x, int y, const float s[4]) {
    uint32_t *p = &g_fb[y * GFX_SCREEN_W + x];
    float d[4], fs = factor(g_blend_src, s, 0), fd = factor(g_blend_dst, s, 0);
    unpack(*p, d);
    uint32_t out = 0;
    for (int k = 0; k < 4; k++) {
        float v = s[k] * fs + d[k] * fd;
        if (k == 3) v = s[3] * fs + d[3] * fd;
        v = v < 0 ? 0 : v > 1 ? 1 : v;
        out |= (uint32_t)(v * 255.f + 0.5f) << (8 * k);
    }
    *p = out;
}

static void raster(const SV *a, const SV *b, const SV *c, const GfxTex *t) {
    float area = (b->x - a->x) * (c->y - a->y) - (b->y - a->y) * (c->x - a->x);
    if (fabsf(area) < 1e-6f) return;
    int minx = (int)floorf(fminf(a->x, fminf(b->x, c->x))), maxx = (int)ceilf(fmaxf(a->x, fmaxf(b->x, c->x)));
    int miny = (int)floorf(fminf(a->y, fminf(b->y, c->y))), maxy = (int)ceilf(fmaxf(a->y, fmaxf(b->y, c->y)));
    minx = clampi(minx, 0, GFX_SCREEN_W); maxx = clampi(maxx, 0, GFX_SCREEN_W);
    miny = clampi(miny, 0, GFX_SCREEN_H); maxy = clampi(maxy, 0, GFX_SCREEN_H);
    for (int y = miny; y < maxy; y++)
        for (int x = minx; x < maxx; x++) {
            float px = x + 0.5f, py = y + 0.5f;
            float w0 = ((b->x - px) * (c->y - py) - (b->y - py) * (c->x - px)) / area;
            float w1 = ((c->x - px) * (a->y - py) - (c->y - py) * (a->x - px)) / area;
            float w2 = 1.f - w0 - w1;
            if (w0 < 0 || w1 < 0 || w2 < 0) continue;
            float col[4];
            for (int k = 0; k < 4; k++) col[k] = a->c[k] * w0 + b->c[k] * w1 + c->c[k] * w2;
            if (t) {
                float tx[4];
                sample(t, (a->u * w0 + b->u * w1 + c->u * w2) * t->us + t->uo,
                          (a->v * w0 + b->v * w1 + c->v * w2) * t->vs + t->vo, tx);
                for (int k = 0; k < 4; k++) col[k] *= tx[k];
            }
            plot(x, y, col);
        }
}

void gfx_draw_triangles(const GfxVertex *v, int n) {
    g_gfx_tris += (uint32_t)n / 3;
    g_gfx_draws++;
    GfxMat mvp;
    gfx_mat_mul(&mvp, &g_proj, &g_mv);
    const GfxTex *t = g_bound_tex ? &g_tex[g_bound_tex] : NULL;
    for (int i = 0; i + 2 < n; i += 3) {
        SV s[3];
        for (int k = 0; k < 3; k++) {
            const GfxVertex *q = &v[i + k];
            const float *m = mvp.m;
            float cx = m[0] * q->x + m[4] * q->y + m[8] * q->z + m[12];
            float cy = m[1] * q->x + m[5] * q->y + m[9] * q->z + m[13];
            float cw = m[3] * q->x + m[7] * q->y + m[11] * q->z + m[15];
            if (cw == 0) cw = 1;
            s[k].x = (cx / cw * 0.5f + 0.5f) * GFX_SCREEN_W;
            s[k].y = (1.f - (cy / cw * 0.5f + 0.5f)) * GFX_SCREEN_H;
            s[k].u = q->u; s[k].v = q->v;
            unpack(q->color, s[k].c);
        }
        raster(&s[0], &s[1], &s[2], t);
    }
}

bool gfx_save_screenshot(const char *path) {
    FILE *f = fopen(path, "wb");
    if (!f) return false;
    fprintf(f, "P6\n%d %d\n255\n", GFX_SCREEN_W, GFX_SCREEN_H);
    for (int i = 0; i < GFX_SCREEN_W * GFX_SCREEN_H; i++) {
        uint8_t rgb[3] = { (uint8_t)g_fb[i], (uint8_t)(g_fb[i] >> 8), (uint8_t)(g_fb[i] >> 16) };
        fwrite(rgb, 1, 3, f);
    }
    fclose(f);
    return true;
}
#endif
