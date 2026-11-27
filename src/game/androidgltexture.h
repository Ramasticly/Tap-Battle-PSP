/* androidgltexture.h - port de AndroidGLTexture.java (textura avulsa: loadingImage, imageTexture).
 * Aceita PNG ou PTX (texture.c). Largura/altura = tamanho original da imagem.
 *
 * offscreen.java (FBO) tambem fica aqui: o jogo so cria o offscreen quando iFrameScalWidth > 0, valor
 * que vem de uma configuracao baixada da internet. Offline, e no PSP, Init devolve false, o mesmo
 * caminho do original num aparelho sem GL_OES_framebuffer_object (bFOB = false). */
#ifndef ANDROIDGLTEXTURE_H
#define ANDROIDGLTEXTURE_H
#include <stdint.h>
#include <stdbool.h>

typedef struct AndroidGLTexture { int tex; int width, height; } AndroidGLTexture;

void AndroidGLTexture_New(AndroidGLTexture *t);
int  AndroidGLTexture_GetImage(const AndroidGLTexture *t);
int  AndroidGLTexture_GetWidth(const AndroidGLTexture *t);
int  AndroidGLTexture_GetHeight(const AndroidGLTexture *t);
void AndroidGLTexture_Dispose(AndroidGLTexture *t);
/* loadTexture(gl, bArr, off, len, linear) */
bool AndroidGLTexture_loadTextureRange(AndroidGLTexture *t, const int8_t *data, int32_t off, int32_t len, bool linear);
/* loadTexture(gl, bArr) (filtro linear) */
bool AndroidGLTexture_loadTexture(AndroidGLTexture *t, const int8_t *data);

typedef struct offscreen { bool bFOB; } offscreen;
void offscreen_New(offscreen *o);
bool offscreen_Init(offscreen *o, int w, int h);
void offscreen_bind(offscreen *o);
void offscreen_bindClear(offscreen *o);
void offscreen_draw(offscreen *o, int x, int y, int w, int h);
void offscreen_Dispose(offscreen *o);

#endif
