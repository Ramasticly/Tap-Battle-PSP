/* test_input.c - Controller.java portado + toques sinteticos do PSP (psp_input.c).
 * Reproduz o laco do jogo: PspInput_Update -> Controller_SetKey -> KeyData_ClearBegin. */
#include "platform/plat.h"
#include "game/controller.h"
#include "game/psp_input.h"
#include "game/structs.h"
#include "platform/input_script.h"
#include <stdio.h>
#include <string.h>

static int fails;
#define CHECK(c) do { if (!(c)) { printf("FALHOU %s:%d: %s\n", __FILE__, __LINE__, #c); fails++; } } while (0)

static GlobalWork gw;
static Controller ctl;
static PspInput pin;
static InputState in;

static void frame(uint32_t buttons) {
    uint32_t old = in.buttons;
    in.buttons = buttons;
    in.pressed = buttons & ~old;
    in.released = old & ~buttons;
    PspInput_Update(&pin, &in, &gw, &ctl);
    Controller_SetKey(&ctl, &gw.keyData);
    KeyData_ClearBegin(&gw.keyData);     /* TCBManajer.processInput */
}

static void reset(void) {
    GlobalWork_New(&gw);
    Controller_New(&ctl);
    PspInput_Init(&pin);
    memset(&in, 0, sizeof in);
}

int main(void) {
    plat_init();

    /* --- botoes tipo 4 (como no TCBManajer linha 25902+) --- */
    reset();
    int stick = Controller_AddPad(&ctl, 90, 237, 230, 0, 1, 0);
    int b1 = Controller_AddPad(&ctl, 430, 268, 48, 0, 4, 16640);
    int b2 = Controller_AddPad(&ctl, 340, 268, 48, 0, 4, 1048576);
    /* tela com stick = luta: mapa pelo codigo do AddPad (A = X, Y = Triangulo) */
    frame(IN_CROSS);
    CHECK(pin.battle);
    CHECK(Controller_GetKey(&ctl, b1, 0) == 16640);      /* acabou de apertar */
    CHECK(Controller_GetKey(&ctl, b1, 2) == 16640);      /* segurando */
    CHECK(Controller_GetKey(&ctl, b2, 2) == 0);
    frame(IN_CROSS);
    CHECK(Controller_GetKey(&ctl, b1, 0) == 0);
    CHECK(Controller_GetKey(&ctl, b1, 2) == 16640);
    CHECK(Controller_GetKeepFrame(&ctl, b1) == 2);
    frame(0);
    CHECK(Controller_GetKey(&ctl, b1, 1) == 16640);      /* soltou */
    CHECK(Controller_GetKey(&ctl, b1, 2) == 0);
    frame(IN_TRIANGLE);
    CHECK(Controller_GetKey(&ctl, b2, 0) == 1048576);    /* Y = Triangulo */
    frame(0);
    {   /* luta completa (linha Java 25901+): B = O, X = Quadrado, botao de cima = R, retrato = L */
        int b3 = Controller_AddPad(&ctl, 380, 218, 48, 0, 4, 2097152);
        int b4 = Controller_AddPad(&ctl, 440, 188, 48, 0, 4, 4194304);
        int b5 = Controller_AddPad(&ctl, 440, 128, 48, 0, 4, 8388608);
        int b6 = Controller_AddPad(&ctl, 60, 40, 108, 0, 4, 553648128);
        frame(IN_SQUARE);   CHECK(Controller_GetKey(&ctl, b3, 0) == 2097152);   frame(0);
        frame(IN_CIRCLE);   CHECK(Controller_GetKey(&ctl, b4, 0) == 4194304);   frame(0);
        frame(IN_RTRIGGER); CHECK(Controller_GetKey(&ctl, b5, 0) == 8388608);   frame(0);
        frame(IN_LTRIGGER); CHECK(Controller_GetKey(&ctl, b6, 0) == 553648128); frame(0);
        /* fora da luta (sem stick): ordem de criacao, O primeiro, X fica com o cursor */
        reset();
        int m1 = Controller_AddPad(&ctl, -50, 20, 120, 320, 5, 16640);
        int m2 = Controller_AddPad(&ctl, 430, 20, 120, 320, 5, 16640);
        frame(IN_CIRCLE);   CHECK(!pin.battle); CHECK(Controller_GetKey(&ctl, m1, 2) == 16640); frame(0);
        frame(IN_SQUARE);   CHECK(Controller_GetKey(&ctl, m2, 2) == 16640); frame(0);
        reset();
        stick = Controller_AddPad(&ctl, 90, 237, 230, 0, 1, 0);
    }

    /* --- stick tipo 1: bits 1=cima 2=baixo 4=esquerda 8=direita --- */
    frame(IN_LEFT);
    CHECK(Controller_GetKey(&ctl, stick, 2) == 4);
    CHECK(Controller_GetKey(&ctl, stick, 0) == 4);
    frame(IN_RIGHT);
    CHECK(Controller_GetKey(&ctl, stick, 2) == 8);
    frame(IN_UP);
    CHECK(Controller_GetKey(&ctl, stick, 2) == 1);
    frame(IN_DOWN);
    CHECK(Controller_GetKey(&ctl, stick, 2) == 2);
    frame(IN_UP | IN_RIGHT);
    CHECK(Controller_GetKey(&ctl, stick, 2) == (1 | 8));
    frame(0);
    CHECK(Controller_GetKey(&ctl, stick, 2) == 0);

    /* --- gesto tipo 3 (area de batalha, TCBManajer linha 12485) --- */
    reset();
    int sw = Controller_AddPad(&ctl, 100, 0, 280, 320, 3, 0);
    int got = 0, speed = 0;
    frame(IN_RIGHT);
    for (int f = 0; f < 10; f++) {
        frame(f == 0 ? IN_RIGHT : 0);
        if (Controller_GetKey(&ctl, sw, 2)) { got = Controller_GetKey(&ctl, sw, 2); speed = Controller_GetSpeed(&ctl, sw); }
    }
    CHECK(got == 4);                 /* deslizar para a direita */
    CHECK(speed > 50);
    got = 0;
    frame(IN_UP);
    for (int f = 0; f < 10; f++) {
        frame(0);
        if (Controller_GetKey(&ctl, sw, 2)) got = Controller_GetKey(&ctl, sw, 2);
    }
    CHECK(got == 2);                 /* para cima: Y diminui -> direcao 1 -> bit 2 */

    /* --- toque no cursor: TapType 0 depois de 200 ms, na posicao do cursor --- */
    reset();
    in.lx = 127;                     /* empurra o cursor para a direita */
    for (int f = 0; f < 10; f++) frame(0);
    in.lx = 0;
    int cx = pin.cx;
    CHECK(cx > 240);
    frame(IN_CROSS);
    frame(0);
    plat_sleep_ms(220);
    frame(0);
    CHECK(Controller_GetTapType(&ctl) == 0);
    CHECK(Controller_GetTapX(&ctl) == cx && Controller_GetTapY(&ctl) == 160);

    /* --- START = tecla voltar --- */
    frame(IN_START);
    CHECK(gw.bBackKey);

    /* --- roteiro de entrada: "quadro:botoes[@x,y]" --- */
    reset();
    input_script_set("3:4000@123,45, 5:0,7:2000");
    InputState si = {0};
    CHECK(!input_script_apply(&si, 2) && si.buttons == 0 && !si.warp);
    CHECK(input_script_apply(&si, 3) && si.buttons == 0x4000 && si.warp && si.wx == 123 && si.wy == 45);
    si.warp = false;
    CHECK(!input_script_apply(&si, 4) && si.buttons == 0x4000);   /* mantem ate a proxima entrada */
    CHECK(input_script_apply(&si, 5) && si.buttons == 0 && !si.warp);
    CHECK(input_script_apply(&si, 7) && si.buttons == 0x2000);
    /* warp leva o toque do X ao ponto pedido */
    in.warp = true; in.wx = 123; in.wy = 45;
    frame(IN_CROSS);
    in.warp = false;
    CHECK(pin.cx == 123 && pin.cy == 45);
    CHECK(gw.keyData.X[0] == 123 && gw.keyData.Y[0] == 45);
    frame(0);
    input_script_set(NULL);
    CHECK(!input_script_active());

    printf(fails ? "%d falha(s)\n" : "OK: todos os testes de entrada passaram\n", fails);
    return fails ? 1 : 0;
}
