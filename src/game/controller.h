/* controller.h - port de Controller.java (gamepad virtual sobre os toques do KeyData).
 *
 * Tipos de botao (Type), definidos pelo jogo em AddPad:
 *   1 = stick com 4 direcoes (circulo de raio Range[0] em volta de Pos, Range = tamanho/2)
 *   2 = stick "arrastavel" (retangulo; direcao relativa ao ponto onde o toque comecou)
 *   3 = gesto de deslizar (retangulo; direcao do deslize em Key[2], forca em Speed)
 *   4 = botao circular (Range = tamanho/2)
 *   5 = area retangular que acompanha o toque (PosNow relativo a Pos)
 *   6 = area de "segurar": ao soltar, KeyCode[0..4] conforme o tempo pressionado
 *   7 = toque duplo no mesmo ponto
 * No PSP os botoes fisicos geram toques sinteticos dentro desses retangulos (ver psp_input.c),
 * assim a logica original fica intacta. */
#ifndef CONTROLLER_H
#define CONTROLLER_H
#include <stdint.h>
#include <stdbool.h>
#include "keydata.h"

#define CONTROLLER_BUTTONS 10

typedef struct ButtonObject {
    int32_t Angle, Counter, GestureDirection;
    int32_t Key[3], KeyCode[6], OldKey[3];
    int32_t Pos[2], PosNow[2], PosRange[2];
    int32_t Pross;
    int32_t Range[2];
    int32_t SkipKey, Speed, Status;
    float StickRange;
    int32_t Type;
    int32_t Work[2];
    int32_t iKeepFrame, iTouchCount;
} ButtonObject;

typedef struct GamePad {
    int32_t buttonCount;
    ButtonObject buttonObj[CONTROLLER_BUTTONS];
} GamePad;

typedef struct Controller {
    int32_t OldID, TapNG, TapPullX, TapPullXBuf, TapPullY, TapPullYBuf, TapSingleX, TapSingleY;
    int64_t TapStartTime, TapTime;
    int32_t TapType, TapX, TapY;
    GamePad gamePad;
} Controller;

void ButtonObject_clear(ButtonObject *b);

void Controller_New(Controller *c);
int32_t Controller_AddPad(Controller *c, int x, int y, int w, int h, int type, int keyCode);
void Controller_ClearKey(Controller *c);
int32_t Controller_GetCenterX(Controller *c, int i);
int32_t Controller_GetCenterY(Controller *c, int i);
int32_t Controller_GetCount(Controller *c);
int32_t Controller_GetKeepFrame(Controller *c, int i);
int32_t Controller_GetKey(Controller *c, int i, int k);
int32_t Controller_GetRange(Controller *c, int i, int k);
int32_t Controller_GetSpeed(Controller *c, int i);
int32_t Controller_GetStatus(Controller *c, int i, int mask);
int32_t Controller_GetStickAngles(Controller *c, int i);
float Controller_GetStickRange(Controller *c, int i);
int32_t Controller_GetTapPullX(Controller *c);
int32_t Controller_GetTapPullY(Controller *c);
int32_t Controller_GetTapType(Controller *c);
int32_t Controller_GetTapX(Controller *c);
int32_t Controller_GetTapY(Controller *c);
int32_t Controller_GetX(Controller *c, int i);
int32_t Controller_GetY(Controller *c, int i);
void Controller_Init(Controller *c);
void Controller_KeyLock(Controller *c, int i, bool lock);
void Controller_SetKey(Controller *c, KeyData *k);
void Controller_SetKeyCode(Controller *c, int i, int k, int code);
void Controller_SetPad(Controller *c, int i, int x, int y, int w, int h);
void Controller_SetPad_Pos(Controller *c, int i, int x, int y);
void Controller_SetSkipKey(Controller *c, int i, int skip);

#endif
