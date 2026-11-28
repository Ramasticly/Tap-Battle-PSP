/* tcbm_iface.h - o que a casca do jogo (app.c) usa do TCBManajer.
 * Implementado hoje por tcbm_stub.c (cena de teste + visualizador de .pac); depois, pelo port do
 * TCBManajer.java. Run(gw) faz a logica E o desenho do quadro (chama Draw internamente). */
#ifndef TCBM_IFACE_H
#define TCBM_IFACE_H
#include <stdbool.h>
#include "structs.h"
#include "controller.h"

typedef struct TCBManajer TCBManajer;

TCBManajer *TCBManajer_New(void);
bool TCBManajer_Init(TCBManajer *tm, GlobalWork *gw);
void TCBManajer_Run(TCBManajer *tm, GlobalWork *gw);
void TCBManajer_Dispose(TCBManajer *tm, GlobalWork *gw);
void TCBManajer_suspendBGM(TCBManajer *tm);
void TCBManajer_resumeBGM(TCBManajer *tm, GlobalWork *gw);
/* Gamepad virtual do jogo (campo "controller"), para os toques sinteticos do PSP. */
Controller *TCBManajer_GetController(TCBManajer *tm);
/* Estado para o log de depuracao: o "md" da tarefa atual (tela em que o jogo esta). */
int TCBManajer_DebugState(TCBManajer *tm);

#endif
