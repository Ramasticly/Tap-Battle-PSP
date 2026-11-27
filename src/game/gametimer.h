/* gametimer.h - port de GameTimer.java. */
#ifndef GAMETIMER_H
#define GAMETIMER_H
#include <stdint.h>

typedef struct GameTimer {
    int64_t startTime, suspendTime;
    int32_t time;
} GameTimer;

void GameTimer_Init(GameTimer *t, int ms);   /* construtor / SetTimer */
void GameTimer_Start(GameTimer *t);
void GameTimer_Suspend(GameTimer *t);
void GameTimer_Resume(GameTimer *t);
int32_t GameTimer_GetTimerCnt(GameTimer *t);

#endif
