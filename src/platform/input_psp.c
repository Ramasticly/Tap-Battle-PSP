/* input_psp.c - sceCtrl. */
#ifdef __PSP__
#include "input.h"
#include "input_script.h"
#include "plat.h"
#include <stdlib.h>
#include <string.h>
#include <pspctrl.h>

#define DEADZONE 32

static int g_frame;

void input_init(void) {
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);
    /* testes no PPSSPP: roteiro de entrada em testinput.txt (formato em input_script.h) */
    int32_t n = 0;
    uint8_t *t = plat_read_file(plat_path(plat_base_dir(), "testinput.txt"), &n);
    if (t) {
        char *z = (char *)malloc((size_t)n + 1);
        if (z) { memcpy(z, t, (size_t)n); z[n] = 0; input_script_set(z); free(z); }
        free(t);
        plat_log("input", "roteiro de entrada testinput.txt carregado");
    }
}

void input_poll(InputState *s) {
    SceCtrlData pad;
    sceCtrlPeekBufferPositive(&pad, 1);
    uint32_t old = s->buttons;
    s->buttons = pad.Buttons & 0xFFFF;
    s->warp = false;
    if (input_script_active()) {
        static uint32_t scripted;
        InputState t = { .buttons = scripted };
        input_script_apply(&t, g_frame);
        scripted = t.buttons;
        s->buttons |= scripted;
        if (t.warp) { s->warp = true; s->wx = t.wx; s->wy = t.wy; }
    }
    g_frame++;
    s->pressed = s->buttons & ~old;
    s->released = old & ~s->buttons;
    int x = (int)pad.Lx - 128, y = (int)pad.Ly - 128;
    s->lx = (x > -DEADZONE && x < DEADZONE) ? 0 : x;
    s->ly = (y > -DEADZONE && y < DEADZONE) ? 0 : y;
}
#endif
