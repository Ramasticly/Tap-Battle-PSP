/* gfx.h - subconjunto minimo do GL ES 1.0 que o jogo usa (via Graphics2D), sobre:
 *   gfx_gu.c   -> sceGu (PSP)
 *   gfx_soft.c -> rasterizador por software (PC, para testes e capturas de tela)
 *
 * Convencoes (iguais ao Android original):
 *   - projecao ortografica centrada, eixo Y para cima (o jogo nega Y ao gerar vertices);
 *   - UV normalizado em relacao ao tamanho ORIGINAL da imagem (w x h). Como a textura PSP
 *     e preenchida ate potencia de 2 e pode ser reduzida para caber em 512x512, o backend
 *     corrige a escala de UV sozinho: o jogo nunca percebe a diferenca;
 *   - cores em ABGR 8888 (formato nativo do GU: 0xAABBGGRR). */
#ifndef GFX_H
#define GFX_H
#include <stdint.h>
#include <stdbool.h>

#define GFX_SCREEN_W 480
#define GFX_SCREEN_H 272
#define GFX_TEX_MAX  512

/* Fatores de blend aceitos (valores GL, como no codigo Java). */
#define GFX_ZERO                0
#define GFX_ONE                 1
#define GFX_SRC_ALPHA           0x0302 /* 770 */
#define GFX_ONE_MINUS_SRC_ALPHA 0x0303 /* 771 */

typedef struct GfxVertex {      /* layout = GU_TEXTURE_32BITF | GU_COLOR_8888 | GU_VERTEX_32BITF */
    float u, v;
    uint32_t color;
    float x, y, z;
} GfxVertex;

bool gfx_init(void);
void gfx_shutdown(void);
void gfx_begin_frame(void);
void gfx_end_frame(void);            /* espera vblank e troca buffers */
void gfx_clear(uint32_t abgr);

/* Matrizes (equivalente a glMatrixMode/glOrthof/glPushMatrix...). */
void gfx_projection_ortho(float l, float r, float b, float t, float n, float f);
void gfx_modelview_identity(void);
void gfx_push(void);
void gfx_pop(void);
void gfx_translate(float x, float y, float z);
void gfx_scale(float x, float y, float z);

void gfx_blend(int src, int dst);

/* Texturas: ids inteiros como no GL (0 = nenhuma). */
int  gfx_tex_create_rgba(int w, int h, const uint8_t *rgba, bool linear);
void gfx_tex_delete(int id);
void gfx_tex_bind(int id);           /* 0 = sem textura */
/* Atualiza todos os pixels de uma textura ja criada com o mesmo tamanho (texSubImage2D). */
void gfx_tex_update_rgba(int id, const uint8_t *rgba);
int  gfx_tex_width(int id);          /* tamanho ORIGINAL */
int  gfx_tex_height(int id);

/* Desenha triangulos (n multiplo de 3) com a textura ligada (ou cor pura se id 0). */
void gfx_draw_triangles(const GfxVertex *v, int n);

/* Apenas no PC: grava o quadro atual em PPM. */
bool gfx_save_screenshot(const char *path);

#endif
