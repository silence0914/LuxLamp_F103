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

/* Printf 用的格式化缓冲区大小（栈上临时开，不做成员）。
 * 超长会被截断（末尾保证 '\0'），返回实际送进环形的字节数。 */
#define BSP_UART_FMT_BUF_SIZE  128u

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

/* 格式化后塞进环形缓冲并启动 DMA，返回实际入队字节数（0 表示失败或截断成空）。
 *
 * 支持：%d %u %x %X %c %s %ld %lu %% 以及 %02d、%5s 这类宽度/补零/左对齐。
 * 不支持：%f / %e / %g —— 工程用 nano.specs，打印浮点会输出 "f" 或乱码，
 *        浮点一律先乘成定点整数再用 %d 打。
 *
 * 注意：非重入、不可在中断里调用（vsnprintf 会用到栈和新库），只在主循环/任务里用。
 *       缓冲区会被下一次调用覆盖，所以它只负责"把当前这条发出去"，不做缓存。 */
uint32_t BSP_Usart_Printf(BSP_Usart* this, const char* fmt, ...);

#endif //ENVMETER_F103_USART_H
