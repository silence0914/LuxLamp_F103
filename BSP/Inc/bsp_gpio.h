//
// Created by wangm on 2026/11/29.
//

#ifndef ENVMETER_F103_BSP_GPIO_H
#define ENVMETER_F103_BSP_GPIO_H
#include "stm32f103xb.h"
#include "stm32f1xx_hal.h"

typedef struct BSP_GpioPin {
    GPIO_TypeDef* GPIOx;
    uint16_t GPIO_pin;
} BSP_GpioPin;

void BSP_GpioPin_Init(BSP_GpioPin* this, GPIO_TypeDef* GPIOx, GPIO_InitTypeDef* init_struct);
// CubeMX 已经初始化过;  这只设置BSP_GpioPin;
void BSP_GpioPin_InitOnly(BSP_GpioPin* this, GPIO_TypeDef* GPIOx, uint16_t GPIO_pin);
void BSP_GpioPin_Set(BSP_GpioPin* this);
void BSP_GpioPin_Reset(BSP_GpioPin* this);
void BSP_GpioPin_SetPin(BSP_GpioPin* this, GPIO_PinState state);
void BSP_GpioPin_Reverse(BSP_GpioPin* this);
GPIO_PinState BSP_GpioPin_GetPin(BSP_GpioPin* this);

#endif //ENVMETER_F103_BSP_GPIO_H
