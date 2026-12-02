//
// Created by wangm on 2026/12/2.
//

#include "../Inc/drv_button.h"

#include "timer.h"

bool Debouncing(DRV_Button* this);

void DRV_Button_Init(DRV_Button* this, GPIO_TypeDef* GPIOx, uint16_t GPIO_pin, GPIO_PinState active_state,
                     uint32_t debounce_time_ms) {
    BSP_GpioPin_Init(&this->gpio_pin, GPIOx, GPIO_pin);
    this->active_state = active_state;
    this->key_change_ms = 0;
    this->debounce_time_ms = debounce_time_ms;
    this->current_state = DRV_BUTTON_STATE_RELEASED;
}

// to app_hal_callback.c  void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
DRV_Button_Event DRV_Button_IsActive(DRV_Button* this) {
    if (this->current_state == DRV_BUTTON_STATE_RELEASED) { return false; }

    if (this->current_state == DRV_BUTTON_STATE_JUST_PRESS) {
        this->current_state = DRV_BUTTON_STATE_PRESS;
    }
    if (this->current_state == DRV_BUTTON_STATE_PRESS) {
        if (!Debouncing(this)) { return DRV_BUTTON_EVENT_NONE; }
        if (BSP_GpioPin_GetPin(&this->gpio_pin) != this->active_state) {
            this->current_state = DRV_BUTTON_STATE_JUST_RELEASED;
            return DRV_BUTTON_EVENT_NONE;
        }

        uint32_t tick = BSP_Time_GetTick();
        if ((int32_t) (tick - this->key_change_ms - KEY_LONG_PRESS_THRESHOLD_MS) > 0) {
            if (this->current_event == DRV_BUTTON_EVENT_SHORT) {
                this->current_event = DRV_BUTTON_EVENT_LONG;
                return this->current_event;
            }
        } else if ((int32_t) (tick - this->key_change_ms - this->debounce_time_ms) > 0) {
            this->current_event = DRV_BUTTON_EVENT_SHORT;
        }
    }
    if (this->current_state == DRV_BUTTON_STATE_JUST_RELEASED) {
        if (!Debouncing(this)) { return DRV_BUTTON_EVENT_NONE; }
        if (BSP_GpioPin_GetPin(&this->gpio_pin) == this->active_state) {
            this->current_state = DRV_BUTTON_STATE_PRESS;
            return DRV_BUTTON_EVENT_NONE;
        }

        this->current_state = DRV_BUTTON_STATE_RELEASED;
        DRV_Button_Event event = this->current_event;
        this->current_event = DRV_BUTTON_EVENT_NONE;
        if (event == DRV_BUTTON_EVENT_LONG) { return DRV_BUTTON_EVENT_NONE; }
        return event;
    }

    return DRV_BUTTON_EVENT_NONE;
}

void DRV_Button_Trigger(DRV_Button* this) {
    this->current_state = DRV_BUTTON_STATE_JUST_PRESS;
    this->key_change_ms = BSP_Time_GetTick();
}

void PressState(DRV_Button* this) {}

bool Debouncing(DRV_Button* this) {
    uint32_t tick = BSP_Time_GetTick();
    if ((int32_t) (tick - this->key_change_ms - this->debounce_time_ms) > 0) {
        return true;
    }
    return false;
}
