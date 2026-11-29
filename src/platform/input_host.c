/* input_host.c - PC: entrada roteirizada para testes automaticos.
 * TB_INPUT="quadro:botoes[@x,y],..." (formato em input_script.h).
 * Ex.: TB_INPUT="60:8,62:0" aperta START no quadro 60 e solta no 62. */
#ifndef __PSP__
#include "input.h"
#include "input_script.h"
#include <stdlib.h>
#include <string.h>

static int g_frame;

void input_init(void) { input_script_set(getenv("TB_INPUT")); g_frame = 0; }

void input_poll(InputState *s) {
    uint32_t old = s->buttons;
    s->warp = false;
    input_script_apply(s, g_frame);
    s->pressed = s->buttons & ~old;
    s->released = old & ~s->buttons;
    s->lx = s->ly = 0;
    g_frame++;
}
#endif
