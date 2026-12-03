//
// Created by wangm on 2026/12/1.
//
// app_dimmer —— 调光应用层。
//

#ifndef LUXLAMP_F103_APP_DIMMER_H
#define LUXLAMP_F103_APP_DIMMER_H

#include <stdbool.h>
#include <stdint.h>

#include "timer.h"

#define APP_AUTO_TARGET_PCT     50   /* 目标：桌面相对照度 50% */
#define APP_AUTO_DEADBAND_PCT    2   /* 误差 ±2% 以内不动，防抖 */
#define APP_AUTO_STEP_PCT        4   /* 每 100 ms 最多调 4%，全量程 2.5 s */
#define APP_AUTO_PWM_MIN         0
#define APP_AUTO_PWM_MAX       100

typedef struct DRV_LedPwm DRV_LedPwm;
typedef struct DRV_Button DRV_Button;
typedef struct DRV_Buzzer DRV_Buzzer;
typedef struct APP_SensorManager APP_SensorManager;

typedef enum {
    APP_MODE_AUTO = 0,
    APP_MODE_MANUAL,
    APP_MODE_OFF
} APP_ModeState;

typedef struct APP_Dimmer {
    APP_ModeState mode;
    APP_SensorManager* sensor_manager;
    DRV_LedPwm* led;
    DRV_Buzzer* buzzer;
    DRV_Button* button1;
    DRV_Button* button2;
    bool buzzer_is_open;

    BSP_Time time;
    uint8_t pwm; // 百分比;  0-100;
} APP_Dimmer;

void APP_Dimmer_Init(APP_Dimmer* this, APP_SensorManager* sensor_manager, DRV_LedPwm* led, DRV_Buzzer* buzzer,
                     DRV_Button* button1, DRV_Button* button2, uint32_t period);

void APP_Dimmer_Update(APP_Dimmer* this);

void APP_Dimmer_SetAutoMode(APP_Dimmer* this);
void APP_Dimmer_AutoMode(APP_Dimmer* this);
void APP_Dimmer_SetManualMode(APP_Dimmer* this);
void APP_Dimmer_ManualMode(APP_Dimmer* this);
void APP_Dimmer_SetOffMode(APP_Dimmer* this);
void APP_Dimmer_OffMode(APP_Dimmer* this);

uint32_t APP_Dimmer_GetIllumination(APP_Dimmer* this);
uint32_t APP_Dimmer_GetPwm(APP_Dimmer* this);
APP_ModeState APP_Dimmer_GetMode(APP_Dimmer* this);

#endif //LUXLAMP_F103_APP_DIMMER_H
