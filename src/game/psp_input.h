/* psp_input.h - transforma os controles do PSP em toques sinteticos no KeyData, para que o
 * Controller.java portado (gamepad virtual) e a deteccao de toques do jogo funcionem sem mudancas.
 *
 * Mapeamento (provisorio, ajustar jogando):
 *   Analogico ............ move o cursor (desenhado na tela)
 *   X .................... toque no cursor (segurar = arrastar)
 *   O, Quadrado, Triangulo, L, R ... "apertam" os botoes virtuais tipo 4/5/6/7 do jogo, na ordem
 *                          em que o jogo os criou (AddPad). O toque cai no centro do botao.
 *   Na LUTA (tela com stick virtual) o mapa segue os rotulos da tela, pelo codigo de cada AddPad:
 *     X = A (ataque) | O = B | Quadrado = X | Triangulo = Y | R = botao de cima | L = retrato (IRA)
 *     e o toque do cursor passa para SELECT.
 *   Direcional ........... stick virtual (tipo 1 ou 2) se existir; senao, gesto de deslizar na area
 *                          de gesto (tipo 3), na direcao apertada
 *   START ................ tecla "voltar" do Android (gw.bBackKey)
 * Coordenadas: as mesmas do jogo (area logica 480x320, igual ao KeyData no Android). */
#ifndef PSP_INPUT_H
#define PSP_INPUT_H
#include "structs.h"
#include "controller.h"
#include "../platform/input.h"

/* Ids de ponteiro reservados para os toques sinteticos. */
#define PSPIN_ID_CURSOR 0
#define PSPIN_ID_BUTTON 1      /* 1..6: botoes de face/ombro */
#define PSPIN_BUTTONS 6
#define PSPIN_ID_STICK  8
#define PSPIN_ID_SWIPE  9

typedef struct PspInput {
    int cx, cy;                /* cursor em coordenadas logicas (fixo 8.8 nao precisa: inteiro) */
    float fx, fy;              /* posicao fracionaria do cursor */
    bool cursor_down;
    bool button_down[PSPIN_BUTTONS];
    uint32_t button_map[PSPIN_BUTTONS];   /* botao do PSP de cada toque (log/testes) */
    bool battle;                          /* modo luta ativo no ultimo quadro */
    bool stick_down;
    int swipe_frame;           /* 0 = sem gesto; >0 = quadro do gesto em andamento */
    int swipe_dx, swipe_dy;
    int swipe_x, swipe_y;
    bool cursor_visible;
} PspInput;

void PspInput_Init(PspInput *p);
/* Chamar uma vez por quadro, antes do TCBManajer.Run. */
void PspInput_Update(PspInput *p, const InputState *in, GlobalWork *gw, Controller *c);
/* Desenha o cursor (chamar depois do desenho do jogo). */
void PspInput_DrawCursor(const PspInput *p, GlobalWork *gw);

#endif
