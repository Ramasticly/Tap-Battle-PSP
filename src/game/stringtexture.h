/* stringtexture.h - port de StringTexture.java: textura de 512x512 onde o jogo escreve textos em
 * tempo de execucao (menus, dialogos), uma linha abaixo da outra a partir do topo.
 *
 * No Android o texto era desenhado com Canvas/Paint (fonte do sistema) num Bitmap premultiplicado.
 * Aqui os glifos vem da fonte PGF do firmware (flash0:/font/jpn0.pgf), decodificados na CPU, e sao
 * compostos (premultiplicado, "src over") num buffer RGBA enviado como textura no flash().
 * As metricas da linha (top/bottom do FontMetrics) imitam a fonte padrao do Android (Roboto), para o
 * layout do jogo bater com o original. */
#ifndef STRINGTEXTURE_H
#define STRINGTEXTURE_H
#include <stdint.h>
#include <stdbool.h>
#include "pgf.h"

#define STRINGTEXTURE_SIZE 512

typedef struct RectF { float left, top, right, bottom; } RectF;

typedef struct StringTexture {
    int tex;                 /* id gfx (0 ate o primeiro flash) */
    uint8_t *base;           /* RGBA premultiplicado, 512x512 (NULL depois de Dispose) */
    int ypos;
    int drawCount;
    bool bFirstFlash;
} StringTexture;

/* Fonte usada por todos os StringTexture (NULL = so metricas, nada e desenhado). */
void StringTexture_SetFont(PgfFont *font);
PgfFont *StringTexture_Font(void);

void StringTexture_New(StringTexture *st);
int  StringTexture_GetImage(const StringTexture *st);
int  StringTexture_GetWidth(const StringTexture *st);
int  StringTexture_GetHeight(const StringTexture *st);
void StringTexture_Dispose(StringTexture *st);
/* drawString(str, size, r, g, b, a): str em UTF-8. Retorna false onde o Java retorna null. */
bool StringTexture_drawString(StringTexture *st, const char *str, int size, int r, int g, int b, int a, RectF *out);
void StringTexture_clear(StringTexture *st);
void StringTexture_flash(StringTexture *st);

#endif
