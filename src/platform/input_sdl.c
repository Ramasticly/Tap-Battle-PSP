/* input_sdl.c - PC jogavel: teclado, controle (SDL gamepad) e mouse -> InputState (bits do PSP).
 *
 *   Teclado:  setas = direcional | Z = X | X = O | A = Quadrado | S = Triangulo | Q = L | W = R
 *             Enter ou Esc = START (voltar) | Backspace = SELECT
 *   Controle: botoes na mesma posicao do PSP (baixo = X, direita = O, esquerda = Quadrado,
 *             cima = Triangulo), ombros = L/R, Start, direcional; analogico esquerdo = cursor
 *   Mouse:    move o cursor do jogo; botao esquerdo = toque (IN_TAP: vale tambem na luta)
 * TB_INPUT (roteiro de teste, input_script.h) tambem funciona aqui. */
#ifdef TB_SDL
#include "input.h"
#include "input_script.h"
#include "sdl_internal.h"
#include "gfx.h"
#include <stdlib.h>

#define DEADZONE 8000

static SDL_Gamepad *g_pad;
static bool g_mouse_moved, g_mouse_down;
static float g_mx, g_my;     /* coordenadas logicas 480x272 */
static int g_frame;

void input_init(void) {
    input_script_set(getenv("TB_INPUT"));
    g_frame = 0;
}

void sdl_input_event(const SDL_Event *ev) {
    SDL_Event e = *ev;
    switch (e.type) {
    case SDL_EVENT_GAMEPAD_ADDED:
        if (!g_pad) g_pad = SDL_OpenGamepad(e.gdevice.which);
        break;
    case SDL_EVENT_GAMEPAD_REMOVED:
        if (g_pad && SDL_GetGamepadID(g_pad) == e.gdevice.which) { SDL_CloseGamepad(g_pad); g_pad = NULL; }
        break;
    case SDL_EVENT_MOUSE_MOTION:
        if (sdl_renderer()) SDL_ConvertEventToRenderCoordinates(sdl_renderer(), &e);
        g_mx = e.motion.x; g_my = e.motion.y;
        g_mouse_moved = true;
        break;
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
    case SDL_EVENT_MOUSE_BUTTON_UP:
        if (e.button.button == SDL_BUTTON_LEFT) {
            if (sdl_renderer()) SDL_ConvertEventToRenderCoordinates(sdl_renderer(), &e);
            g_mx = e.button.x; g_my = e.button.y;
            g_mouse_moved = true;
            g_mouse_down = e.type == SDL_EVENT_MOUSE_BUTTON_DOWN;
        }
        break;
    default: break;
    }
}

void input_poll(InputState *s) {
    uint32_t old = s->buttons;
    uint32_t b = 0;
    const bool *k = SDL_GetKeyboardState(NULL);
    if (k[SDL_SCANCODE_UP]) b |= IN_UP;
    if (k[SDL_SCANCODE_DOWN]) b |= IN_DOWN;
    if (k[SDL_SCANCODE_LEFT]) b |= IN_LEFT;
    if (k[SDL_SCANCODE_RIGHT]) b |= IN_RIGHT;
    if (k[SDL_SCANCODE_Z]) b |= IN_CROSS;
    if (k[SDL_SCANCODE_X]) b |= IN_CIRCLE;
    if (k[SDL_SCANCODE_A]) b |= IN_SQUARE;
    if (k[SDL_SCANCODE_S]) b |= IN_TRIANGLE;
    if (k[SDL_SCANCODE_Q]) b |= IN_LTRIGGER;
    if (k[SDL_SCANCODE_W]) b |= IN_RTRIGGER;
    if (k[SDL_SCANCODE_ESCAPE] || (k[SDL_SCANCODE_RETURN] && !(SDL_GetModState() & SDL_KMOD_ALT))) b |= IN_START;
    if (k[SDL_SCANCODE_BACKSPACE]) b |= IN_SELECT;
    s->lx = s->ly = 0;
    if (g_pad) {
        static const struct { SDL_GamepadButton g; uint32_t in; } map[] = {
            { SDL_GAMEPAD_BUTTON_SOUTH, IN_CROSS }, { SDL_GAMEPAD_BUTTON_EAST, IN_CIRCLE },
            { SDL_GAMEPAD_BUTTON_WEST, IN_SQUARE }, { SDL_GAMEPAD_BUTTON_NORTH, IN_TRIANGLE },
            { SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, IN_LTRIGGER }, { SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER, IN_RTRIGGER },
            { SDL_GAMEPAD_BUTTON_START, IN_START }, { SDL_GAMEPAD_BUTTON_BACK, IN_SELECT },
            { SDL_GAMEPAD_BUTTON_DPAD_UP, IN_UP }, { SDL_GAMEPAD_BUTTON_DPAD_DOWN, IN_DOWN },
            { SDL_GAMEPAD_BUTTON_DPAD_LEFT, IN_LEFT }, { SDL_GAMEPAD_BUTTON_DPAD_RIGHT, IN_RIGHT },
        };
        for (size_t i = 0; i < sizeof map / sizeof map[0]; i++)
            if (SDL_GetGamepadButton(g_pad, map[i].g)) b |= map[i].in;
        int ax = SDL_GetGamepadAxis(g_pad, SDL_GAMEPAD_AXIS_LEFTX), ay = SDL_GetGamepadAxis(g_pad, SDL_GAMEPAD_AXIS_LEFTY);
        if (ax > -DEADZONE && ax < DEADZONE) ax = 0;
        if (ay > -DEADZONE && ay < DEADZONE) ay = 0;
        s->lx = ax / 256;
        s->ly = ay / 256;
    }
    if (g_mouse_down) b |= IN_TAP;
    s->buttons = b;
    s->warp = false;
    if (g_mouse_moved) {
        /* tela logica 480x272 -> area do jogo 480x320 (a mesma conversao do cursor do PSP) */
        float gx = 240.f + (g_mx - 240.f) * 564.f / 480.f, gy = g_my * 320.f / 272.f;
        if (gx < 0) gx = 0;
        if (gx > 479) gx = 479;
        if (gy < 0) gy = 0;
        if (gy > 319) gy = 319;
        s->warp = true;
        s->wx = (int16_t)gx;
        s->wy = (int16_t)gy;
        g_mouse_moved = false;
    }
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
}
#endif
