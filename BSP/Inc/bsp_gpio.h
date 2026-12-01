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

// 默认所有功能都在 CubeMx 设置好了初始化;  不在额外调用相关方法;
void BSP_GpioPin_Init(BSP_GpioPin* this, GPIO_TypeDef* GPIOx, uint16_t GPIO_pin);
void BSP_GpioPin_Set(BSP_GpioPin* this);
void BSP_GpioPin_Reset(BSP_GpioPin* this);
void BSP_GpioPin_WritePin(BSP_GpioPin* this, GPIO_PinState state);
void BSP_GpioPin_Reverse(BSP_GpioPin* this);
GPIO_PinState BSP_GpioPin_GetPin(BSP_GpioPin* this);

#endif //ENVMETER_F103_BSP_GPIO_H
