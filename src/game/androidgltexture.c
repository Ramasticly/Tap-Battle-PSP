/* androidgltexture.c - ver androidgltexture.h. */
#include "androidgltexture.h"
#include "texture.h"
#include "jrt.h"
#include "../platform/gfx.h"

void AndroidGLTexture_New(AndroidGLTexture *t) { t->tex = 0; t->width = 0; t->height = 0; }
int AndroidGLTexture_GetImage(const AndroidGLTexture *t) { return t->tex; }
int AndroidGLTexture_GetWidth(const AndroidGLTexture *t) { return t->width; }
int AndroidGLTexture_GetHeight(const AndroidGLTexture *t) { return t->height; }

void AndroidGLTexture_Dispose(AndroidGLTexture *t) {
    if (t->tex) Texture_dispose(t->tex);
    t->tex = 0;
    t->width = 0;
    t->height = 0;
}

bool AndroidGLTexture_loadTextureRange(AndroidGLTexture *t, const int8_t *data, int32_t off, int32_t len, bool linear) {
    t->tex = 0;
    if (!data || off < 0 || len <= 0 || off + len > JLEN(data)) return false;   /* Java: excecao -> false */
    int id = Texture_loadEncoded((const uint8_t *)data + off, len, linear);
    if (!id) return false;
    t->tex = id;
    t->width = gfx_tex_width(id);
    t->height = gfx_tex_height(id);
    return true;
}

bool AndroidGLTexture_loadTexture(AndroidGLTexture *t, const int8_t *data) {
    return AndroidGLTexture_loadTextureRange(t, data, 0, JLEN(data), true);
}

/* ---------------- offscreen ---------------- */

void offscreen_New(offscreen *o) { o->bFOB = true; }
bool offscreen_Init(offscreen *o, int w, int h) { (void)w; (void)h; o->bFOB = false; return false; }
void offscreen_bind(offscreen *o) { (void)o; }
void offscreen_bindClear(offscreen *o) { (void)o; }
void offscreen_draw(offscreen *o, int x, int y, int w, int h) { (void)o; (void)x; (void)y; (void)w; (void)h; }
void offscreen_Dispose(offscreen *o) { (void)o; }
