//
// Created by wangm on 2026/11/29.
//

#ifndef ENVMETER_F103_BSP_LED_H
#define ENVMETER_F103_BSP_LED_H
#include "../../BSP/Inc/bsp_gpio.h"

typedef struct DRV_Led {
    BSP_GpioPin gpio_pin;
    GPIO_PinState active_state;
} DRV_Led;

void DRV_Led_Init(DRV_Led* this, GPIO_TypeDef* GPIOx, uint16_t GPIO_pin, GPIO_PinState active_state);
void DRV_Led_InitF103OnboardOnly(DRV_Led* this);
void DRV_Led_On(DRV_Led* this);
void DRV_Led_Off(DRV_Led* this);

#endif //ENVMETER_F103_BSP_LED_H
