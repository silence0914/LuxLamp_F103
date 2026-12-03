//
// Created by wangm on 2026/12/1.
//

#include "../Inc/app_dimmer.h"

#include "app_ldr.h"
#include "app_potentiometer.h"
#include "app_sensor_manager.h"
#include "drv_led.h"
#include "drv_button.h"
#include "drv_buzzer.h"
#include "tim.h"

static void BeepOnce(APP_Dimmer* this);
static void BuzzerSwitchState(APP_Dimmer* this);

void APP_Dimmer_Init(APP_Dimmer* this, APP_SensorManager* sensor_manager, DRV_LedPwm* led, DRV_Buzzer* buzzer,
                     DRV_Button* button1, DRV_Button* button2, uint32_t period) {
    this->sensor_manager = sensor_manager;
    this->led = led;
    this->buzzer = buzzer;
    this->button1 = button1;
    this->button2 = button2;
    this->buzzer_is_open = true;
    BSP_Time_Init(&this->time, period);
    DRV_LedPwm_Start(this->led);
    this->mode = APP_MODE_MANUAL;
}

void APP_Dimmer_Update(APP_Dimmer* this) {
    DRV_Buzzer_Update(this->buzzer);
    APP_SensorManager_Update(this->sensor_manager);
    DRV_LedPwm_Update(this->led);
    if (this->mode == APP_MODE_AUTO) { APP_Dimmer_AutoMode(this); }
    if (this->mode == APP_MODE_MANUAL) { APP_Dimmer_ManualMode(this); }
    if (this->mode == APP_MODE_OFF) { APP_Dimmer_OffMode(this); }
}

// ------------  AutoMode  --------------
void APP_Dimmer_SetAutoMode(APP_Dimmer* this) {
    DRV_LedPwm_Start(this->led);
    this->mode = APP_MODE_AUTO;
    BeepOnce(this);
}


void APP_Dimmer_AutoMode(APP_Dimmer* this) {
    DRV_Button_Event button_event = DRV_Button_IsActive(this->button1);
    if (button_event == DRV_BUTTON_EVENT_SHORT) {
        APP_Dimmer_SetManualMode(this);
        return;
    } else if (button_event == DRV_BUTTON_EVENT_LONG) {
        APP_Dimmer_SetOffMode(this);
        return;
    }
    if (DRV_Button_IsActive(this->button2) == DRV_BUTTON_EVENT_SHORT) {
        BuzzerSwitchState(this);
    }

    if (!BSP_Time_PeriodControl(&this->time)) { return; }

    this->pwm = (uint8_t) ((float) APP_SensorManager_GetLdrRaw(this->sensor_manager) * 100.f / APP_LDR_ADC_FULL_SCALE);
    DRV_LedPwm_GradualChange(this->led, this->pwm);
}

// ------------  ManualMode  --------------
void APP_Dimmer_SetManualMode(APP_Dimmer* this) {
    this->mode = APP_MODE_MANUAL;
    this->pwm = (uint8_t) ((float) APP_SensorManager_GetPotRaw(this->sensor_manager) * 100.f / APP_POT_ADC_FULL_SCALE);
    DRV_LedPwm_GradualChange(this->led, this->pwm);
    DRV_LedPwm_Start(this->led);
    BeepOnce(this);
}


void APP_Dimmer_ManualMode(APP_Dimmer* this) {
    DRV_Button_Event button_event = DRV_Button_IsActive(this->button1);
    if (button_event == DRV_BUTTON_EVENT_SHORT) {
        APP_Dimmer_SetOffMode(this);
        return;
    } else if (button_event == DRV_BUTTON_EVENT_LONG) {
        APP_Dimmer_SetOffMode(this);
        return;
    }

    if (DRV_Button_IsActive(this->button2) == DRV_BUTTON_EVENT_SHORT) {
        BuzzerSwitchState(this);
    }

    if (!BSP_Time_PeriodControl(&this->time)) { return; }
    this->pwm = (uint8_t) ((float) APP_SensorManager_GetPotRaw(this->sensor_manager) * 100.f / APP_POT_ADC_FULL_SCALE);
    DRV_LedPwm_GradualChange(this->led, this->pwm);
}

// ------------  OffMode  --------------

void APP_Dimmer_SetOffMode(APP_Dimmer* this) {
    this->mode = APP_MODE_OFF;
    DRV_LedPwm_Stop(this->led);
    BeepOnce(this);
}

void APP_Dimmer_OffMode(APP_Dimmer* this) {
    DRV_Button_Event button_event = DRV_Button_IsActive(this->button1);
    if (button_event == DRV_BUTTON_EVENT_SHORT) {
        APP_Dimmer_SetAutoMode(this);
        return;
    }
    if (DRV_Button_IsActive(this->button2) == DRV_BUTTON_EVENT_SHORT) {
        BuzzerSwitchState(this);
    }
}

uint32_t APP_Dimmer_GetIllumination(APP_Dimmer* this) {
    return APP_SensorManager_GetIllumination(this->sensor_manager);
}

uint32_t APP_Dimmer_GetPwm(APP_Dimmer* this) {
    return DRV_LedPwm_GetCurrentPwm(this->led);
}

APP_ModeState APP_Dimmer_GetMode(APP_Dimmer* this) {
    return this->mode;
}

void BeepOnce(APP_Dimmer* this) {
    if (!this->buzzer_is_open) { return; }
    DRV_Buzzer_BeepForMs(this->buzzer, 300);
}

void BuzzerSwitchState(APP_Dimmer* this) {
    this->buzzer_is_open = !this->buzzer_is_open;
    BeepOnce(this);
}
