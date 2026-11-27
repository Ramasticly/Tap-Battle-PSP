/* structs.c - construtores de TCB, ObjReq e GlobalWork. */
#include "structs.h"
#include <string.h>

void TCB_Init(TCB *t) { memset(t, 0, sizeof *t); }
void ObjReq_Init(ObjReq *o) { memset(o, 0, sizeof *o); }

void GlobalWork_Init(GlobalWork *gw) {
    gw->bBackKey = false;
    gw->bRenderStop = false;
    gw->bResume = false;
    gw->bAppPause = false;
    gw->bThreadActive = true;
}

void GlobalWork_New(GlobalWork *gw) {
    memset(gw, 0, sizeof *gw);
    gw->fScreenGameScale = 1.0f;
    gw->fScreenScale = 1.0f;
    GlobalWork_Init(gw);
    KeyData_Init(&gw->keyData);
    gw->bBluetoothEnebled = false;   /* sem Bluetooth no PSP */
}
