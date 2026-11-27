/* structs.h - classes de dados do jogo: TCB, ObjReq e GlobalWork (ports diretos). */
#ifndef STRUCTS_H
#define STRUCTS_H
#include <stdint.h>
#include <stdbool.h>
#include "keydata.h"

typedef struct ObjReq ObjReq;
typedef struct TCB TCB;

struct TCB {                       /* TCB.java */
    int32_t iHitCount, iHitFlag, iHitStop;
    TCB *ptr;
    int32_t wFlag;
    int32_t _work[24];
    bool act;
    int32_t lp, md;
    TCB *mother, *next;
    ObjReq *obj;
    int32_t prio, skip;
};

struct ObjReq {                    /* ObjReq.java */
    int32_t LinkData[13], OptData[4], Work[7];
    int32_t acttype, ano, apt, bx, by;
    int32_t hit[50];
    int32_t iActPrio, iAlpha, iAlphaAdd, iGlobalAlpha, iHitNum, iLinkNum;
    int32_t iOffsetSprXPos, iOffsetSprXSize, iOffsetSprYPos, iOffsetSprYSize;
    int32_t iRotate, iRotateAdd, iSpriteFlag;
    int32_t iSpriteStatus[24];
    int32_t iTaskPrio, iXAccel, iXSpeed, iXZoom, iXZoomAdd, iXZoomObj;
    int32_t iYAccel, iYSpeed, iYZoom, iYZoomAdd, iYZoomObj;
    int32_t img;
    ObjReq *lnk[13];
    int32_t mpt;
    ObjReq *next;
    int32_t ox, oxAdd, oxBase, oy, oyAdd, oyBase, pal;
    ObjReq *parent;
    int32_t pat;
    ObjReq *prev;
    int32_t prio, se, time, timeMax, wActFlag, wObjFlag, wOptFlag, x, y, z, zoomxBase, zoomyBase;
};

void TCB_Init(TCB *t);             /* valores iniciais do construtor Java */
void ObjReq_Init(ObjReq *o);

typedef struct smapInit { int unused; } smapInit;   /* stubs.h: SMAP (servico online) */

typedef struct GlobalWork {        /* GlobalWork.java (campos Android removidos) */
    bool bAppPause, bBackKey, bBluetoothEnebled, bRenderStop, bResume, bThreadActive;
    int32_t build_version[6];
    float fScreenGameScale, fScreenScale;
    int32_t iAppFree, iBluetoothOK, iFrameScalHeight, iFrameScalWidth, iLocale, iPauseWait;
    int32_t iScreenBaseHeight, iScreenBaseWidth, iScreenDrawOffsetX, iScreenDrawOffsetY;
    int32_t iScreenOffsetX, iScreenOffsetY, iScreenScalHeight, iScreenScalWidth, iScreenScalWidthMax;
    int32_t iScreenX, iScreenY, iSmapEnd;
    KeyData keyData;
    smapInit _smapInit;
} GlobalWork;

void GlobalWork_New(GlobalWork *gw);   /* construtor */
void GlobalWork_Init(GlobalWork *gw);  /* metodo Init() */

#endif
