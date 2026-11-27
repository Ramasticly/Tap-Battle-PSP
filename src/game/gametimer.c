/* gametimer.c - port de GameTimer.java. */
#include "gametimer.h"
#include "../platform/plat.h"

void GameTimer_Init(GameTimer *t, int ms) { t->time = ms; }
void GameTimer_Start(GameTimer *t) { t->startTime = plat_millis(); t->suspendTime = 0; }
void GameTimer_Suspend(GameTimer *t) { t->suspendTime = plat_millis(); }
void GameTimer_Resume(GameTimer *t) {
    int64_t d = plat_millis() - t->suspendTime;
    if (d > 0) t->startTime += d;
}
int32_t GameTimer_GetTimerCnt(GameTimer *t) {
    /* Java: ((int)(now - start)) / time */
    return (int32_t)(plat_millis() - t->startTime) / (t->time ? t->time : 1);
}
