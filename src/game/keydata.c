/* keydata.c - port de KeyData.java. */
#include "keydata.h"

void KeyData_Init(KeyData *k) {
    for (int i = 0; i < 10; i++) {
        k->X[i] = 0; k->Y[i] = 0; k->Space[i] = 0; k->BeginTouch[i] = 0; k->ID[i] = -1;
    }
}

int KeyData_GetSpace(KeyData *k) {
    for (int i = 0; i < 10; i++) if (k->ID[i] == -1) return i;
    return -1;
}

int KeyData_GetIndex(KeyData *k, int id) {
    for (int i = 0; i < 10; i++) if (k->ID[i] == id) return i;
    return -1;
}

void KeyData_Set(KeyData *k, int x, int y, int begin, int id) {
    int i = KeyData_GetIndex(k, id);
    if (i < 0) i = KeyData_GetSpace(k);
    if (i < 0) return;
    if (begin != 0) {
        k->BaseX[i] = x; k->BaseY[i] = y;
        k->OldX[i] = k->BaseX[i]; k->OldY[i] = k->BaseY[i];
    } else {
        k->OldX[i] = k->X[i]; k->OldY[i] = k->Y[i];
    }
    k->X[i] = x; k->Y[i] = y;
    k->SpeedX[i] = k->X[i] - k->OldX[i];
    k->SpeedY[i] = k->Y[i] - k->OldY[i];
    k->MoveX[i] = k->X[i] - k->BaseX[i];
    k->MoveY[i] = k->Y[i] - k->BaseY[i];
    k->Space[i] = 1;
    k->ID[i] = id;
    k->BeginTouch[i] = begin;
}

void KeyData_ClearBegin(KeyData *k) { for (int i = 0; i < 10; i++) k->BeginTouch[i] = 0; }

int KeyData_isBeginTouch(KeyData *k, int id) {
    int i = KeyData_GetIndex(k, id);
    return i >= 0 && k->BeginTouch[i] != 0;
}

void KeyData_Clear(KeyData *k, int id) {
    int i = KeyData_GetIndex(k, id);
    if (i < 0) return;
    k->BaseX[i] = 0; k->BaseY[i] = 0; k->X[i] = 0; k->Y[i] = 0;
    k->Space[i] = 0; k->BeginTouch[i] = 0; k->ID[i] = -1;
}

#define GETTER(name, arr) \
    int KeyData_##name(KeyData *k, int id) { int i = KeyData_GetIndex(k, id); return i < 0 ? 0 : k->arr[i]; }
GETTER(getX, X)
GETTER(getY, Y)
GETTER(getSpeedX, SpeedX)
GETTER(getSpeedY, SpeedY)
GETTER(getMoveX, MoveX)
GETTER(getMoveY, MoveY)
