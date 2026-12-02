//
// Created by wangm on 2026/12/2.
//

#ifndef LUXLAMP_F103_TIMER_H
#define LUXLAMP_F103_TIMER_H
#include <stdint.h>
#include "stdbool.h"

typedef struct BSP_Time {
    uint32_t period;
    uint32_t timer;
} BSP_Time;

void BSP_Time_Init(BSP_Time* this, uint32_t period);
uint32_t BSP_Time_GetTick();
bool BSP_Time_PeriodControl(BSP_Time* this);
#endif //LUXLAMP_F103_TIMER_H
