/* psp_input.c - controles do PSP -> toques sinteticos (ver psp_input.h). */
#include "psp_input.h"
#include "graphics2d.h"
#include <string.h>

#define AREA_W 480
#define AREA_H 320
#define CURSOR_SPEED 6.0f      /* pixels logicos por quadro com o analogico no maximo */
#define SWIPE_FRAMES 5
#define SWIPE_STEP 16          /* 5 x 16 = 80 px: passa do limite de 50 px do gesto (tipo 3) */

static const uint32_t k_face[PSPIN_BUTTONS] = { IN_CIRCLE, IN_SQUARE, IN_TRIANGLE, IN_LTRIGGER, IN_RTRIGGER, IN_CROSS };

/* Tela de luta (tem stick): cada botao virtual recebe o botao do PSP pelo codigo de tecla do AddPad
 * (TCBManajer, linha Java 25901+), na posicao dos rotulos da tela (A embaixo = X, B = O...). */
static const struct { int32_t code; uint32_t in; } k_battle[] = {
    { 16640, IN_CROSS },          /* A: ataque */
    { 4194304, IN_CIRCLE },       /* B */
    { 2097152, IN_SQUARE },       /* X */
    { 1048576, IN_TRIANGLE },     /* Y */
    { 8388608, IN_RTRIGGER },     /* botao de cima, a direita */
    { 553648128, IN_LTRIGGER },   /* retrato (IRA) */
};

/* Botao do PSP de um botao virtual: luta -> tabela por codigo (o que sobrar segue k_face sem
 * repetir); fora da luta -> ordem de criacao em k_face. */
static uint32_t pick_button(const ButtonObject *b, bool battle, uint32_t taken, int *next) {
    if (battle) {
        for (size_t i = 0; i < sizeof k_battle / sizeof k_battle[0]; i++)
            if (k_battle[i].code == b->KeyCode[0] && !(taken & k_battle[i].in)) return k_battle[i].in;
    }
    while (*next < PSPIN_BUTTONS) {
        uint32_t m = k_face[(*next)++];
        if (!battle && m == IN_CROSS) continue;     /* fora da luta o X e o toque do cursor */
        if (!(taken & m)) return m;
    }
    return 0;
}

void PspInput_Init(PspInput *p) {
    memset(p, 0, sizeof *p);
    p->fx = AREA_W / 2;
    p->fy = AREA_H / 2;
    p->cx = (int)p->fx;
    p->cy = (int)p->fy;
    p->cursor_visible = true;
}

/* Liga/atualiza/solta um toque sintetico. */
static void touch(KeyData *k, bool *down, bool want, int x, int y, int id) {
    if (want) {
        KeyData_Set(k, x, y, *down ? 0 : 1, id);
        *down = true;
    } else if (*down) {
        KeyData_Clear(k, id);
        *down = false;
    }
}

/* Centro de um botao virtual em coordenadas logicas. Tipos 1 e 4: Pos ja e o centro. */
static void button_center(const ButtonObject *b, int *x, int *y) {
    if (b->Type == 1 || b->Type == 4) { *x = b->Pos[0]; *y = b->Pos[1]; }
    else { *x = b->Pos[0] + b->Range[0] / 2; *y = b->Pos[1] + b->Range[1] / 2; }
}

static bool is_button_type(int t) { return t == 4 || t == 5 || t == 6 || t == 7; }

static int dir_x(uint32_t b) { return (b & IN_RIGHT ? 1 : 0) - (b & IN_LEFT ? 1 : 0); }
static int dir_y(uint32_t b) { return (b & IN_DOWN ? 1 : 0) - (b & IN_UP ? 1 : 0); }

void PspInput_Update(PspInput *p, const InputState *in, GlobalWork *gw, Controller *c) {
    KeyData *k = &gw->keyData;

    /* Cursor no analogico (roteiro de teste pode posiciona-lo direto) */
    if (in->warp) { p->fx = in->wx; p->fy = in->wy; }
    p->fx += in->lx / 128.0f * CURSOR_SPEED;
    p->fy += in->ly / 128.0f * CURSOR_SPEED;
    if (p->fx < 0) p->fx = 0;
    if (p->fx > AREA_W - 1) p->fx = AREA_W - 1;
    if (p->fy < 0) p->fy = 0;
    if (p->fy > AREA_H - 1) p->fy = AREA_H - 1;
    p->cx = (int)p->fx;
    p->cy = (int)p->fy;
    int n = c ? Controller_GetCount(c) : 0, slot = 0;
    bool battle = false;            /* tela de luta: tem stick virtual */
    for (int i = 0; i < n; i++) {
        int t = c->gamePad.buttonObj[i].Type;
        if (t == 1 || t == 2) battle = true;
    }
    p->battle = battle;
    /* toque do cursor: X fora da luta; na luta o X e o ataque A, entao o toque passa para SELECT */
    uint32_t tap = battle ? IN_SELECT : IN_CROSS;
    touch(k, &p->cursor_down, (in->buttons & (tap | IN_TAP)) != 0, p->cx, p->cy, PSPIN_ID_CURSOR);

    /* Botoes de face/ombro -> botoes virtuais */
    bool used[PSPIN_BUTTONS] = { false };
    uint32_t taken = 0;
    int next = 0;
    for (int i = 0; i < n && slot < PSPIN_BUTTONS; i++) {
        const ButtonObject *b = &c->gamePad.buttonObj[i];
        if (!is_button_type(b->Type)) continue;
        uint32_t m = pick_button(b, battle, taken, &next);
        if (!m) continue;
        taken |= m;
        int x, y;
        button_center(b, &x, &y);
        touch(k, &p->button_down[slot], (in->buttons & m) != 0, x, y, PSPIN_ID_BUTTON + slot);
        p->button_map[slot] = m;
        used[slot] = true;
        slot++;
    }
    for (int s = 0; s < PSPIN_BUTTONS; s++)   /* botao virtual sumiu: solta o toque */
        if (!used[s]) touch(k, &p->button_down[s], false, 0, 0, PSPIN_ID_BUTTON + s);

    /* Direcional: stick (tipo 1/2) ou gesto (tipo 3) */
    int dx = dir_x(in->buttons), dy = dir_y(in->buttons);
    const ButtonObject *stick = NULL, *swipe = NULL;
    for (int i = 0; i < n; i++) {
        const ButtonObject *b = &c->gamePad.buttonObj[i];
        if ((b->Type == 1 || b->Type == 2) && !stick) stick = b;
        if (b->Type == 3 && !swipe) swipe = b;
    }
    if (stick) {
        int x, y;
        if (stick->Type == 1) {
            /* tipo 1: angulo medido de (X-10, Y-10) ate Pos; precisa sair da zona morta (16) */
            int r = stick->Range[0] * 3 / 4;
            x = stick->Pos[0] + 10 + dx * r;
            y = stick->Pos[1] + 10 + dy * r;
            touch(k, &p->stick_down, dx || dy, x, y, PSPIN_ID_STICK);
        } else {
            /* tipo 2: o toque comeca no centro e "arrasta" na direcao (> 10 px) */
            button_center(stick, &x, &y);
            bool want = dx || dy;
            if (want && !p->stick_down) touch(k, &p->stick_down, true, x, y, PSPIN_ID_STICK);
            else touch(k, &p->stick_down, want, x + dx * 30, y + dy * 30, PSPIN_ID_STICK);
        }
    } else {
        touch(k, &p->stick_down, false, 0, 0, PSPIN_ID_STICK);
    }

    if (!stick && swipe) {
        if (p->swipe_frame == 0 && (in->pressed & (IN_UP | IN_DOWN | IN_LEFT | IN_RIGHT))) {
            int sdx = dir_x(in->pressed), sdy = dir_y(in->pressed);
            if (sdx && sdy) sdy = 0;     /* gesto e em uma direcao so */
            p->swipe_dx = sdx;
            p->swipe_dy = sdy;
            button_center(swipe, &p->swipe_x, &p->swipe_y);
            bool down = false;
            touch(k, &down, true, p->swipe_x, p->swipe_y, PSPIN_ID_SWIPE);
            p->swipe_frame = 1;
        } else if (p->swipe_frame > 0) {
            if (p->swipe_frame <= SWIPE_FRAMES) {
                bool down = true;
                touch(k, &down, true, p->swipe_x + p->swipe_dx * SWIPE_STEP * p->swipe_frame,
                      p->swipe_y + p->swipe_dy * SWIPE_STEP * p->swipe_frame, PSPIN_ID_SWIPE);
                p->swipe_frame++;
            } else {
                KeyData_Clear(k, PSPIN_ID_SWIPE);
                p->swipe_frame = 0;
            }
        }
    } else if (p->swipe_frame > 0) {
        KeyData_Clear(k, PSPIN_ID_SWIPE);
        p->swipe_frame = 0;
    }

    if (in->pressed & IN_START) gw->bBackKey = true;
}

void PspInput_DrawCursor(const PspInput *p, GlobalWork *gw) {
    if (!p->cursor_visible) return;
    G2D_drawMode(G2D_DRAW_MODE_NORMAL);
    G2D_clearMatrix();
    G2D_translate(gw->iScreenDrawOffsetX, -gw->iScreenDrawOffsetY, 0);
    int x = p->cx, y = p->cy;
    G2D_setColor(0, 0, 0, 200);
    G2D_drawFillRect(x - 8, y - 2, 17, 5);
    G2D_drawFillRect(x - 2, y - 8, 5, 17);
    G2D_setColor(p->cursor_down ? 255 : 255, p->cursor_down ? 220 : 255, p->cursor_down ? 0 : 255, 255);
    G2D_drawFillRect(x - 7, y - 1, 15, 3);
    G2D_drawFillRect(x - 1, y - 7, 3, 15);
    G2D_flash();
    G2D_clearMatrix();
}
