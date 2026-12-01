//
// Created by wangm on 2026/11/29.
//

#include "../Inc/bsp_gpio.h"


void BSP_GpioPin_Init(BSP_GpioPin* this, GPIO_TypeDef* GPIOx, uint16_t GPIO_pin) {
    this->GPIO_pin = GPIO_pin;
    this->GPIOx = GPIOx;
}

void BSP_GpioPin_Set(BSP_GpioPin* this) {
    HAL_GPIO_WritePin(this->GPIOx, this->GPIO_pin, GPIO_PIN_SET);
}

void BSP_GpioPin_Reset(BSP_GpioPin* this) {
    HAL_GPIO_WritePin(this->GPIOx, this->GPIO_pin, GPIO_PIN_RESET);
}

void BSP_GpioPin_WritePin(BSP_GpioPin* this, GPIO_PinState state) {
    HAL_GPIO_WritePin(this->GPIOx, this->GPIO_pin, state);
}

void BSP_GpioPin_Reverse(BSP_GpioPin* this) {
    GPIO_PinState state = BSP_GpioPin_GetPin(this) == GPIO_PIN_SET ? GPIO_PIN_RESET : GPIO_PIN_SET;
    BSP_GpioPin_WritePin(this, state);
}

GPIO_PinState BSP_GpioPin_GetPin(BSP_GpioPin* this) {
    return HAL_GPIO_ReadPin(this->GPIOx, this->GPIO_pin);
}
