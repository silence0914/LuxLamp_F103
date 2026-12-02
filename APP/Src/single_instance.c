//
// Created by wangm on 2026/11/29.
//

#include "../Inc/single_instance.h"

#include "adc.h"
#include "app_dimmer.h"
#include "app_sensor_manager.h"
#include "i2c.h"
#include "usart.h"
#include "drv_led.h"
#include "bsp_usart.h"
#include "drv_buzzer.h"
#include "drv_oled.h"
#include "bsp_board.h"
#include "drv_button.h"
#include "tim.h"

BSP_Usart* BSP_Usart_GetInstance() {
    static BSP_Usart usart = {0};
    static bool init = false;
    if (!init) {
        BSP_Usart_Init(&usart, &huart1);
        init = true;
    }
    return &usart;
}

DRV_Oled* DRV_Oled_GetInstance() {
    static DRV_Oled oled = {0};
    static bool init = false;
    if (!init) {
        if (DRV_Oled_Init(&oled, &hi2c1, BOARD_OLED_I2C_ADDR_8BIT) == HAL_OK) {
            init = true;
        }
    }
    return &oled;
}

APP_Dimmer* APP_Dimmer_GetInstance() {
    static APP_Dimmer instance = {0};
    static DRV_LedPwm led = {0};
    static DRV_Button button1 = {0};
    static DRV_Button button2 = {0};
    static DRV_Buzzer buzzer = {0};
    static APP_SensorManager sensor_manager = {0};

    static bool init = false;
    if (!init) {
        DRV_LedPwm_Init(&led, &htim2,TIM_CHANNEL_1);
        APP_SensorManager_Init(&sensor_manager, &hadc1, 100);
        DRV_Buzzer_Init(&buzzer, Board_Port(BOARD_SIG_BUZZER), Board_PinOf(BOARD_SIG_BUZZER), BOARD_BUZZER_ON_STATE);
        DRV_Button_Init(&button1, Board_Port(BOARD_SIG_KEY_MODE), Board_PinOf(BOARD_SIG_KEY_MODE),
                        BOARD_KEY_PRESSED_STATE, 30u);
        DRV_Button_Init(&button2, Board_Port(BOARD_SIG_KEY_MUTE), Board_PinOf(BOARD_SIG_KEY_MUTE),
                        BOARD_KEY_PRESSED_STATE, 30u);
        APP_Dimmer_Init(&instance, &sensor_manager, &led, &buzzer, &button1, &button2, 100);
        init = true;
    }
    return &instance;
}
