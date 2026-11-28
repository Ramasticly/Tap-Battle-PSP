/* structs.c - construtores de TCB, ObjReq e GlobalWork. */
#include "structs.h"
#include <string.h>

#include "jrt.h"

void TCB_Init(TCB *t) {
    memset(t, 0, sizeof *t);
    t->_work = JNEW(int32_t, 24);
}

void ObjReq_Init(ObjReq *o) {
    memset(o, 0, sizeof *o);
    o->LinkData = JNEW(int32_t, 13);
    o->OptData = JNEW(int32_t, 4);
    o->Work = JNEW(int32_t, 7);
    o->hit = JNEW(int32_t, 50);
    o->iSpriteStatus = JNEW(int32_t, 24);
    o->lnk = JNEW(ObjReq *, 13);
}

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
