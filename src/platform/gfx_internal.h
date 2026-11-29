/* gfx_internal.h - estado compartilhado entre gfx_common.c e os backends. */
#ifndef GFX_INTERNAL_H
#define GFX_INTERNAL_H
#include "gfx.h"
#include <stddef.h>

#define GFX_MAX_TEX   1024
#define GFX_STACK_MAX 32

typedef struct GfxTex {
    bool used;
    bool linear;
    int w, h;            /* tamanho original (o que o jogo enxerga) */
    int sw, sh;          /* tamanho armazenado (pode ser reduzido para <= 512) */
    int pw, ph;          /* potencia de 2 >= sw/sh */
    float us, vs;        /* escala de UV: sw/pw, sh/ph (com recorte: w*k/pw, k = sw/cw) */
    float uo, vo;        /* deslocamento de UV (recorte): u_buffer = u*us + uo */
    int fmt;             /* GFX_FMT_* */
    bool swizzled;       /* layout de blocos 16 bytes x 8 linhas do GU */
    void *pixels;        /* pw*ph texels no formato fmt, alinhado em 16 bytes */
    size_t size;         /* bytes em pixels */
    uint32_t *clut;      /* paleta ABGR8888 (CLUT8: 256, CLUT4: 16), alinhada em 16 bytes */
    int clut_colors;
} GfxTex;

/* Le o texel (x,y) em ABGR, considerando formato, paleta e swizzle (usado pelo backend PC). */
uint32_t gfx_tex_texel(const GfxTex *t, int x, int y);

typedef struct { float m[16]; } GfxMat;   /* coluna-maior, como o GL */

extern GfxTex g_tex[GFX_MAX_TEX];
extern int g_bound_tex;
extern GfxMat g_proj, g_mv;
extern bool g_matrix_dirty;
extern int g_blend_src, g_blend_dst;

void gfx_mat_identity(GfxMat *m);
void gfx_mat_mul(GfxMat *out, const GfxMat *a, const GfxMat *b);

/* Ganchos do backend */
void gfx_backend_tex_changed(GfxTex *t);   /* pixels mudaram (flush de cache no PSP) */
void *gfx_backend_alloc(size_t size);      /* memoria para pixels (alinhada) */
void gfx_backend_free(void *p);
void gfx_backend_tex_deleted(GfxTex *t); /* antes de liberar (o backend SDL solta a textura da GPU) */

#endif
