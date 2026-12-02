//
// Created by wangm on 2026/12/2.
//

#ifndef LUXLAMP_F103_DRV_BUTTON_H
#define LUXLAMP_F103_DRV_BUTTON_H
#include <stdbool.h>
#include "../../BSP/Inc/bsp_gpio.h"

#define KEY_LONG_PRESS_THRESHOLD_MS 800u

typedef enum DRV_Button_Event {
    DRV_BUTTON_EVENT_NONE,
    DRV_BUTTON_EVENT_SHORT,
    DRV_BUTTON_EVENT_LONG,
    // DRV_BUTTON_EVENT_DOUBLE,
} DRV_Button_Event;

typedef enum DRV_Button_State {
    DRV_BUTTON_STATE_JUST_RELEASED = 0,
    DRV_BUTTON_STATE_RELEASED,
    DRV_BUTTON_STATE_JUST_PRESS,
    DRV_BUTTON_STATE_PRESS,
} DRV_Button_State;

typedef struct DRV_Button {
    BSP_GpioPin gpio_pin;
    GPIO_PinState active_state;     // 按键激活 gpio的状态;
    DRV_Button_State current_state; // 当前的状态
    DRV_Button_Event current_event; // 当前事件
    uint32_t key_change_ms;         // 按键按下的时间;
    uint32_t debounce_time_ms;      // 消抖时间;
} DRV_Button;


void DRV_Button_Init(DRV_Button* this, GPIO_TypeDef* GPIOx, uint16_t GPIO_pin,
                     GPIO_PinState active_state, uint32_t debounce_time_ms);
DRV_Button_Event DRV_Button_IsActive(DRV_Button* this);
void DRV_Button_Trigger(DRV_Button* this);
#endif //LUXLAMP_F103_DRV_BUTTON_H
