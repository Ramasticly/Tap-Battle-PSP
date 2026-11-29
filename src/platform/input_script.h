/* input_script.h - entrada roteirizada para testes automaticos (PC e PSP/PPSSPP).
 * Formato: "quadro:botoes_hex[@x,y],..." - a partir do quadro, os botoes ficam assim ate a proxima
 * entrada; "@x,y" poe o cursor em (x,y) nas coordenadas logicas do jogo (480x320) naquele quadro.
 * Ex.: "1300:4000@240,160,1310:0" = toque no centro da tela no quadro 1300.
 * Origem: TB_INPUT (PC) ou testinput.txt na pasta do jogo (PSP). Sem roteiro, nada muda. */
#ifndef INPUT_SCRIPT_H
#define INPUT_SCRIPT_H
#include "input.h"
#include <stdbool.h>

void input_script_set(const char *text);   /* copia o texto; NULL/"" desliga */
bool input_script_active(void);
/* Aplica as entradas do quadro 'frame' em s (buttons, warp). Devolve true se alguma casou. */
bool input_script_apply(InputState *s, int frame);

#endif
