//
// Created by wangm on 2026/11/29.
//
#include "stm32f1xx_hal.h"
#include "bsp_usart.h"
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#define TIMEOUT 0xff

void BSP_Usart_Init(BSP_Usart* this, UART_HandleTypeDef* husartx) {
    this->huart = husartx;
}

void BSP_Usart_Kick(BSP_Usart* this) {
    if (this->busy || this->head == this->tail) { return; }

    // 将环形缓冲区的资源塞入DMA buf;
    uint32_t n = 0;
    while (n < BSP_UART_TX_CHUNK && this->tail != this->head) {
        this->scratch[n++] = this->ring[this->tail];
        this->tail = (uint16_t) ((this->tail + 1u) % BSP_UART_TX_BUF_SIZE);
    }

    // 启动DMA;
    this->busy = true;
    if (HAL_UART_Transmit_DMA(this->huart, this->scratch, (uint16_t) n) != HAL_OK) {
        this->busy = false;
        this->dropped += n;
    }
}

uint32_t BSP_Usart_SendData(BSP_Usart* this, uint8_t* data, uint16_t size) {
    uint32_t put = 0;
    // 将需要发送的资源塞入环形缓冲区;
    while (put < size) {
        const uint16_t next = (uint16_t) ((this->head + 1u) % BSP_UART_TX_BUF_SIZE); // 找到下一个字符的位置;
        // 下一个字符追上了tail, 说明buf满了;  剩余的丢掉;
        if (next == this->tail) { break; }
        this->ring[this->head] = data[put++];
        this->head = next;
    }
    this->dropped += (size - put);

    BSP_Usart_Kick(this);

    return put;
}

uint32_t BSP_Usart_SendDataStr(BSP_Usart* this, char* str) {
    uint32_t len = 0;
    while (str[len] != '\0') { len++; }
    return BSP_Usart_SendData(this, (uint8_t*) str, len);
}

uint32_t BSP_Usart_SendDataAndPrefix(BSP_Usart* this, uint8_t* prefix, uint16_t prefix_size, uint8_t* data,
                                     uint16_t size) {
    uint8_t buf[128] = {0};
    if (prefix_size > 127) {
        memcpy(buf, prefix, 127);
        buf[127] = '\0';
        return BSP_Usart_SendData(this, buf, 128);
    }

    uint8_t n = prefix_size;
    memcpy(buf, prefix, prefix_size);
    if (128 - prefix_size - 1 > size) {
        memcpy(&buf[prefix_size], data, size);
        n += size;
        buf[n] = '\n';
        n++;
    } else {
        memcpy(&buf[prefix_size], data, 128 - prefix_size - 1);
        n = 128;
        buf[127] = '\n';
    }
    return BSP_Usart_SendData(this, buf, n);
}

uint32_t BSP_Usart_Printf(BSP_Usart* this, const char* fmt, ...) {
    if (this == NULL || fmt == NULL) { return 0u; }

    /* 临时缓冲：和本文件里 SendDataAndPrefix 的 buf[128] 一个思路。
     * 不用成员变量，省 128 B 常驻 RAM；每次调用各自一份，多实例/嵌套调用也互不影响。 */
    char buf[BSP_UART_FMT_BUF_SIZE];

    va_list args;
    va_start(args, fmt);
    const int n = vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);

    /* vsnprintf 出错（编码问题等）时 n < 0 */
    if (n < 0) { return 0u; }

    /* n 是"本该写多少个字符"，超过缓冲区说明被截断了，
     * 实际可发送的是 sizeof - 1（vsnprintf 保证末尾 '\0'）。 */
    const uint32_t len = ((uint32_t) n < sizeof(buf))
                         ? (uint32_t) n
                         : (uint32_t) sizeof(buf) - 1u;

    if (len == 0u) { return 0u; }

    return BSP_Usart_SendData(this, (uint8_t*) buf, (uint16_t) len);
}
