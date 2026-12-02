//
// Created by wangm on 2026/12/2.
//

#include <stdint.h>

#include "bsp_usart.h"
#include "stm32f1xx_hal.h"
#include "usart.h"
#include "single_instance.h"

int __io_putchar(int ch) {
    uint8_t c = (uint8_t) ch;
    BSP_Usart* usart = BSP_Usart_GetInstance();
    BSP_Usart_SendData(usart, &c, 1);
    return ch;                             /* 必须原样返回，返回 EOF 会中断输出 */
}
