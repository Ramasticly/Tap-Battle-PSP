/* controller.c - port de Controller.java. Traducao fiel: as condicoes, a ordem dos testes e os
 * pontos de saida dos lacos seguem o codigo decompilado (inclusive variaveis reaproveitadas). */
#include "controller.h"
#include "../platform/plat.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

void ButtonObject_clear(ButtonObject *b) {
    b->Status = 0;
    b->GestureDirection = 0;
    b->Counter = 0;
    for (int i = 0; i < 2; i++) { b->Pos[i] = 0; b->PosNow[i] = 0; b->PosRange[i] = 0; b->Range[i] = 0; b->Work[i] = 0; }
    b->Type = 0;
    for (int i = 0; i < 3; i++) { b->Key[i] = 0; b->OldKey[i] = 0; }
    b->Angle = 0;
    b->StickRange = 0.0f;
    for (int i = 0; i < 6; i++) b->KeyCode[i] = 0;
    b->SkipKey = 0;
    b->iKeepFrame = 0;
    b->iTouchCount = 0;
    b->Pross = 0;
    b->Speed = 0;
}

void Controller_New(Controller *c) {
    memset(c, 0, sizeof *c);
    c->TapType = -1;
    for (int i = 0; i < CONTROLLER_BUTTONS; i++) ButtonObject_clear(&c->gamePad.buttonObj[i]);
    c->gamePad.buttonCount = 0;
}

#define BTN(i) (&c->gamePad.buttonObj[(i)])

int32_t Controller_AddPad(Controller *c, int x, int y, int w, int h, int type, int keyCode) {
    int32_t i = c->gamePad.buttonCount;
    if (i >= CONTROLLER_BUTTONS) {   /* Java: ArrayIndexOutOfBounds */
        LOGI("Controller", "AddPad: mais de %d botoes", CONTROLLER_BUTTONS);
        return i;
    }
    ButtonObject *b = BTN(i);
    b->SkipKey = 0;
    b->iKeepFrame = 0;
    b->Pos[0] = x;
    b->Pos[1] = y;
    if (type != 7 && type != 5 && type != 2 && type != 3 && type != 6) {
        b->Range[0] = w >> 1;
        b->Range[1] = h >> 1;
    } else {
        b->Range[0] = w;
        b->Range[1] = h;
        b->PosNow[0] = -100;
        b->PosNow[1] = -100;
    }
    b->Type = type;
    b->KeyCode[0] = keyCode;
    b->Pross = 0;
    b->Status = 0;
    b->Key[0] = b->Key[1] = b->Key[2] = 0;
    c->gamePad.buttonCount++;
    return i;
}

void Controller_ClearKey(Controller *c) {
    for (int i = 0; i < c->gamePad.buttonCount; i++) ButtonObject_clear(BTN(i));
}

int32_t Controller_GetCenterX(Controller *c, int i) {
    ButtonObject *b = BTN(i);
    if (b->Type != 5 && b->Type != 7 && b->Type != 6) return b->Type == 2 ? b->PosRange[0] : b->Pos[0];
    return b->PosNow[0];
}

int32_t Controller_GetCenterY(Controller *c, int i) {
    ButtonObject *b = BTN(i);
    if (b->Type != 5 && b->Type != 7 && b->Type != 6) return b->Type == 2 ? b->PosRange[1] : b->Pos[1];
    return b->PosNow[1];
}

int32_t Controller_GetCount(Controller *c) { return c->gamePad.buttonCount; }
int32_t Controller_GetKeepFrame(Controller *c, int i) { return BTN(i)->iKeepFrame; }
int32_t Controller_GetKey(Controller *c, int i, int k) { return i < 0 ? 0 : BTN(i)->Key[k]; }
int32_t Controller_GetRange(Controller *c, int i, int k) { return BTN(i)->Range[k]; }
int32_t Controller_GetSpeed(Controller *c, int i) { return abs(BTN(i)->Speed); }
int32_t Controller_GetStatus(Controller *c, int i, int mask) { return BTN(i)->Status & mask; }
int32_t Controller_GetStickAngles(Controller *c, int i) { return BTN(i)->Angle; }
float Controller_GetStickRange(Controller *c, int i) { return BTN(i)->StickRange; }
int32_t Controller_GetTapPullX(Controller *c) { return c->TapPullX; }
int32_t Controller_GetTapPullY(Controller *c) { return c->TapPullY; }
int32_t Controller_GetTapType(Controller *c) { return c->TapType; }
int32_t Controller_GetTapX(Controller *c) { return c->TapX; }
int32_t Controller_GetTapY(Controller *c) { return c->TapY; }
int32_t Controller_GetX(Controller *c, int i) { return BTN(i)->Type == 2 ? BTN(i)->PosNow[0] : BTN(i)->Pos[0]; }
int32_t Controller_GetY(Controller *c, int i) { return BTN(i)->Type == 2 ? BTN(i)->PosNow[1] : BTN(i)->Pos[1]; }
void Controller_Init(Controller *c) { c->gamePad.buttonCount = 0; }

void Controller_KeyLock(Controller *c, int i, bool lock) {
    if (lock) BTN(i)->Status |= 2;
    else BTN(i)->Status &= -3;
}

/* (int)(Math.atan2(dy, dx) * 180 / PI) + 90, normalizado para 0..359 como no Java. */
static int32_t angle_of(double dx, double dy) {
    int32_t a = (int32_t)(atan2(dy, dx) * 180.0 / 3.141592653589793) + 90;
    return a < 0 ? a + 360 : a;
}

/* Bits de direcao a partir do angulo (iguais nos tipos 1 e 2). */
static int32_t dir_bits(int32_t a) {
    int32_t k = 0;
    if (a > 20 && a < 160) k |= 8;
    if (a > 110 && a < 260) k |= 2;
    if (a > 200 && a < 340) k |= 4;
    if (a > 300 || a < 60) k |= 1;
    return k;
}

static bool in_rect(const ButtonObject *b, int32_t x, int32_t y) {
    return b->Pos[0] < x && b->Pos[0] + b->Range[0] > x && b->Pos[1] < y && b->Pos[1] + b->Range[1] > y;
}

static void tap_detect(Controller *c, KeyData *k) {
    c->TapType = -1;
    c->TapX = 0;
    c->TapY = 0;
    if (c->TapSingleX != 0 && c->TapSingleY != 0) {
        int32_t idx = KeyData_GetIndex(k, c->OldID);
        if (idx >= 0) {
            if (k->X[idx] != 0 && k->Y[idx] != 0) {
                int32_t dx = abs(c->TapSingleX - k->X[idx]), dy = abs(c->TapSingleY - k->Y[idx]);
                if (dx > 20 || dy > 20) { c->TapNG = 1; c->TapPullX = 0; c->TapPullY = 0; }
            }
            c->TapPullXBuf = k->X[idx];
            c->TapPullYBuf = k->Y[idx];
        }
        if (idx < 0 && c->OldID >= 0) {
            c->OldID = -1;
            if (c->TapNG == 0) { c->TapPullX = c->TapPullXBuf; c->TapPullY = c->TapPullYBuf; }
        }
        if (plat_millis() - c->TapStartTime > 200) {
            c->OldID = -1;
            c->TapType = -1;
            if (c->TapNG == 0) { c->TapX = c->TapSingleX; c->TapY = c->TapSingleY; c->TapType = 0; }
            c->TapSingleX = 0;
            c->TapSingleY = 0;
        } else {
            for (int32_t i = 0; i < 10; i++) {
                int32_t id = k->ID[i];
                if (!KeyData_isBeginTouch(k, id)) continue;
                int32_t j = KeyData_GetIndex(k, id);
                if (j < 0) continue;
                c->OldID = -1;
                int32_t dx = abs(c->TapSingleX - k->X[j]), dy = abs(c->TapSingleY - k->Y[j]);
                if (dx < 35 && dy < 35) {
                    c->TapX = k->X[j]; c->TapY = k->Y[j]; c->TapType = 1;
                } else {
                    if (c->TapNG == 0) { c->TapX = c->TapSingleX; c->TapY = c->TapSingleY; }
                    c->TapType = 0;
                }
                c->TapSingleX = 0;
                c->TapSingleY = 0;
                break;
            }
        }
    } else {
        c->TapTime = 0;
        c->TapSingleX = 0;
        c->TapSingleY = 0;
        c->TapPullX = 0;
        c->TapPullY = 0;
        for (int32_t i = 0; i < 10; i++) {
            int32_t id = k->ID[i];
            if (!KeyData_isBeginTouch(k, id)) continue;
            int32_t j = KeyData_GetIndex(k, id);
            if (j < 0) continue;
            c->TapStartTime = plat_millis();
            c->OldID = id;
            c->TapNG = 0;
            c->TapSingleX = k->X[j];
            c->TapSingleY = k->Y[j];
            break;
        }
    }
}

/* Tipo 1: stick de 4 direcoes. */
static void type1(ButtonObject *b, KeyData *k, int32_t oldKey2) {
    bool hit = false;
    for (int32_t i = 0; i < 10; i++) {
        if (k->ID[i] < 0) continue;
        double dx = (double)(k->X[i] - 10) - (double)b->Pos[0];
        double dy = (double)(k->Y[i] - 10) - (double)b->Pos[1];
        int32_t ax = abs((int32_t)dx), ay = abs((int32_t)dy);
        if (b->Range[0] > ax && b->Range[0] > ay && (ax > 16 || ay > 16)) {
            int32_t a = angle_of(dx, dy);
            b->Angle = a;
            b->Key[2] |= dir_bits(a);
            hit = true;
            b->iKeepFrame++;
            b->Key[0] = 0;
            if ((b->Status & 1) == 0) { b->Status |= 1; b->Key[0] = b->Key[2]; }
            break;
        }
    }
    if (!hit) {
        b->iKeepFrame = 0;
        if (b->Status & 1) { b->Status &= -2; b->Key[1] = oldKey2; }
    }
}

/* Tipo 2: stick arrastavel. PosNow e redefinido para cada toque ativo testado (como no Java). */
static void type2(ButtonObject *b, KeyData *k, int32_t oldKey2) {
    bool hit = false;
    for (int32_t i = 0; i < 10; i++) {
        if (k->ID[i] < 0) continue;
        b->PosNow[0] = -100;
        b->PosNow[1] = -100;
        if (!in_rect(b, k->X[i], k->Y[i])) continue;
        b->PosNow[0] = k->X[i];
        b->PosNow[1] = k->Y[i];
        if ((b->Status & 1) == 0) {
            b->Status |= 1;
            b->PosRange[0] = k->X[i];
            b->PosRange[1] = k->Y[i];
            b->Key[2] = 0;
            b->Key[0] = 0;
            b->OldKey[2] = 0;
        } else {
            double dx = (double)k->X[i] - (double)b->PosRange[0];
            double dy = (double)k->Y[i] - (double)b->PosRange[1];
            if (abs((int32_t)dx) > 10 || abs((int32_t)dy) > 10) {
                int32_t a = angle_of(dx, dy);
                b->Angle = a;
                b->Key[0] = 0;
                int32_t bits = dir_bits(a);
                if (bits != b->OldKey[2]) b->Key[0] = bits;
                b->OldKey[2] = bits;
                b->Key[2] = bits;
            }
        }
        b->iKeepFrame++;
        hit = true;
        break;
    }
    if (!hit) {
        b->iKeepFrame = 0;
        if (b->Status & 1) {
            b->Status &= -2;
            b->Key[1] = oldKey2;
            b->PosRange[0] = -65535;
            b->PosRange[1] = -65535;
            b->PosNow[0] = -100;
            b->PosNow[1] = -100;
        }
    }
}

/* Tipo 3: gesto de deslizar. */
static void type3(ButtonObject *b, KeyData *k, int32_t oldKey2) {
    bool hit = false;
    for (int32_t i = 0; i < 10; i++) {
        if (!(k->ID[i] >= 0 && in_rect(b, k->X[i], k->Y[i]))) continue;
        int32_t x = k->X[i], y = k->Y[i];
        if ((b->Status & 1) == 0) {
            b->Status |= 1;
            b->PosRange[0] = x;
            b->PosRange[1] = y;
            b->Counter = 0;
            b->GestureDirection = -1;
            b->Key[2] = 0;
            b->Key[0] = 0;
            b->Work[0] = x;
            b->Work[1] = y;
            b->Speed = 0;
        } else {
            if (b->GestureDirection < 0) {
                if (abs(x - b->PosRange[0]) > abs(y - b->PosRange[1])) {
                    if (b->PosRange[0] + 5 < x) b->GestureDirection = 2;
                    else if (b->PosRange[0] - 5 > x) b->GestureDirection = 3;
                } else if (b->PosRange[1] + 5 < y) {
                    b->GestureDirection = 0;
                } else if (b->PosRange[1] - 5 > y) {
                    b->GestureDirection = 1;
                }
            }
            b->Counter++;
            if (b->Counter == 10) b->GestureDirection = 255;
            if (b->GestureDirection >= 0 && b->GestureDirection != 255) {
                switch (b->GestureDirection) {
                case 0:
                    if (b->PosRange[0] - 35 < x && b->PosRange[0] + 25 > x && b->PosRange[1] + 50 < y) {
                        b->Key[2] |= ~b->SkipKey & 1;
                        b->GestureDirection = 255;
                        b->Speed = b->PosRange[1] - y;
                    }
                    break;
                case 1:
                    if (b->PosRange[0] - 35 < x && b->PosRange[0] + 25 > x && b->PosRange[1] - 50 > y) {
                        b->Key[2] |= ~b->SkipKey & 2;
                        b->GestureDirection = 255;
                        b->Speed = b->PosRange[1] - y;
                    }
                    break;
                case 2:
                    if (b->PosRange[1] - 25 < y && b->PosRange[1] + 35 > y && b->PosRange[0] + 50 < x) {
                        b->Key[2] |= ~b->SkipKey & 4;
                        b->GestureDirection = 255;
                        b->Speed = b->PosRange[0] - x;
                    }
                    break;
                case 3:
                    if (b->PosRange[1] - 25 < y && b->PosRange[1] + 35 > y && b->PosRange[0] - 50 > x) {
                        b->Key[2] |= ~b->SkipKey & 8;
                        b->GestureDirection = 255;
                        b->Speed = b->PosRange[0] - x;
                    }
                    break;
                default:
                    break;
                }
                b->Work[0] = x;
                b->Work[1] = y;
            }
        }
        b->iKeepFrame++;
        hit = true;
        break;
    }
    if (!hit) {
        b->iKeepFrame = 0;
        if (b->Status & 1) { b->Status &= -2; b->Key[1] = oldKey2; }
    }
}

/* Tipo 4: botao circular (Range = raio). */
static void type4(ButtonObject *b, KeyData *k) {
    bool hit = false;
    for (int32_t i = 0; i < 10; i++) {
        if (k->ID[i] < 0) continue;
        int32_t dx = abs(b->Pos[0] - k->X[i]), dy = abs(b->Pos[1] - k->Y[i]);
        if (b->Range[0] > dx && b->Range[0] > dy) {
            hit = true;
            b->Key[2] = b->KeyCode[0];
            b->Key[0] = 0;
            b->iKeepFrame++;
            if ((b->Status & 1) == 0) { b->Status |= 1; b->Key[0] = b->KeyCode[0]; }
            break;
        }
    }
    if (!hit) {
        b->iKeepFrame = 0;
        if (b->Status & 1) { b->Status &= -2; b->Key[1] = b->KeyCode[0]; }
    }
}

/* Tipo 5: area retangular. */
static void type5(ButtonObject *b, KeyData *k) {
    bool hit = false;
    for (int32_t i = 0; i < 10; i++) {
        if (k->ID[i] < 0) continue;
        b->PosNow[0] = -100;
        b->PosNow[1] = -100;
        if (!in_rect(b, k->X[i], k->Y[i])) continue;
        hit = true;
        b->PosNow[0] = k->X[i] - b->Pos[0];
        b->PosNow[1] = k->Y[i] - b->Pos[1];
        b->Key[2] = b->KeyCode[0];
        if ((b->Status & 1) == 0) { b->Status |= 1; b->Key[0] = b->KeyCode[0]; }
        b->iKeepFrame++;
        break;
    }
    if (!hit) {
        b->iKeepFrame = 0;
        if (b->Status & 1) { b->Status &= -2; b->Key[1] = b->KeyCode[0]; }
    }
}

/* Tipo 6: segurar e soltar; o codigo depende do tempo pressionado. */
static void type6(ButtonObject *b, KeyData *k) {
    bool hit = false;
    for (int32_t i = 0; i < 10; i++) {
        if (k->ID[i] < 0) continue;
        b->PosNow[0] = -100;
        b->PosNow[1] = -100;
        if (!in_rect(b, k->X[i], k->Y[i])) continue;
        b->PosNow[0] = k->X[i] - b->Pos[0];
        b->PosNow[1] = k->Y[i] - b->Pos[1];
        hit = true;
        b->iKeepFrame++;
        if ((b->Status & 1) == 0) {
            b->PosRange[0] = k->X[i] - b->Pos[0];
            b->PosRange[1] = k->Y[i] - b->Pos[1];
            b->Status |= 1;
        }
        break;
    }
    if (hit) return;
    if (b->Status & 1) {
        b->Status &= -2;
        int32_t f = b->iKeepFrame;
        if (f >= 0 && f <= 5) b->Key[2] = b->KeyCode[0];
        else if (f >= 6 && f <= 10) b->Key[2] = b->KeyCode[1];
        else if (f >= 11 && f <= 15) b->Key[2] = b->KeyCode[2];
        else if (f >= 16 && f <= 20) b->Key[2] = b->KeyCode[3];
        else if (f >= 21) b->Key[2] = b->KeyCode[4];
        b->Key[0] = b->Key[2];
    }
    b->iKeepFrame = 0;
    b->PosRange[0] = -65535;
    b->PosRange[1] = -65535;
}

/* Tipo 7: toque duplo. So o primeiro toque ativo e avaliado (o Java sai do laco em todos os casos). */
static void type7(ButtonObject *b, KeyData *k) {
    bool held = false;      /* var18 */
    for (int32_t i = 0; i < 10; i++) {
        if (k->ID[i] < 0) continue;
        bool inside = in_rect(b, k->X[i], k->Y[i]);
        held = inside;
        switch (b->Pross) {
        case 0:
            if (inside) {
                b->PosNow[0] = k->X[i];
                b->PosNow[1] = k->Y[i];
                b->Pross = 1;
                b->Status |= 1;
            }
            break;
        case 1:
            if ((b->Status & 1) == 0 &&
                k->X[i] < b->PosNow[0] + 10 && k->X[i] > b->PosNow[0] - 10 &&
                k->Y[i] < b->PosNow[1] + 10 && k->Y[i] > b->PosNow[1] - 10) {
                b->Key[2] = b->KeyCode[0];
                if ((b->Status & 1) == 0) {
                    b->Status |= 1;
                    b->Key[0] = b->KeyCode[0];
                    b->iKeepFrame = 0;
                    b->Pross = 0;
                    held = false;
                }
            }
            break;
        default:
            break;
        }
        break;
    }
    if (!held) {
        if (b->Pross != 0) {
            b->iKeepFrame++;
            if (b->iKeepFrame > 10) { b->iKeepFrame = 0; b->Pross = 0; }
        }
        if (b->Status & 1) { b->Status &= -2; b->Key[1] = b->KeyCode[0]; }
    }
}

void Controller_SetKey(Controller *c, KeyData *k) {
    tap_detect(c, k);
    for (int32_t n = 0; n < c->gamePad.buttonCount; n++) {
        ButtonObject *b = BTN(n);
        int32_t oldKey2 = b->Key[2];
        b->Key[0] = b->Key[1] = b->Key[2] = 0;
        if (b->Status & 2) continue;   /* KeyLock */
        switch (b->Type) {
        case 1: type1(b, k, oldKey2); break;
        case 2: type2(b, k, oldKey2); break;
        case 3: type3(b, k, oldKey2); break;
        case 4: type4(b, k); break;
        case 5: type5(b, k); break;
        case 6: type6(b, k); break;
        case 7: type7(b, k); break;
        default: break;
        }
    }
}

void Controller_SetKeyCode(Controller *c, int i, int k, int code) { BTN(i)->KeyCode[k] = code; }

void Controller_SetPad(Controller *c, int i, int x, int y, int w, int h) {
    ButtonObject *b = BTN(i);
    b->Pos[0] = x;
    b->Pos[1] = y;
    if (b->Type != 5 && b->Type != 2 && b->Type != 3 && b->Type != 7 && b->Type != 6) {
        b->Range[0] = w >> 1;
        b->Range[1] = h >> 1;
    } else {
        b->Range[0] = w;
        b->Range[1] = h;
    }
    b->Status = 0;
    b->Key[0] = b->Key[1] = b->Key[2] = 0;
}

void Controller_SetPad_Pos(Controller *c, int i, int x, int y) {
    ButtonObject *b = BTN(i);
    b->Pos[0] = x;
    b->Pos[1] = y;
    b->Status = 0;
    b->Key[0] = b->Key[1] = b->Key[2] = 0;
}

void Controller_SetSkipKey(Controller *c, int i, int skip) { BTN(i)->SkipKey = skip; }
