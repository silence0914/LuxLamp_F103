//
// Created by wangm on 2026/11/29.
//

#ifndef ENVMETER_F103_BSP_LED_H
#define ENVMETER_F103_BSP_LED_H
#include <stdbool.h>

#include "timer.h"
#include "../../BSP/Inc/bsp_gpio.h"

typedef struct DRV_LedOnOff {
    BSP_GpioPin gpio_pin;
    GPIO_PinState active_state;
} DRV_LedOnOff;


void DRV_LedOnOff_Init(DRV_LedOnOff* this, GPIO_TypeDef* GPIOx, uint16_t GPIO_pin, GPIO_PinState active_state);
void DRV_LedOnOff_InitF103OnboardOnly(DRV_LedOnOff* this);
void DRV_LedOnOff_On(DRV_LedOnOff* this);
void DRV_LedOnOff_Off(DRV_LedOnOff* this);

typedef struct DRV_LedPwm {
    TIM_HandleTypeDef* htim;
    uint32_t tim_channel;
    bool is_open;

    uint8_t target_pwm;
    uint8_t current_pwm;
    BSP_Time timer;
    int8_t dt;
} DRV_LedPwm;

void DRV_LedPwm_Init(DRV_LedPwm* this, TIM_HandleTypeDef* htim, uint32_t tim_channel);
void DRV_LedPwm_Start(DRV_LedPwm* this);
void DRV_LedPwm_Stop(DRV_LedPwm* this);
void DRV_LedPwm_Update(DRV_LedPwm* this);
void DRV_LedPwm_GradualChange(DRV_LedPwm* this, uint8_t target_pwm);
void DRV_Led_SetBrightnessPwm(DRV_LedPwm* this, uint8_t percent); // 调整led亮度;  0-100;
uint8_t DRV_LedPwm_GetCurrentPwm(DRV_LedPwm* this);

#endif //ENVMETER_F103_BSP_LED_H
