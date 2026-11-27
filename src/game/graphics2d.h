/* graphics2d.h - port de Graphics2D.java (singleton). O parametro GL10 do Java foi removido:
 * todas as chamadas vao para gfx.h. Comportamento mantido, inclusive o lote de quads
 * (flush ao trocar textura/primitiva/estado) e o drawRect que no original nao desenha nada. */
#ifndef GRAPHICS2D_H
#define GRAPHICS2D_H
#include <stdint.h>

#define G2D_DRAW_FLIP_H 1
#define G2D_DRAW_FLIP_V 2
#define G2D_DRAW_MODE_NORMAL 0
#define G2D_DRAW_MODE_ADD 1
#define G2D_DRAW_MODE_SUB 2
#define G2D_DRAW_MODE_NORMAL_ADD 3

void G2D_Init(void);
void G2D_dispose(void);
int  G2D_flashCount(void);   /* campo publico iFlashCount */
int *G2D_flashCountRef(void);  /* para escrita (TCBManajer zera o contador) */
void G2D_viewport(int x, int y, int w, int h);
void G2D_clear(void);
void G2D_clearMatrix(void);
void G2D_setMatrix(int sx, int sy, int sz, int tx, int ty, int tz);
void G2D_scal(int sx, int sy, int sz);
void G2D_translate(int tx, int ty, int tz);
void G2D_bindTexture(int id);
void G2D_flash(void);
void G2D_drawTextureRect(int id, int x, int y, int w, int h, float u, float v, float uw, float vh);
void G2D_drawTextureEx(int id, int drawX, int drawY, int srcX, int srcY, int srcW, int srcH,
                       float u, float v, float uSize, float vSize, int flags, int rotate,
                       float scaleX, float scaleY);
/* vertex: pares (x,y) nos indices 0..5 e 8..9; coord: idem. */
void G2D_drawTextureQuad(int id, const int32_t *vertex, const float *coord);
void G2D_drawFillRect(int x, int y, int w, int h);
void G2D_drawRect(int x, int y, int w, int h);
void G2D_drawMode(int mode);
void G2D_setColorGl(int r, int g, int b, int a);
void G2D_setColor(int r, int g, int b, int a);

#endif
