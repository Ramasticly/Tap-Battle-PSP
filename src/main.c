/* main.c - ponto de entrada (PSP e PC).
 *
 * Enquanto o TCBManajer nao esta portado, o programa roda um VISUALIZADOR DE .PAC:
 * carrega um pacote e desenha suas imagens em grade usando o Graphics2D portado.
 * Serve para validar GameData + texturas + Graphics2D + projecao no PSP e no PC.
 *   PSP: le assets/viewer.txt (nome do pac sem extensao, ex. "common"); X/O trocam a pagina.
 *   PC:  TB_PAC=common TB_FRAMES=2 TB_SHOT=out.ppm ./tapbattle_host */
#include "platform/plat.h"
#include "platform/gfx.h"
#include "platform/input.h"
#include "game/structs.h"
#include "game/graphics2d.h"
#include "game/gamedata.h"
#include "game/glrender.h"
#include "game/stringtexture.h"
#include "game/psp_input.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef __PSP__
#include <pspkernel.h>
PSP_MODULE_INFO("TapBattle", PSP_MODULE_USER, 0, 1);
PSP_MAIN_THREAD_ATTR(PSP_THREAD_ATTR_USER | PSP_THREAD_ATTR_VFPU);
PSP_HEAP_SIZE_KB(-1024);
void plat_set_base_from_argv0(const char *argv0);
#endif

static GlobalWork g_gw;

static void viewer_name(char *out, size_t n) {
#ifdef __PSP__
    int32_t len;
    uint8_t *b = plat_read_file(plat_path(plat_assets_dir(), "viewer.txt"), &len);
    snprintf(out, n, "common");
    if (b) {
        int k = 0;
        while (k < len && k < (int)n - 1 && b[k] > ' ') { out[k] = (char)b[k]; k++; }
        out[k] = 0;
        free(b);
    }
#else
    const char *e = getenv("TB_PAC");
    snprintf(out, n, "%s", e ? e : "common");
#endif
}

/* Desenha as imagens do pacote em grade de celulas 96x80 (coordenadas logicas 480x320). */
static void viewer_draw(GameData *gd, int page) {
    const int cw = 96, ch = 80, cols = 5, rows = 4;
    int first = page * cols * rows;
    int mode = G2D_DRAW_MODE_NORMAL;
#ifndef __PSP__
    const char *dm = getenv("TB_DRAWMODE");   /* testes: 0 normal, 1 aditivo, 3 premultiplicado */
    if (dm) mode = atoi(dm);
#endif
    G2D_drawMode(mode);
    G2D_clearMatrix();
    /* mesmo deslocamento que o jogo usa: origem logica no canto superior esquerdo */
    G2D_translate(g_gw.iScreenDrawOffsetX, -g_gw.iScreenDrawOffsetY, 0);
    for (int i = 0; i < cols * rows; i++) {
        int no = first + i;
        int x = (i % cols) * cw, y = (i / cols) * ch;
        G2D_setColor(40 + (i & 1) * 20, 40, 60, 255);
        G2D_drawFillRect(x + 1, y + 1, cw - 2, ch - 2);
        int id = GameData_getImage(gd, no);
        if (!id) continue;
        int w = GameData_getImageWidth(gd, no), h = GameData_getImageHeight(gd, no);
        float s = (float)(cw - 4) / w;
        if ((float)(ch - 4) / h < s) s = (float)(ch - 4) / h;
        if (s > 1) s = 1;
        G2D_drawTextureEx(id, x + 2, y + 2, 0, 0, w, h, 0.f, 0.f, 1.f, 1.f, 0, 0, s, s);
    }
    G2D_flash();
}

int main(int argc, char **argv) {
#ifdef __PSP__
    plat_set_base_from_argv0(argc > 0 ? argv[0] : NULL);
#else
    (void)argc; (void)argv;
#endif
    if (!plat_init()) return 1;
    if (!gfx_init()) { plat_log("main", "gfx_init falhou"); return 1; }
    input_init();
    GlobalWork_New(&g_gw);
    G2D_Init();
    GLRender_InitScreen(&g_gw, GFX_SCREEN_W, GFX_SCREEN_H);
    LOGI("main", "tela logica %dx%d escala %.3f", (int)g_gw.iScreenScalWidth, (int)g_gw.iScreenScalHeight, g_gw.fScreenScale);

    /* Fonte do firmware para o StringTexture (no PC: TB_FONT=<jpn0.pgf>) */
#ifdef __PSP__
    const char *font_path = "flash0:/font/jpn0.pgf";
#else
    const char *font_path = getenv("TB_FONT");
#endif
    PgfFont *font = font_path ? pgf_load(font_path) : NULL;
    LOGI("main", "fonte %s: %s", font_path ? font_path : "(nenhuma)", font ? "ok" : "falhou");
    StringTexture_SetFont(font);
    StringTexture st;
    StringTexture_New(&st);
    StringTexture_flash(&st);
    PspInput pin;
    PspInput_Init(&pin);

    char name[64];
    viewer_name(name, sizeof name);
    GameData gd;
    GameData_New(&gd);
    bool ok = GameData_InitFile(&gd, &g_gw, name, -1, 0);
    LOGI("main", "pac %s: %s, %d imagens, sprite=%s", name, ok ? "ok" : "falhou", (int)gd.imageCount,
         gd.sprite ? "sim" : "nao");

#ifndef __PSP__
    const char *fe = getenv("TB_FRAMES");
    int max_frames = fe ? atoi(fe) : 1;
    const char *shot = getenv("TB_SHOT");
    const char *pe = getenv("TB_PAGE");
    int page = pe ? atoi(pe) : 0;
#else
    int page = 0;
    /* Depuracao no PPSSPP: emushot.txt na pasta do jogo com o numero do quadro a capturar. */
    int shot_frame = -1;
    {
        int32_t len;
        uint8_t *b = plat_read_file(plat_path(plat_base_dir(), "emushot.txt"), &len);
        if (b) {
            char tmp[16] = {0};
            memcpy(tmp, b, len < 15 ? (size_t)len : 15);
            shot_frame = atoi(tmp);
            free(b);
        }
    }
#endif
    InputState in;
    memset(&in, 0, sizeof in);
    int frame = 0;
    while (plat_running()) {
        input_poll(&in);
        if (in.pressed & IN_CROSS) page++;
        if ((in.pressed & IN_CIRCLE) && page > 0) page--;
        PspInput_Update(&pin, &in, &g_gw, NULL);
        gfx_begin_frame();
        G2D_clear();
        viewer_draw(&gd, page);
        /* legenda com o StringTexture (texto japones pela fonte do firmware) */
        {
            char cap[128];
            snprintf(cap, sizeof cap, "%s.pac  ページ %d  画像 %d", name, page + 1, (int)gd.imageCount);
            StringTexture_clear(&st);
            RectF r;
            if (StringTexture_drawString(&st, cap, 14, 255, 255, 255, 255, &r)) {
                StringTexture_flash(&st);
                int w = (int)(r.right - r.left), h = (int)(r.bottom - r.top);
                G2D_drawMode(G2D_DRAW_MODE_NORMAL_ADD);
                G2D_setColor(0, 0, 0, 180);
                G2D_drawFillRect(0, 300, 480, 20);
                G2D_setColorGl(255, 255, 255, 255);
                G2D_drawTextureRect(StringTexture_GetImage(&st), 6, 300, w, h, r.left / 512.f, r.top / 512.f,
                                    w / 512.f, h / 512.f);
                G2D_flash();
                G2D_setColorGl(255, 255, 255, 255);
            }
        }
        PspInput_DrawCursor(&pin, &g_gw);
        gfx_end_frame();
#ifdef __PSP__
        if (frame == shot_frame) plat_debug_screenshot();
#endif
        frame++;
#ifndef __PSP__
        if (frame >= max_frames) {
            if (shot) gfx_save_screenshot(shot);
            break;
        }
#endif
    }
    GameData_Dispose(&gd, &g_gw);
    StringTexture_Dispose(&st);
    pgf_free(font);
    gfx_shutdown();
    plat_shutdown();
    return 0;
}
