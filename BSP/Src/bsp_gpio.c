//
// Created by wangm on 2026/11/29.
//

#include "../Inc/bsp_gpio.h"

void RCC_GPIO_ClkEnable(GPIO_TypeDef* GPIOx) {
    if (GPIOx == GPIOA) {
        if (!__HAL_RCC_GPIOA_IS_CLK_ENABLED()) {
            __HAL_RCC_GPIOA_CLK_ENABLE();
        }
    } else if (GPIOx == GPIOB) {
        if (!__HAL_RCC_GPIOB_IS_CLK_ENABLED()) {
            __HAL_RCC_GPIOB_CLK_ENABLE();
        }
    } else if (GPIOx == GPIOC) {
        if (!__HAL_RCC_GPIOC_IS_CLK_ENABLED()) {
            __HAL_RCC_GPIOC_CLK_ENABLE();
        }
    }
}

void BSP_GpioPin_Init(BSP_GpioPin* this, GPIO_TypeDef* GPIOx, GPIO_InitTypeDef* init_struct) {
    RCC_GPIO_ClkEnable(GPIOx);
    this->GPIO_pin = init_struct->Pin;
    this->GPIOx = GPIOx;
    HAL_GPIO_Init(GPIOx, init_struct);
}

void BSP_GpioPin_InitOnly(BSP_GpioPin* this, GPIO_TypeDef* GPIOx, uint16_t GPIO_pin) {
    this->GPIO_pin = GPIO_pin;
    this->GPIOx = GPIOx;
}

void BSP_GpioPin_Set(BSP_GpioPin* this) {
    HAL_GPIO_WritePin(this->GPIOx, this->GPIO_pin, GPIO_PIN_SET);
}

void BSP_GpioPin_Reset(BSP_GpioPin* this) {
    HAL_GPIO_WritePin(this->GPIOx, this->GPIO_pin, GPIO_PIN_RESET);
}

void BSP_GpioPin_SetPin(BSP_GpioPin* this, GPIO_PinState state) {
    HAL_GPIO_WritePin(this->GPIOx, this->GPIO_pin, state);
}

void BSP_GpioPin_Reverse(BSP_GpioPin* this) {
    GPIO_PinState state = BSP_GpioPin_GetPin(this) == GPIO_PIN_SET ? GPIO_PIN_RESET : GPIO_PIN_SET;
    BSP_GpioPin_SetPin(this, state);
}

GPIO_PinState BSP_GpioPin_GetPin(BSP_GpioPin* this) {
    return HAL_GPIO_ReadPin(this->GPIOx, this->GPIO_pin);
}
