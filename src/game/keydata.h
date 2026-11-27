/* keydata.h - port de KeyData.java (estado dos toques, ate 10 ponteiros). */
#ifndef KEYDATA_H
#define KEYDATA_H
#include <stdint.h>

#define KEYDATA_BUF_MAX 10

typedef struct KeyData {
    int32_t BaseX[10], BaseY[10], BeginTouch[10], ID[10], MoveX[10], MoveY[10];
    int32_t OldX[10], OldY[10], Space[10], SpeedX[10], SpeedY[10], X[10], Y[10];
} KeyData;

void KeyData_Init(KeyData *k);
int  KeyData_GetSpace(KeyData *k);
int  KeyData_GetIndex(KeyData *k, int id);
void KeyData_Set(KeyData *k, int x, int y, int begin, int id);
void KeyData_ClearBegin(KeyData *k);
int  KeyData_isBeginTouch(KeyData *k, int id);
void KeyData_Clear(KeyData *k, int id);
int  KeyData_getX(KeyData *k, int id);
int  KeyData_getY(KeyData *k, int id);
int  KeyData_getSpeedX(KeyData *k, int id);
int  KeyData_getSpeedY(KeyData *k, int id);
int  KeyData_getMoveX(KeyData *k, int id);
int  KeyData_getMoveY(KeyData *k, int id);

#endif
