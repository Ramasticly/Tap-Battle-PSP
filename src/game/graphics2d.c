/* graphics2d.c - port de Graphics2D.java. Ver graphics2d.h. */
#include "graphics2d.h"
#include "../platform/gfx.h"
#include "../platform/plat.h"
#include <math.h>
#include <string.h>

enum { PRIM_RECT = 0, PRIM_FILLRECT = 1, PRIM_TEXTURE = 3 };

/* Capacidades do original: 127 shorts de vertice (=> flush quando > 115 / > 109). */
#define VTX_MAX 127
#define IDX_MAX 190

static struct {
    int init;
    int16_t vertex[VTX_MAX + 1];
    float coord[VTX_MAX + 1];
    float color[2 * VTX_MAX];
    uint8_t index[IDX_MAX];
    float work[8];
    int scal[3], translate[3], viewport[4];
    int pushMatrix;
    int bindID, primType, drawMode;
    int r, g, b, a;                 /* setColor (primitivas sem textura) */
    int glr, glg, glb, gla;         /* cache de setColorGl (comeca em 0 como no Java) */
    uint32_t glColor;               /* cor GL real (glColor4f); o GL comeca em branco */
    int vtx, crd, col, idx, idxPos;
    int flashCount;
} S;

int G2D_flashCount(void) { return S.flashCount; }
int *G2D_flashCountRef(void) { return &S.flashCount; }

void G2D_Init(void) {
    if (S.init) return;
    memset(&S, 0, sizeof S);
    S.bindID = -1;
    S.primType = -1;
    S.drawMode = -1;
    S.glr = S.glg = S.glb = S.gla = 0;
    S.glColor = 0xFFFFFFFF;
    S.scal[0] = S.scal[1] = S.scal[2] = 100;
    S.init = 1;
}

void G2D_dispose(void) { S.init = 0; }

void G2D_viewport(int x, int y, int w, int h) {
    if (S.viewport[0] != x || S.viewport[1] != y || S.viewport[2] != w || S.viewport[3] != h) {
        G2D_flash();
        S.viewport[0] = x; S.viewport[1] = y; S.viewport[2] = w; S.viewport[3] = h;
        /* O original muda o viewport e zera a matriz de projecao; nao e usado pelo jogo. */
        LOGI("G2D", "viewport(%d,%d,%d,%d) ignorado", x, y, w, h);
    }
}

static void reset_batch(void) { S.idx = S.idxPos = S.vtx = S.crd = S.col = 0; }

void G2D_clear(void) {
    gfx_clear(0xFF000000);
    S.bindID = -1;
    S.primType = -1;
    reset_batch();
}

void G2D_clearMatrix(void) {
    if (S.pushMatrix > 0) G2D_flash();
    for (int i = 0; i < S.pushMatrix; i++) gfx_pop();
    S.pushMatrix = 0;
    S.scal[0] = S.scal[1] = S.scal[2] = 100;
    S.translate[0] = S.translate[1] = S.translate[2] = 0;
}

void G2D_setMatrix(int sx, int sy, int sz, int tx, int ty, int tz) {
    if (S.scal[0] != sx || S.scal[1] != sy || S.scal[2] != sz ||
        S.translate[0] != tx || S.translate[1] != ty || S.translate[2] != tz) {
        G2D_flash();
        S.translate[0] = tx; S.translate[1] = ty; S.translate[2] = tz;
        S.scal[0] = sx; S.scal[1] = sy; S.scal[2] = sz;
        gfx_push();
        S.pushMatrix++;
        gfx_translate((float)tx, (float)ty, (float)tz);
        gfx_scale(sx / 100.f, sy / 100.f, sz / 100.f);
    }
}

void G2D_scal(int sx, int sy, int sz) {
    if (S.scal[0] != sx || S.scal[1] != sy || S.scal[2] != sz) {
        G2D_flash();
        S.scal[0] = sx; S.scal[1] = sy; S.scal[2] = sz;
        gfx_push();
        S.pushMatrix++;
        gfx_scale(sx / 100.f, sy / 100.f, sz / 100.f);
    }
}

void G2D_translate(int tx, int ty, int tz) {
    if (S.translate[0] != tx || S.translate[1] != ty || S.translate[2] != tz) {
        G2D_flash();
        S.translate[0] = tx; S.translate[1] = ty; S.translate[2] = tz;
        gfx_push();
        S.pushMatrix++;
        gfx_translate((float)tx, (float)ty, (float)tz);
    }
}

void G2D_bindTexture(int id) {
    if (S.primType != PRIM_TEXTURE) {
        G2D_flash();
        gfx_tex_bind(id);
        S.bindID = id;
        return;
    }
    if (S.bindID != id) {
        G2D_flash();
        S.bindID = id;
        gfx_tex_bind(id);
    }
}

static uint32_t pack(float r, float g, float b, float a) {
    int R = (int)(r * 255.f + .5f), G = (int)(g * 255.f + .5f), B = (int)(b * 255.f + .5f), A = (int)(a * 255.f + .5f);
    return (uint32_t)A << 24 | (uint32_t)B << 16 | (uint32_t)G << 8 | (uint32_t)R;
}

void G2D_flash(void) {
    if (S.vtx <= 0) { S.vtx = 0; return; }
    S.flashCount++;
    GfxVertex out[IDX_MAX];
    int n = 0;
    if (S.primType == PRIM_FILLRECT) {
        gfx_tex_bind(0);
        for (int i = 0; i < S.idx; i++) {
            int k = S.index[i];
            GfxVertex *v = &out[n++];
            v->u = v->v = 0;
            v->x = S.vertex[k * 2]; v->y = S.vertex[k * 2 + 1]; v->z = 0;
            v->color = pack(S.color[k * 4], S.color[k * 4 + 1], S.color[k * 4 + 2], S.color[k * 4 + 3]);
        }
        gfx_draw_triangles(out, n);
    } else if (S.primType == PRIM_TEXTURE) {
        uint32_t c = S.glColor;
        for (int i = 0; i < S.idx; i++) {
            int k = S.index[i];
            GfxVertex *v = &out[n++];
            v->u = S.coord[k * 2]; v->v = S.coord[k * 2 + 1];
            v->x = S.vertex[k * 2]; v->y = S.vertex[k * 2 + 1]; v->z = 0;
            v->color = c;
        }
        gfx_draw_triangles(out, n);
    }
    /* PRIM_RECT: o original nao tem caso no switch => nada e desenhado. */
    reset_batch();
}

/* Prepara estado para desenhar textura (comum as 3 variantes de drawTexture). */
static void begin_texture(int id) {
    if (S.primType != PRIM_TEXTURE) {
        G2D_flash();
        gfx_tex_bind(id);
        S.bindID = id;
    }
    if (S.bindID != id) {
        G2D_flash();
        S.bindID = id;
        gfx_tex_bind(id);
    } else if (S.vtx > 115) {
        G2D_flash();
    }
    S.primType = PRIM_TEXTURE;
}

static void push_indices(void) {
    static const uint8_t q[6] = { 0, 1, 2, 0, 3, 2 };
    for (int i = 0; i < 6; i++) S.index[S.idx++] = (uint8_t)(S.idxPos + q[i]);
    S.idxPos += 4;
}

static void push_v(int x, int y) { S.vertex[S.vtx++] = (int16_t)x; S.vertex[S.vtx++] = (int16_t)y; }
static void push_c(float u, float v) { S.coord[S.crd++] = u; S.coord[S.crd++] = v; }

void G2D_drawTextureRect(int id, int x, int y, int w, int h, float u, float v, float uw, float vh) {
    begin_texture(id);
    push_indices();
    push_v(x, -y);
    push_v(x, -(y + h));
    push_v(x + w, -(y + h));
    push_v(x + w, -y);
    push_c(u, v);
    push_c(u, v + vh);
    push_c(u + uw, v + vh);
    push_c(u + uw, v);
}

void G2D_drawTextureEx(int id, int drawX, int drawY, int srcX, int srcY, int srcW, int srcH,
                       float u, float v, float uSize, float vSize, int flags, int rotate,
                       float scaleX, float scaleY) {
    if (srcW == 0 || srcH == 0) return;
    begin_texture(id);
    float *w = S.work;
    float sw = srcW * scaleX, sh = srcH * scaleY;
    if ((flags & 1) && (flags & 2)) {
        w[0] = srcX + sw; w[1] = srcY + sh; w[2] = srcX + sw; w[3] = srcY;
        w[4] = srcX;      w[5] = srcY;      w[6] = srcX;      w[7] = srcY + sh;
    } else if (flags & 1) {
        w[0] = srcX + sw; w[1] = srcY;      w[2] = srcX + sw; w[3] = srcY + sh;
        w[4] = srcX;      w[5] = srcY + sh; w[6] = srcX;      w[7] = srcY;
    } else if (flags & 2) {
        w[0] = srcX;      w[1] = srcY + sh; w[2] = srcX;      w[3] = srcY;
        w[4] = srcX + sw; w[5] = srcY;      w[6] = srcX + sw; w[7] = srcY + sh;
    } else {
        w[0] = srcX;      w[1] = srcY;      w[2] = srcX;      w[3] = srcY + sh;
        w[4] = srcX + sw; w[5] = srcY + sh; w[6] = srcX + sw; w[7] = srcY;
    }
    if (rotate != 0) {
        int ang = (flags & 1) ? 360 - (rotate % 360) : rotate % 360;
        float rad = ang * 0.017453292f;
        float s = (float)sin(rad), c = (float)cos(rad);
        for (int i = 0; i < 4; i++) {
            float px = w[i * 2], py = w[i * 2 + 1];
            if (flags & 1) px -= sw;
            if (flags & 2) py -= sh;
            w[i * 2] = px * c - py * s;
            w[i * 2 + 1] = py * c + px * s;
            if (flags & 1) w[i * 2] += sw;
            if (flags & 2) w[i * 2 + 1] += sh;
        }
    }
    push_indices();
    /* (short)(int + float): Java converte float->int truncando em direcao a zero. */
    for (int i = 0; i < 4; i++)
        push_v((int)(drawX + w[i * 2]), (int)(-(drawY + w[i * 2 + 1])));
    push_c(u, v);
    push_c(u, v + vSize);
    push_c(u + uSize, v + vSize);
    push_c(u + uSize, v);
}

void G2D_drawTextureQuad(int id, const int32_t *vx, const float *cd) {
    begin_texture(id);
    push_indices();
    push_v(vx[0], vx[1]);
    push_v(vx[2], vx[3]);
    push_v(vx[4], vx[5]);
    push_v(vx[8], vx[9]);
    push_c(cd[0], cd[1]);
    push_c(cd[2], cd[3]);
    push_c(cd[4], cd[5]);
    push_c(cd[8], cd[9]);
}

static void colored_rect(int prim, int x, int y, int w, int h) {
    if (S.primType != prim) {
        G2D_flash();
        if (S.primType == PRIM_TEXTURE) gfx_tex_bind(0);
        S.bindID = -1;
    } else if (S.vtx > 109) {
        G2D_flash();
    }
    S.primType = prim;
    push_indices();
    push_v(x, -y);
    push_v(x, -(y + h));
    push_v(x + w, -(y + h));
    push_v(x + w, -y);
    float r = S.r / 255.f, g = S.g / 255.f, b = S.b / 255.f, a = S.a / 255.f;
    for (int i = 0; i < 4; i++) {
        S.color[S.col++] = r; S.color[S.col++] = g; S.color[S.col++] = b; S.color[S.col++] = a;
    }
}

void G2D_drawFillRect(int x, int y, int w, int h) { colored_rect(PRIM_FILLRECT, x, y, w, h); }
void G2D_drawRect(int x, int y, int w, int h) { colored_rect(PRIM_RECT, x, y, w, h); }

void G2D_drawMode(int mode) {
    if (S.drawMode == mode) return;
    G2D_flash();
    S.drawMode = mode;
    switch (mode) {
    case G2D_DRAW_MODE_NORMAL: gfx_blend(GFX_SRC_ALPHA, GFX_ONE_MINUS_SRC_ALPHA); break;
    case G2D_DRAW_MODE_ADD: gfx_blend(GFX_SRC_ALPHA, GFX_ONE); break;
    case G2D_DRAW_MODE_NORMAL_ADD: gfx_blend(GFX_ONE, GFX_ONE_MINUS_SRC_ALPHA); break;
    default: break;   /* SUB: o original nao muda o blend */
    }
}

void G2D_setColorGl(int r, int g, int b, int a) {
    if (S.glr != r || S.glg != g || S.glb != b || S.gla != a) {
        G2D_flash();
        S.glr = r; S.glg = g; S.glb = b; S.gla = a;
        S.glColor = pack(r / 255.f, g / 255.f, b / 255.f, a / 255.f);
    }
}

void G2D_setColor(int r, int g, int b, int a) { S.r = r; S.g = g; S.b = b; S.a = a; }
