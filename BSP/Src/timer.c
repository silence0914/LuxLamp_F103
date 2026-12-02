//
// Created by wangm on 2026/12/2.
//

#include "../Inc/timer.h"

#include "stm32f1xx_hal.h"

void BSP_Time_Init(BSP_Time* this, uint32_t period) {
    this->period = period;
    this->timer = 0;
}

uint32_t BSP_Time_GetTick() {
    return HAL_GetTick();
}

bool BSP_Time_PeriodControl(BSP_Time* this) {
    uint32_t current_tick = BSP_Time_GetTick();
    if ((int32_t) (this->timer - current_tick) > 0) {
        return false;
    } else {
        this->timer = current_tick + this->period;
        return true;
    }
}
