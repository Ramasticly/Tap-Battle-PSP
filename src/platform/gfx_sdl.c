/* gfx_sdl.c - backend SDL3 (PC jogavel): triangulos pela GPU com SDL_RenderGeometry.
 * A matriz proj*modelview (gfx_common.c) e aplicada na CPU; o alvo logico e 480x272 (como o PSP),
 * escalado na janela com faixas pretas. As texturas no formato do GU (8888/CLUT8/CLUT4, com ou sem
 * swizzle) sao convertidas para RGBA na primeira vez que forem desenhadas depois de mudar. */
#ifdef TB_SDL
#include "gfx_internal.h"
#include "sdl_internal.h"
#include "plat.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static SDL_Window *g_win;
static SDL_Renderer *g_ren;
static SDL_Texture *g_sdl_tex[GFX_MAX_TEX];
static bool g_dirty[GFX_MAX_TEX];

SDL_Window *sdl_window(void) { return g_win; }
SDL_Renderer *sdl_renderer(void) { return g_ren; }

void *gfx_backend_alloc(size_t size) { return malloc(size); }
void gfx_backend_free(void *p) { free(p); }
void gfx_backend_tex_changed(GfxTex *t) { g_dirty[t - g_tex] = true; }
void gfx_backend_tex_deleted(GfxTex *t) {
    int id = (int)(t - g_tex);
    if (g_sdl_tex[id]) { SDL_DestroyTexture(g_sdl_tex[id]); g_sdl_tex[id] = NULL; }
    g_dirty[id] = false;
}

void sdl_toggle_fullscreen(void) {
    if (!g_win) return;
    bool fs = (SDL_GetWindowFlags(g_win) & SDL_WINDOW_FULLSCREEN) != 0;
    SDL_SetWindowFullscreen(g_win, !fs);
}

bool gfx_init(void) {
    g_win = SDL_CreateWindow("Tap Battle", GFX_SCREEN_W * 2, GFX_SCREEN_H * 2, SDL_WINDOW_RESIZABLE);
    if (!g_win) { fprintf(stderr, "SDL_CreateWindow: %s\n", SDL_GetError()); return false; }
    g_ren = SDL_CreateRenderer(g_win, NULL);
    if (!g_ren) { fprintf(stderr, "SDL_CreateRenderer: %s\n", SDL_GetError()); return false; }
    SDL_SetRenderVSync(g_ren, 1);
    plat_log("gfx", "SDL %d.%d.%d, renderizador %s, video %s", SDL_MAJOR_VERSION, SDL_MINOR_VERSION, SDL_MICRO_VERSION,
             SDL_GetRendererName(g_ren), SDL_GetCurrentVideoDriver());
    SDL_SetRenderLogicalPresentation(g_ren, GFX_SCREEN_W, GFX_SCREEN_H, SDL_LOGICAL_PRESENTATION_LETTERBOX);
    SDL_HideCursor();   /* o jogo desenha o proprio cursor */
    return true;
}

void gfx_shutdown(void) {
    for (int i = 0; i < GFX_MAX_TEX; i++)
        if (g_sdl_tex[i]) { SDL_DestroyTexture(g_sdl_tex[i]); g_sdl_tex[i] = NULL; }
    if (g_ren) SDL_DestroyRenderer(g_ren);
    if (g_win) SDL_DestroyWindow(g_win);
    g_ren = NULL; g_win = NULL;
}

void gfx_begin_frame(void) {}

void gfx_end_frame(void) { SDL_RenderPresent(g_ren); }

void gfx_clear(uint32_t abgr) {
    SDL_SetRenderDrawColor(g_ren, abgr & 255, abgr >> 8 & 255, abgr >> 16 & 255, abgr >> 24 & 255);
    SDL_RenderClear(g_ren);
}

/* Converte o buffer inteiro (pw x ph, com o preenchimento transparente) para ABGR8888. */
static SDL_Texture *upload(int id) {
    GfxTex *t = &g_tex[id];
    if (g_sdl_tex[id] && (g_sdl_tex[id]->w != t->pw || g_sdl_tex[id]->h != t->ph)) {
        SDL_DestroyTexture(g_sdl_tex[id]);
        g_sdl_tex[id] = NULL;
    }
    if (!g_sdl_tex[id]) {
        g_sdl_tex[id] = SDL_CreateTexture(g_ren, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_STATIC, t->pw, t->ph);
        if (!g_sdl_tex[id]) return NULL;
    }
    SDL_SetTextureScaleMode(g_sdl_tex[id], t->linear ? SDL_SCALEMODE_LINEAR : SDL_SCALEMODE_NEAREST);
    if (t->fmt == GFX_FMT_8888 && !t->swizzled) {
        SDL_UpdateTexture(g_sdl_tex[id], NULL, t->pixels, t->pw * 4);
    } else {
        uint32_t *buf = (uint32_t *)malloc((size_t)t->pw * t->ph * 4);
        if (buf) {
            for (int y = 0; y < t->ph; y++)
                for (int x = 0; x < t->pw; x++) buf[y * t->pw + x] = gfx_tex_texel(t, x, y);
            SDL_UpdateTexture(g_sdl_tex[id], NULL, buf, t->pw * 4);
            free(buf);
        }
    }
    g_dirty[id] = false;
    return g_sdl_tex[id];
}

/* Fatores GL do jogo -> modos do SDL (os comuns sao nativos, inclusive no renderizador por software). */
static SDL_BlendMode blend_mode(void) {
    int s = g_blend_src, d = g_blend_dst;
    if (s == GFX_ONE && d == GFX_ONE_MINUS_SRC_ALPHA) return SDL_BLENDMODE_BLEND_PREMULTIPLIED;
    if (s == GFX_SRC_ALPHA && d == GFX_ONE_MINUS_SRC_ALPHA) return SDL_BLENDMODE_BLEND;
    if (s == GFX_SRC_ALPHA && d == GFX_ONE) return SDL_BLENDMODE_ADD;
    if (s == GFX_ONE && d == GFX_ONE) return SDL_BLENDMODE_ADD_PREMULTIPLIED;
    if (s == GFX_ONE && d == GFX_ZERO) return SDL_BLENDMODE_NONE;
    SDL_BlendFactor f[4] = { SDL_BLENDFACTOR_ZERO, SDL_BLENDFACTOR_ONE, SDL_BLENDFACTOR_SRC_ALPHA,
                             SDL_BLENDFACTOR_ONE_MINUS_SRC_ALPHA };
    int si = s == GFX_ONE ? 1 : s == GFX_SRC_ALPHA ? 2 : s == GFX_ONE_MINUS_SRC_ALPHA ? 3 : 0;
    int di = d == GFX_ONE ? 1 : d == GFX_SRC_ALPHA ? 2 : d == GFX_ONE_MINUS_SRC_ALPHA ? 3 : 0;
    return SDL_ComposeCustomBlendMode(f[si], f[di], SDL_BLENDOPERATION_ADD, f[si], f[di], SDL_BLENDOPERATION_ADD);
}

#define MAXV 4096
void gfx_draw_triangles(const GfxVertex *v, int n) {
    static SDL_Vertex out[MAXV];
    g_gfx_tris += (uint32_t)n / 3;
    g_gfx_draws++;
    if (n < 3) return;
    GfxMat mvp;
    gfx_mat_mul(&mvp, &g_proj, &g_mv);
    const float *m = mvp.m;
    GfxTex *t = g_bound_tex ? &g_tex[g_bound_tex] : NULL;
    SDL_Texture *tex = NULL;
    if (t) {
        tex = (g_dirty[g_bound_tex] || !g_sdl_tex[g_bound_tex]) ? upload(g_bound_tex) : g_sdl_tex[g_bound_tex];
    }
    SDL_BlendMode bm = blend_mode();
    if (tex) SDL_SetTextureBlendMode(tex, bm);
    else SDL_SetRenderDrawBlendMode(g_ren, bm);
    for (int base = 0; base < n; base += MAXV - MAXV % 3) {
        int cnt = n - base < MAXV - MAXV % 3 ? n - base : MAXV - MAXV % 3;
        for (int i = 0; i < cnt; i++) {
            const GfxVertex *q = &v[base + i];
            float cx = m[0] * q->x + m[4] * q->y + m[8] * q->z + m[12];
            float cy = m[1] * q->x + m[5] * q->y + m[9] * q->z + m[13];
            float cw = m[3] * q->x + m[7] * q->y + m[11] * q->z + m[15];
            if (cw == 0) cw = 1;
            out[i].position.x = (cx / cw * 0.5f + 0.5f) * GFX_SCREEN_W;
            out[i].position.y = (1.f - (cy / cw * 0.5f + 0.5f)) * GFX_SCREEN_H;
            uint32_t c = q->color;
            out[i].color.r = (c & 255) / 255.f;
            out[i].color.g = (c >> 8 & 255) / 255.f;
            out[i].color.b = (c >> 16 & 255) / 255.f;
            out[i].color.a = (c >> 24 & 255) / 255.f;
            if (t) {
                out[i].tex_coord.x = q->u * t->us + t->uo;
                out[i].tex_coord.y = q->v * t->vs + t->vo;
            } else {
                out[i].tex_coord.x = out[i].tex_coord.y = 0;
            }
        }
        SDL_RenderGeometry(g_ren, tex, out, cnt, NULL, 0);
    }
}

bool gfx_save_screenshot(const char *path) {
    SDL_Surface *s = SDL_RenderReadPixels(g_ren, NULL);
    if (!s) return false;
    SDL_Surface *c = SDL_ConvertSurface(s, SDL_PIXELFORMAT_RGB24);
    SDL_DestroySurface(s);
    if (!c) return false;
    FILE *f = plat_fopen(path, "wb");
    if (!f) { SDL_DestroySurface(c); return false; }
    fprintf(f, "P6\n%d %d\n255\n", c->w, c->h);
    for (int y = 0; y < c->h; y++) fwrite((const uint8_t *)c->pixels + (size_t)y * c->pitch, 3, (size_t)c->w, f);
    fclose(f);
    SDL_DestroySurface(c);
    return true;
}
#endif
