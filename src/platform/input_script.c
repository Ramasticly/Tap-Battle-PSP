/* input_script.c - ver input_script.h. */
#include "input_script.h"
#include <stdlib.h>
#include <string.h>

static char *g_text;

void input_script_set(const char *text) {
    free(g_text);
    g_text = (text && text[0]) ? strdup(text) : NULL;
}

bool input_script_active(void) { return g_text != NULL; }

bool input_script_apply(InputState *s, int frame) {
    bool hit = false;
    const char *p = g_text;
    while (p && *p) {
        while (*p == ' ' || *p == '\n' || *p == '\r' || *p == '\t') p++;
        if (!*p) break;
        char *e;
        long f = strtol(p, &e, 10);
        if (e == p || *e != ':') break;
        p = e + 1;
        uint32_t b = (uint32_t)strtoul(p, &e, 16);
        p = e;
        bool warp = false;
        long x = 0, y = 0;
        if (*p == '@') {
            x = strtol(p + 1, &e, 10);
            if (*e != ',') break;
            y = strtol(e + 1, &e, 10);
            p = e;
            warp = true;
        }
        if (f == frame) {
            s->buttons = b;
            if (warp) { s->warp = true; s->wx = (int16_t)x; s->wy = (int16_t)y; }
            hit = true;
        }
        while (*p == ',' || *p == ' ' || *p == '\n' || *p == '\r') p++;
    }
    return hit;
}
