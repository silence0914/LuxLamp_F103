//
// Created by wangm on 2026/11/29.
//

#ifndef ENVMETER_F103_SINGLE_INSTANCE_H
#define ENVMETER_F103_SINGLE_INSTANCE_H

typedef struct DRV_Oled DRV_Oled;
typedef struct DRV_LedPwm DRV_LedPwm;
typedef struct DRV_Buzzer DRV_Buzzer;
typedef struct APP_SensorManager APP_SensorManager;
typedef struct BSP_Usart BSP_Usart;
typedef struct APP_Dimmer APP_Dimmer;

DRV_Oled* DRV_Oled_GetInstance();
BSP_Usart* BSP_Usart_GetInstance();
APP_Dimmer* APP_Dimmer_GetInstance();
#endif //ENVMETER_F103_SINGLE_INSTANCE_H
