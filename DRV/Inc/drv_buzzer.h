//
// Created by wangm on 2026/11/30.
//

#ifndef ENVMETER_F103_DRV_BUZZER_H
#define ENVMETER_F103_DRV_BUZZER_H

#include <stdbool.h>

#include "bsp_gpio.h"

typedef struct DRV_Buzzer {
    BSP_GpioPin gpio_pin;
    GPIO_PinState active_state;

    uint32_t beep_timer;
    bool is_on;
} DRV_Buzzer;

// 蜂鸣器随时间更新;  放在主循环中;
void DRV_Buzzer_Update(DRV_Buzzer* this);

void DRV_Buzzer_BeepForMs(DRV_Buzzer* this, uint32_t ms);

void DRV_Buzzer_Init(DRV_Buzzer* this, GPIO_TypeDef* GPIOx, uint16_t GPIO_pin, GPIO_PinState active_state);

void DRV_Buzzer_On(DRV_Buzzer* this);

void DRV_Buzzer_Off(DRV_Buzzer* this);

#endif //ENVMETER_F103_DRV_BUZZER_H
