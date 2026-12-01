//
// Created by wangm on 2026/11/29.
//

#ifndef ENVMETER_F103_USART_H
#define ENVMETER_F103_USART_H
#include <stdbool.h>
#include <stdint.h>

typedef struct __UART_HandleTypeDef UART_HandleTypeDef;

#define BSP_UART_TX_BUF_SIZE   512u   // 环形缓冲区大小
#define BSP_UART_TX_CHUNK       64u   // DMA数据发送缓冲区大小

typedef struct BSP_Usart {
    UART_HandleTypeDef* huart;

    uint8_t ring[BSP_UART_TX_BUF_SIZE]; // 环形缓冲区;
    volatile uint16_t head;             // 缓冲区头index;
    volatile uint16_t tail;             // 缓冲区尾index;

    uint8_t scratch[BSP_UART_TX_CHUNK]; // DMA 的数据发送缓冲区;  dma从该缓冲区发送数据;
    volatile bool busy;                 // DMA 是否被占用;
    volatile uint32_t dropped;          // 缓冲满时丢弃的字节数，调试用
} BSP_Usart;

void BSP_Usart_Init(BSP_Usart* this, UART_HandleTypeDef* husartx);
void BSP_Usart_Kick(BSP_Usart* this);
uint32_t BSP_Usart_SendData(BSP_Usart* this, uint8_t* data, uint16_t size);
uint32_t BSP_Usart_SendDataStr(BSP_Usart* this, char* str);
uint32_t BSP_Usart_SendDataAndPrefix(BSP_Usart* this, uint8_t* prefix, uint16_t prefix_size, uint8_t* data,
                                     uint16_t size);

#endif //ENVMETER_F103_USART_H
