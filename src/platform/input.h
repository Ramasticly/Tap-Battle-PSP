/* input.h - leitura bruta dos controles. O mapeamento para o jogo (toques / gamepad virtual
 * do Controller.java) fica em src/game/psp_input.c. */
#ifndef INPUT_H
#define INPUT_H
#include <stdint.h>
#include <stdbool.h>

/* Mesmos bits do PSP (pspctrl.h) para facilitar. */
#define IN_SELECT   0x000001
#define IN_START    0x000008
#define IN_UP       0x000010
#define IN_RIGHT    0x000020
#define IN_DOWN     0x000040
#define IN_LEFT     0x000080
#define IN_LTRIGGER 0x000100
#define IN_RTRIGGER 0x000200
#define IN_TRIANGLE 0x001000
#define IN_CIRCLE   0x002000
#define IN_CROSS    0x004000
#define IN_SQUARE   0x008000
/* Fora do PSP: toque do cursor em qualquer tela (clique do mouse no PC). No PSP o toque e X fora da
 * luta e SELECT na luta (psp_input.c). */
#define IN_TAP      0x100000

typedef struct InputState {
    uint32_t buttons;     /* pressionados agora */
    uint32_t pressed;     /* apertados neste quadro */
    uint32_t released;    /* soltos neste quadro */
    int lx, ly;           /* analogico, -128..127 (0 = centro, com zona morta aplicada) */
    bool warp;            /* so testes (input_script): por o cursor em (wx, wy) neste quadro */
    int16_t wx, wy;
} InputState;

void input_init(void);
void input_poll(InputState *s);

#endif
