//
// Created by wangm on 2026/11/30.
//

#ifndef ENVMETER_F103_DRV_BUZZER_H
#define ENVMETER_F103_DRV_BUZZER_H

#include "bsp_gpio.h"

typedef struct DRV_Buzzer {
    BSP_GpioPin gpio_pin;
    GPIO_PinState active_state;
} DRV_Buzzer;

void DRV_Buzzer_Init(DRV_Buzzer* this, GPIO_TypeDef* GPIOx, uint16_t GPIO_pin,GPIO_PinState active_state);

void DRV_Buzzer_On(DRV_Buzzer* this);

void DRV_Buzzer_Off(DRV_Buzzer* this);

#endif //ENVMETER_F103_DRV_BUZZER_H
