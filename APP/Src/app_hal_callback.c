//
// Created by wangm on 2026/12/2.
//

#include <stdint.h>
#include <bsp_board.h>

#include "app_dimmer.h"
#include "drv_button.h"
#include "single_instance.h"
#include "bsp_usart.h"

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin) {
    APP_Dimmer* dimmer = APP_Dimmer_GetInstance();
    if (GPIO_Pin == Board_PinOf(BOARD_SIG_KEY_MODE)) {
        DRV_Button_Trigger(dimmer->button1);
    } else if (GPIO_Pin == Board_PinOf(BOARD_SIG_KEY_MUTE)) {
        DRV_Button_Trigger(dimmer->button2);
    }
}


void HAL_UART_TxCpltCallback(UART_HandleTypeDef* huart) {
    BSP_Usart* usart = BSP_Usart_GetInstance();
    if (huart == usart->huart) {
        usart->busy = false;
        BSP_Usart_Kick(usart);
    }
}

void HAL_UART_ErrorCallback(UART_HandleTypeDef* huart) {
    BSP_Usart* usart = BSP_Usart_GetInstance();
    if (huart == usart->huart) {
        usart->busy = false;
        BSP_Usart_Kick(usart);
    }
}

