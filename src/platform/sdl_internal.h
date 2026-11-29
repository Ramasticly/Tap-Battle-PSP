/* sdl_internal.h - estado compartilhado do backend SDL3 (PC jogavel). */
#ifndef SDL_INTERNAL_H
#define SDL_INTERNAL_H
#include <SDL3/SDL.h>

SDL_Window *sdl_window(void);
SDL_Renderer *sdl_renderer(void);
/* Teclas de atalho tratadas na fila de eventos (plat_sdl.c): F11 / Alt+Enter = tela cheia. */
void sdl_toggle_fullscreen(void);
/* Eventos de controle/mouse repassados pela fila central (plat_sdl.c) para input_sdl.c. */
void sdl_input_event(const SDL_Event *e);

#endif
