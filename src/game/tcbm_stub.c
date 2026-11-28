/* tcbm_stub.c - TCBManajer PROVISORIO, ate a traducao do TCBManajer.java (ultima etapa).
 *
 * Dois modos:
 *   - visualizador de .pac: se existir assets/viewer.txt (PC: TB_PAC=<nome>), mostra as imagens do
 *     pacote em grade; X/O trocam a pagina.
 *   - cena de teste (padrao): exercita a casca inteira como o jogo faria: gamepad virtual com o
 *     mesmo layout da batalha (TCBManajer linha 25901: stick tipo 1 + botoes tipo 4), toques,
 *     StringTexture, efeitos (se_00..se_03), voz (loadAudioTrack de se_00.wav) e trilha (bgm_00).
 * Run() faz logica + desenho, como o TCBManajer.Run original. */
#include "tcbm_iface.h"
#include "gamedata.h"
#include "graphics2d.h"
#include "soundeffect.h"
#include "stringtexture.h"
#include "utility.h"
#include "jrt.h"
#include "../platform/plat.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PADS 5

struct TCBManajer {
    Controller controller;
    int padID[PADS];
    bool viewer;
    char pac[64];
    GameData gd;
    int page;
    StringTexture st;
    int se[4];
    int voice;               /* indice do loadAudioTrack (1-based como no Java) ou -1 */
    int frame;
    int lastKey;             /* ultimo botao virtual apertado (para mostrar na tela) */
    int tapX, tapY, tapType, tapTimer;
    int stickKey;
    float volume;            /* ConfigData[3] / 100 */
};

TCBManajer *TCBManajer_New(void) { return (TCBManajer *)calloc(1, sizeof(TCBManajer)); }
Controller *TCBManajer_GetController(TCBManajer *tm) { return &tm->controller; }

static bool read_viewer_name(char *out, size_t n) {
#ifndef __PSP__
    const char *e = getenv("TB_PAC");
    if (e) { snprintf(out, n, "%s", e); return true; }
#endif
    int8_t *b = Utility_readDataRaw("viewer.txt");
    if (!b) return false;
    int k = 0;
    while (k < JLEN(b) && k < (int)n - 1 && b[k] > ' ') { out[k] = (char)b[k]; k++; }
    out[k] = 0;
    jarr_free(b);
    return k > 0;
}

bool TCBManajer_Init(TCBManajer *tm, GlobalWork *gw) {
    Controller_New(&tm->controller);
    StringTexture_New(&tm->st);
    tm->volume = 0.8f;
    tm->voice = -1;
    tm->tapType = -1;
    tm->viewer = read_viewer_name(tm->pac, sizeof tm->pac);
    if (tm->viewer) {
        GameData_New(&tm->gd);
        bool ok = GameData_InitFile(&tm->gd, gw, tm->pac, -1, 0);
        LOGI("stub", "visualizador: %s.pac %s, %d imagens", tm->pac, ok ? "ok" : "falhou", (int)tm->gd.imageCount);
        return true;
    }
    /* layout da batalha (TCBManajer.java 25901-25908) */
    tm->padID[0] = Controller_AddPad(&tm->controller, 90, 237, 230, 0, 1, 0);
    tm->padID[1] = Controller_AddPad(&tm->controller, 430, 268, 48, 0, 4, 16640);
    tm->padID[2] = Controller_AddPad(&tm->controller, 340, 268, 48, 0, 4, 1048576);
    tm->padID[3] = Controller_AddPad(&tm->controller, 380, 218, 48, 0, 4, 2097152);
    tm->padID[4] = Controller_AddPad(&tm->controller, 440, 188, 48, 0, 4, 4194304);
    char name[16];
    for (int i = 0; i < 4; i++) {           /* InitSE: "se_" + InttoString(2, i) */
        snprintf(name, sizeof name, "se_%s", Utility_InttoString(2, i));
        tm->se[i] = SoundEffect_load(name);
    }
    int8_t *v = Utility_readDataRaw("se_00.wav");
    if (v) { tm->voice = SoundEffect_loadAudioTrack(v); jarr_free(v); }
    SoundEffect_playBgm("bgm_00", tm->volume, true);
    LOGI("stub", "cena de teste: efeitos %d %d %d %d, voz %d", tm->se[0], tm->se[1], tm->se[2], tm->se[3], tm->voice);
    return true;
}

static void text_line(TCBManajer *tm, const char *s, int size, int r, int g, int b, int x, int y) {
    RectF rc;
    if (!StringTexture_drawString(&tm->st, s, size, r, g, b, 255, &rc)) return;
    int w = (int)(rc.right - rc.left), h = (int)(rc.bottom - rc.top);
    G2D_drawTextureRect(StringTexture_GetImage(&tm->st), x, y, w, h, rc.left / 512.f, rc.top / 512.f,
                        w / 512.f, h / 512.f);
}

static void begin_draw(GlobalWork *gw) {
    G2D_clear();
    G2D_clearMatrix();
    G2D_translate(gw->iScreenDrawOffsetX, -gw->iScreenDrawOffsetY, 0);
}

static void run_viewer(TCBManajer *tm, GlobalWork *gw) {
    begin_draw(gw);
    const int cw = 96, ch = 80, cols = 5, rows = 4;
    int mode = G2D_DRAW_MODE_NORMAL;
#ifndef __PSP__
    const char *dm = getenv("TB_DRAWMODE");
    if (dm) mode = atoi(dm);
    const char *pg = getenv("TB_PAGE");
    if (pg) tm->page = atoi(pg);
#endif
    G2D_drawMode(mode);
    for (int i = 0; i < cols * rows; i++) {
        int no = tm->page * cols * rows + i, x = (i % cols) * cw, y = (i / cols) * ch;
        G2D_setColor(40 + (i & 1) * 20, 40, 60, 255);
        G2D_drawFillRect(x + 1, y + 1, cw - 2, ch - 2);
        int id = GameData_getImage(&tm->gd, no);
        if (!id) continue;
        int w = GameData_getImageWidth(&tm->gd, no), h = GameData_getImageHeight(&tm->gd, no);
        float s = (float)(cw - 4) / w;
        if ((float)(ch - 4) / h < s) s = (float)(ch - 4) / h;
        if (s > 1) s = 1;
        G2D_drawTextureEx(id, x + 2, y + 2, 0, 0, w, h, 0.f, 0.f, 1.f, 1.f, 0, 0, s, s);
    }
    G2D_flash();
    char cap[128];
    snprintf(cap, sizeof cap, "%s.pac  ページ %d  画像 %d", tm->pac, tm->page + 1, (int)tm->gd.imageCount);
    StringTexture_clear(&tm->st);
    StringTexture_flash(&tm->st);
    G2D_drawMode(G2D_DRAW_MODE_NORMAL_ADD);
    G2D_setColor(0, 0, 0, 180);
    G2D_drawFillRect(0, 300, 480, 20);
    G2D_setColorGl(255, 255, 255, 255);
    RectF rc;
    if (StringTexture_drawString(&tm->st, cap, 14, 255, 255, 255, 255, &rc)) {
        StringTexture_flash(&tm->st);
        int w = (int)(rc.right - rc.left), h = (int)(rc.bottom - rc.top);
        G2D_drawTextureRect(StringTexture_GetImage(&tm->st), 6, 300, w, h, rc.left / 512.f, rc.top / 512.f,
                            w / 512.f, h / 512.f);
    }
    G2D_flash();
    G2D_clearMatrix();
}

/* Visualizador: cada toque (X no cursor) avanca a pagina; volta ao inicio depois da ultima. */
static void viewer_input(TCBManajer *tm, GlobalWork *gw) {
    Controller_SetKey(&tm->controller, &gw->keyData);
    if (Controller_GetTapType(&tm->controller) >= 0) tm->page++;
    if (tm->page * 20 >= tm->gd.imageCount && tm->page > 0) tm->page = 0;
    KeyData_ClearBegin(&gw->keyData);
}

void TCBManajer_Run(TCBManajer *tm, GlobalWork *gw) {
    tm->frame++;
    if (gw->bResume) { TCBManajer_resumeBGM(tm, gw); gw->bResume = false; }
    if (tm->viewer) { viewer_input(tm, gw); run_viewer(tm, gw); return; }

    /* processInput (TCBManajer.java): SetKey, toques, ClearBegin */
    Controller *c = &tm->controller;
    Controller_SetKey(c, &gw->keyData);
    if (Controller_GetTapType(c) >= 0) {
        tm->tapX = Controller_GetTapX(c); tm->tapY = Controller_GetTapY(c);
        tm->tapType = Controller_GetTapType(c); tm->tapTimer = 30;
    }
    KeyData_ClearBegin(&gw->keyData);
    for (int i = 1; i < PADS; i++) {
        if (Controller_GetKey(c, tm->padID[i], 0)) {
            tm->lastKey = Controller_GetKey(c, tm->padID[i], 0);
            if (i == 4 && tm->voice > 0) SoundEffect_playAudio(tm->voice - 1, tm->volume);
            else if (tm->se[i - 1] >= 0) SoundEffect_playSE(tm->se[i - 1], tm->volume * 0.6f);
        }
    }
    tm->stickKey = Controller_GetKey(c, tm->padID[0], 2);
    if (gw->bBackKey) { gw->bBackKey = false; tm->lastKey = -1; }

    /* Draw */
    begin_draw(gw);
    G2D_drawMode(G2D_DRAW_MODE_NORMAL);
    G2D_setColor(20, 30, 70, 255);
    G2D_drawFillRect(0, 0, 480, 320);
    /* stick */
    const ButtonObject *s = &c->gamePad.buttonObj[tm->padID[0]];
    G2D_setColor(80, 80, 120, 255);
    G2D_drawFillRect(s->Pos[0] - s->Range[0], s->Pos[1] - s->Range[0], s->Range[0] * 2, s->Range[0] * 2);
    int dx = (tm->stickKey & 8 ? 1 : 0) - (tm->stickKey & 4 ? 1 : 0);
    int dy = (tm->stickKey & 2 ? 1 : 0) - (tm->stickKey & 1 ? 1 : 0);
    G2D_setColor(250, 200, 40, 255);
    G2D_drawFillRect(s->Pos[0] - 12 + dx * 50, s->Pos[1] - 12 + dy * 50, 24, 24);
    /* botoes */
    for (int i = 1; i < PADS; i++) {
        const ButtonObject *b = &c->gamePad.buttonObj[tm->padID[i]];
        bool on = Controller_GetKey(c, tm->padID[i], 2) != 0;
        G2D_setColor(on ? 255 : 120, on ? 120 : 120, on ? 60 : 160, 255);
        G2D_drawFillRect(b->Pos[0] - b->Range[0], b->Pos[1] - b->Range[0], b->Range[0] * 2, b->Range[0] * 2);
    }
    if (tm->tapTimer > 0) {
        tm->tapTimer--;
        G2D_setColor(255, 255, 255, 120 + tm->tapTimer * 4);
        G2D_drawFillRect(tm->tapX - 10, tm->tapY - 10, 20, 20);
    }
    G2D_flash();
    /* textos (DrawText -> StringTexture, como no jogo) */
    StringTexture_clear(&tm->st);
    StringTexture_flash(&tm->st);
    G2D_drawMode(G2D_DRAW_MODE_NORMAL_ADD);
    G2D_setColorGl(255, 255, 255, 255);
    char line[128];
    text_line(tm, "タップバトル PSP - テストモード", 18, 255, 255, 255, 12, 10);
    snprintf(line, sizeof line, "ボタン: %d   スティック: %d", tm->lastKey, tm->stickKey);
    text_line(tm, line, 14, 255, 230, 120, 12, 40);
    snprintf(line, sizeof line, "タップ: (%d, %d) 種類 %d", tm->tapX, tm->tapY, tm->tapType);
    text_line(tm, line, 14, 160, 220, 255, 12, 62);
    text_line(tm, "X=タップ  O/□/△=効果音  L=ボイス  START=戻る", 12, 200, 200, 200, 12, 84);
    StringTexture_flash(&tm->st);
    G2D_flash();
    G2D_clearMatrix();
    G2D_setColorGl(255, 255, 255, 255);
}

void TCBManajer_Dispose(TCBManajer *tm, GlobalWork *gw) {
    if (tm->viewer) GameData_Dispose(&tm->gd, gw);
    StringTexture_Dispose(&tm->st);
    SoundEffect_stopBgm();
}

void TCBManajer_suspendBGM(TCBManajer *tm) { (void)tm; SoundEffect_stopBgm(); }
void TCBManajer_resumeBGM(TCBManajer *tm, GlobalWork *gw) {
    (void)gw;
    if (!tm->viewer) SoundEffect_playBgm("bgm_00", tm->volume, true);
}

int TCBManajer_DebugState(TCBManajer *tm) { return tm->viewer ? -2 : -3; }
