/* input_host.c - PC: entrada roteirizada para testes automaticos.
 * TB_INPUT="frame:botoes,frame:botoes,..." (botoes em hexadecimal, bits de input.h).
 * Ex.: TB_INPUT="60:8,62:0" aperta START no quadro 60 e solta no 62. */
#ifndef __PSP__
#include "input.h"
#include <stdlib.h>
#include <string.h>

static const char *g_script;
static int g_frame;

void input_init(void) { g_script = getenv("TB_INPUT"); g_frame = 0; }

void input_poll(InputState *s) {
    uint32_t old = s->buttons;
    if (g_script) {
        const char *p = g_script;
        while (*p) {
            int f = (int)strtol(p, (char **)&p, 10);
            if (*p != ':') break;
            p++;
            uint32_t b = (uint32_t)strtoul(p, (char **)&p, 16);
            if (f == g_frame) s->buttons = b;
            if (*p == ',') p++;
        }
    }
    s->pressed = s->buttons & ~old;
    s->released = old & ~s->buttons;
    s->lx = s->ly = 0;
    g_frame++;
}
#endif
