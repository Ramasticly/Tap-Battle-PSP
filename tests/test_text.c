/* test_text.c - StringTexture + fonte PGF no PC.
 * Uso: TB_FONT=<jpn0.pgf> TB_SHOT=saida.ppm build/host/test_text
 * Verifica metricas (iguais ao FontMetrics do Android), cobertura dos glifos e grava uma captura
 * com o texto desenhado pelo Graphics2D, do jeito que o TCBManajer faz (DrawText -> task 34). */
#include "platform/plat.h"
#include "platform/gfx.h"
#include "game/graphics2d.h"
#include "game/glrender.h"
#include "game/stringtexture.h"
#include "game/jstring.h"
#include "game/structs.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int fails;
#define CHECK(c) do { if (!(c)) { printf("FALHOU %s:%d: %s\n", __FILE__, __LINE__, #c); fails++; } } while (0)

/* Desenha a regiao do StringTexture como o jogo (uv = rect / 512). */
static void draw_rect(const StringTexture *st, const RectF *r, int x, int y) {
    int w = (int)(r->right - r->left), h = (int)(r->bottom - r->top);
    G2D_drawTextureRect(StringTexture_GetImage(st), x, y, w, h, r->left / 512.f, r->top / 512.f,
                        w / 512.f, h / 512.f);
}

int main(void) {
    plat_init();
    gfx_init();
    GlobalWork gw;
    GlobalWork_New(&gw);
    G2D_Init();
    GLRender_InitScreen(&gw, GFX_SCREEN_W, GFX_SCREEN_H);

    const char *fp = getenv("TB_FONT");
    PgfFont *font = fp ? pgf_load(fp) : NULL;
    CHECK(font != NULL);
    StringTexture_SetFont(font);

    /* glifos basicos existem e tem bitmap */
    PgfGlyph g;
    CHECK(pgf_glyph(font, 'A', &g) && g.w > 0 && g.h > 0 && g.alpha && g.advance64 > 0);
    int maxv = 0;
    for (int i = 0; g.alpha && i < g.w * g.h; i++) if (g.alpha[i] > maxv) maxv = g.alpha[i];
    CHECK(maxv == 15);
    free(g.alpha);
    CHECK(pgf_glyph(font, 0x30C9, &g) && g.w > 0);    /* ド */
    free(g.alpha);
    CHECK(pgf_glyph(font, ' ', &g) && g.advance64 > 0);
    free(g.alpha);
    CHECK(!pgf_glyph(font, 0x10, &g));                /* antes do primeiro glifo */

    StringTexture st;
    StringTexture_New(&st);
    StringTexture_flash(&st);                          /* 1o flash cria a textura (e limpa) */
    CHECK(StringTexture_GetImage(&st) != 0 && StringTexture_GetWidth(&st) == 512);

    /* Shift_JIS como vem do .pac -> UTF-8 */
    static const unsigned char sj[] = { 0x83,0x68,0x83,0x89,0x83,0x53,0x83,0x93,0x83,0x7B,0x81,0x5B,0x83,0x8B,
                                        0x20,0x83,0x5E,0x83,0x62,0x83,0x76,0x83,0x6F,0x83,0x67,0x83,0x8B };
    char *jp = JStr_fromBytes((const int8_t *)sj, 0, sizeof sj, "Shift_JIS");
    CHECK(jp && strcmp(jp, "ドラゴンボール タップバトル") == 0);

    RectF r1, r2, r3;
    CHECK(StringTexture_drawString(&st, jp, 16, 255, 255, 255, 255, &r1));
    CHECK(StringTexture_drawString(&st, "Tap Battle PSP 123", 12, 255, 220, 40, 255, &r2));
    CHECK(StringTexture_drawString(&st, "初回データをダウンロードします。", 16, 120, 200, 255, 255, &r3));
    /* Roboto: ceil(-1.056*16) = -16, ceil(0.271*16) = 5 -> 21; tamanho 12: -12 e 4 -> 16 */
    CHECK(r1.top == 0 && r1.bottom == 21);
    CHECK(r2.top == 21 && r2.bottom == 37);
    CHECK(r3.top == 37 && r3.bottom == 58);
    CHECK(r1.right > 100 && r1.right < 300);
    CHECK(st.drawCount == 3 && st.ypos == 58);
    StringTexture_flash(&st);
    CHECK(st.drawCount == 0);
    /* tem pixel pintado na 1a linha e nada abaixo da ultima */
    int painted = 0, below = 0;
    for (int y = 0; y < 512; y++)
        for (int x = 0; x < 512; x++) {
            int a = st.base[(y * 512 + x) * 4 + 3];
            if (a && y < 21) painted++;
            if (a && y >= 58) below++;
        }
    CHECK(painted > 50);
    CHECK(below == 0);

    /* ypos >= 512 -> null */
    StringTexture t2;
    StringTexture_New(&t2);
    t2.ypos = 512;
    CHECK(!StringTexture_drawString(&t2, "x", 16, 0, 0, 0, 255, NULL));
    StringTexture_Dispose(&t2);

    gfx_begin_frame();
    G2D_clear();
    G2D_drawMode(G2D_DRAW_MODE_NORMAL_ADD);           /* textura premultiplicada */
    G2D_clearMatrix();
    G2D_translate(gw.iScreenDrawOffsetX, -gw.iScreenDrawOffsetY, 0);
    G2D_setColor(30, 40, 90, 255);
    G2D_drawFillRect(0, 0, 480, 320);
    G2D_setColorGl(255, 255, 255, 255);
    draw_rect(&st, &r1, 20, 40);
    draw_rect(&st, &r2, 20, 80);
    draw_rect(&st, &r3, 20, 120);
    G2D_flash();
    gfx_end_frame();
    const char *shot = getenv("TB_SHOT");
    if (shot) gfx_save_screenshot(shot);

    free(jp);
    StringTexture_Dispose(&st);
    pgf_free(font);
    printf(fails ? "%d falha(s)\n" : "OK: todos os testes de texto passaram\n", fails);
    return fails ? 1 : 0;
}
