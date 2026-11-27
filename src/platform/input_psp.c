/* input_psp.c - sceCtrl. */
#ifdef __PSP__
#include "input.h"
#include <pspctrl.h>

#define DEADZONE 32

void input_init(void) {
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);
}

void input_poll(InputState *s) {
    SceCtrlData pad;
    sceCtrlPeekBufferPositive(&pad, 1);
    uint32_t old = s->buttons;
    s->buttons = pad.Buttons & 0xFFFF;
    s->pressed = s->buttons & ~old;
    s->released = old & ~s->buttons;
    int x = (int)pad.Lx - 128, y = (int)pad.Ly - 128;
    s->lx = (x > -DEADZONE && x < DEADZONE) ? 0 : x;
    s->ly = (y > -DEADZONE && y < DEADZONE) ? 0 : y;
}
#endif
