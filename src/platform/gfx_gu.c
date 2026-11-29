/* gfx_gu.c - backend sceGu (PSP). Transformacao em hardware (GU_TRANSFORM_3D):
 * as matrizes calculadas em gfx_common.c sao enviadas com sceGuSetMatrix. */
#ifdef __PSP__
#include "gfx_internal.h"
#include <pspkernel.h>
#include <pspdisplay.h>
#include <pspgu.h>
#include <malloc.h>
#include <string.h>

#define BUF_W 512
static unsigned int __attribute__((aligned(16))) g_list[256 * 1024];
static int g_cur_tex = -1;
static int g_cur_src = -1, g_cur_dst = -1;

void *gfx_backend_alloc(size_t size) { return memalign(16, size); }
void gfx_backend_free(void *p) { free(p); }
void gfx_backend_tex_deleted(GfxTex *t) { if (g_cur_tex >= 0 && &g_tex[g_cur_tex] == t) g_cur_tex = -1; }
void gfx_backend_tex_changed(GfxTex *t) {
    sceKernelDcacheWritebackRange(t->pixels, (unsigned)t->size);
    if (t->clut) sceKernelDcacheWritebackRange(t->clut, (unsigned)t->clut_colors * 4);
    if (g_cur_tex >= 0 && &g_tex[g_cur_tex] == t) g_cur_tex = -1;   /* forca re-bind */
}

bool gfx_init(void) {
    /* VRAM: 2 framebuffers 8888 de 512x272 (~1,1 MB). Sem depth buffer (jogo 2D). */
    void *fb0 = (void *)0;
    void *fb1 = (void *)(BUF_W * GFX_SCREEN_H * 4);
    sceGuInit();
    sceGuStart(GU_DIRECT, g_list);
    sceGuDrawBuffer(GU_PSM_8888, fb0, BUF_W);
    sceGuDispBuffer(GFX_SCREEN_W, GFX_SCREEN_H, fb1, BUF_W);
    sceGuOffset(2048 - GFX_SCREEN_W / 2, 2048 - GFX_SCREEN_H / 2);
    sceGuViewport(2048, 2048, GFX_SCREEN_W, GFX_SCREEN_H);
    sceGuScissor(0, 0, GFX_SCREEN_W, GFX_SCREEN_H);
    sceGuEnable(GU_SCISSOR_TEST);
    sceGuDisable(GU_DEPTH_TEST);
    sceGuDisable(GU_CULL_FACE);
    sceGuShadeModel(GU_SMOOTH);
    sceGuEnable(GU_BLEND);
    sceGuTexFunc(GU_TFX_MODULATE, GU_TCC_RGBA);
    sceGuFinish();
    sceGuSync(0, 0);
    sceDisplayWaitVblankStart();
    sceGuDisplay(GU_TRUE);
    return true;
}

void gfx_shutdown(void) { sceGuTerm(); }

void gfx_begin_frame(void) {
    sceGuStart(GU_DIRECT, g_list);
    g_cur_tex = -1; g_cur_src = g_cur_dst = -1;
    g_matrix_dirty = true;
}

void gfx_end_frame(void) {
    sceGuFinish();
    sceGuSync(0, 0);
    sceDisplayWaitVblankStart();
    sceGuSwapBuffers();
}

void gfx_clear(uint32_t abgr) {
    sceGuClearColor(abgr);
    sceGuClear(GU_COLOR_BUFFER_BIT);
}

static int gu_factor(int f, unsigned *fix) {
    switch (f) {
    case GFX_SRC_ALPHA: return GU_SRC_ALPHA;
    case GFX_ONE_MINUS_SRC_ALPHA: return GU_ONE_MINUS_SRC_ALPHA;
    case GFX_ONE: *fix = 0xFFFFFFFF; return GU_FIX;
    default: *fix = 0; return GU_FIX;
    }
}

static void apply_state(void) {
    if (g_matrix_dirty) {
        ScePspFMatrix4 p, v, ident;
        memcpy(&p, g_proj.m, sizeof p);
        memcpy(&v, g_mv.m, sizeof v);
        GfxMat id; gfx_mat_identity(&id); memcpy(&ident, id.m, sizeof ident);
        sceGuSetMatrix(GU_PROJECTION, &p);
        sceGuSetMatrix(GU_VIEW, &ident);
        sceGuSetMatrix(GU_MODEL, &v);
        g_matrix_dirty = false;
    }
    if (g_blend_src != g_cur_src || g_blend_dst != g_cur_dst) {
        unsigned fs = 0, fd = 0;
        int s = gu_factor(g_blend_src, &fs), d = gu_factor(g_blend_dst, &fd);
        sceGuBlendFunc(GU_ADD, s, d, fs, fd);
        g_cur_src = g_blend_src; g_cur_dst = g_blend_dst;
    }
    if (g_bound_tex != g_cur_tex) {
        if (g_bound_tex) {
            GfxTex *t = &g_tex[g_bound_tex];
            sceGuEnable(GU_TEXTURE_2D);
            int psm = t->fmt == GFX_FMT_CLUT8 ? GU_PSM_T8 : t->fmt == GFX_FMT_CLUT4 ? GU_PSM_T4 : GU_PSM_8888;
            if (t->clut) {
                sceGuClutMode(GU_PSM_8888, 0, 0xFF, 0);
                sceGuClutLoad(t->clut_colors / 8, t->clut);   /* blocos de 8 cores */
            }
            sceGuTexMode(psm, 0, 0, t->swizzled ? 1 : 0);
            sceGuTexImage(0, t->pw, t->ph, t->pw, t->pixels);
            sceGuTexFilter(t->linear ? GU_LINEAR : GU_NEAREST, t->linear ? GU_LINEAR : GU_NEAREST);
            sceGuTexWrap(GU_CLAMP, GU_CLAMP);
            sceGuTexScale(t->us, t->vs);
            sceGuTexOffset(t->uo, t->vo);
            sceGuTexFlush();
        } else {
            sceGuDisable(GU_TEXTURE_2D);
        }
        g_cur_tex = g_bound_tex;
    }
}

void gfx_draw_triangles(const GfxVertex *v, int n) {
    g_gfx_tris += (uint32_t)n / 3;
    g_gfx_draws++;
    if (n < 3) return;
    apply_state();
    GfxVertex *mem = (GfxVertex *)sceGuGetMemory((int)(sizeof(GfxVertex) * n));
    memcpy(mem, v, sizeof(GfxVertex) * n);
    sceGuDrawArray(GU_TRIANGLES, GU_TEXTURE_32BITF | GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_3D,
                   n, 0, mem);
}

bool gfx_save_screenshot(const char *path) { (void)path; return false; }
#endif
