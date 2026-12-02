//
// Created by wangm on 2026/11/30.
//

#include "../Inc/drv_buzzer.h"

#include "timer.h"

void BuzzerOn(DRV_Buzzer* this, uint32_t beep_timer) {
    BSP_GpioPin_WritePin(&this->gpio_pin, this->active_state);
    this->beep_timer = beep_timer;
    this->is_on = true;
}

void DRV_Buzzer_Update(DRV_Buzzer* this) {
    if (this->is_on) {
        if ((int32_t) (BSP_Time_GetTick() - this->beep_timer) > 0) { DRV_Buzzer_Off(this); }
    }
}

void DRV_Buzzer_BeepForMs(DRV_Buzzer* this, uint32_t ms) {
    uint32_t current_tick = BSP_Time_GetTick();
    if (this->is_on) {
        this->beep_timer = current_tick + ms;
        return;
    }
    BuzzerOn(this, current_tick + ms);
}


void DRV_Buzzer_Init(DRV_Buzzer* this, GPIO_TypeDef* GPIOx, uint16_t GPIO_pin, GPIO_PinState active_state) {
    BSP_GpioPin_Init(&this->gpio_pin, GPIOx, GPIO_pin);
    this->active_state = active_state;
    DRV_Buzzer_Off(this);
}

void DRV_Buzzer_On(DRV_Buzzer* this) {
    BuzzerOn(this,UINT32_MAX);
}

void DRV_Buzzer_Off(DRV_Buzzer* this) {
    this->is_on = false;
    BSP_GpioPin_WritePin(&this->gpio_pin, this->active_state == GPIO_PIN_RESET ? GPIO_PIN_SET : GPIO_PIN_RESET);
}
