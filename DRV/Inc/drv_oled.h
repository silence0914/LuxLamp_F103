//
// Created by wangm on 2026/11/28.
//

#ifndef ENVMETER_F103_DRV_Oled_H
#define ENVMETER_F103_DRV_Oled_H
#include <stdbool.h>
#include <stdint.h>

#include "stm32f1xx_hal.h"
#include "bsp_i2c.h"

#define OLED_PAGE_HEIGHT 8
#define OLED_PAGE_WIDTH 128
#define OLED_PAGE_SIZE 8
#define OLED_HEIGHT (OLED_PAGE_SIZE * OLED_PAGE_HEIGHT) /* 64 */
#define OLED_TEXT_COLS (OLED_PAGE_WIDTH / 6)            /* 6x8 字体：一行 21 字 */
#define OLED_BIG_COLS (OLED_PAGE_WIDTH / 12)            /* 12x16 放大字体：一行 10 字 */

typedef struct DRV_Oled {
    BSP_I2c i2c;
    uint8_t arm[OLED_PAGE_SIZE][OLED_PAGE_WIDTH + 1]; // 每页的0位放命令 0x40;
} DRV_Oled;

/* 返回 HAL_OK 表示屏在线且初始化成功；屏没插好返回 HAL_ERROR，调用方可以稍后重试 */
HAL_StatusTypeDef DRV_Oled_Init(DRV_Oled* this, I2C_HandleTypeDef* hi2c, uint8_t address);

HAL_StatusTypeDef DRV_Oled_TransmitData(DRV_Oled* this, uint8_t* data, uint16_t size, uint32_t timeout);
HAL_StatusTypeDef DRV_Oled_ReceiveData(DRV_Oled* this, uint8_t* data, uint16_t size, uint32_t timeout);

/* 把整块显存 arm[] 推到屏上（8 页 × 129 字节）。渲染完调一次即可 */
HAL_StatusTypeDef DRV_Oled_DrawFrame(DRV_Oled* this);
/* row 与 DRV_Oled_Printf 同义：0 起算的页号，合法 0 ~ OLED_PAGE_SIZE-1 */
HAL_StatusTypeDef DRV_Oled_DrawFrameRow(DRV_Oled* this, uint8_t row);

/* ---------------- 显存操作：只改 arm[]，要调 DrawFrame 才真正显示 ---------------- */
void DRV_Oled_ClearBuf(DRV_Oled* this);                                /* 只清显存 */
void DRV_Oled_SetPixel(DRV_Oled* this, uint8_t x, uint8_t y, bool on); /* x:0~127 y:0~63 */
/* 矩形填充：on=false 就是"擦除一块"。坐标系和 SetPixel 一致，越界部分自动裁掉 */
void DRV_Oled_FillRect(DRV_Oled* this, uint8_t x, uint8_t y, uint8_t w, uint8_t h, bool on);
void DRV_Oled_DrawChar(DRV_Oled* this, uint8_t x, uint8_t y, char ch); /* 6x8，不透明：先清格子再画 */
// return : 字符结束时  x 的位置;
uint8_t DRV_Oled_DrawString(DRV_Oled* this, uint8_t x, uint8_t y, const char* s);

/* 行式接口：row 0~7，不足 21 字符自动补空格，擦掉上一帧残留（不闪） */
void DRV_Oled_Printf(DRV_Oled* this, uint8_t row, const char* fmt, ...);

/* 2 倍放大（12x16）：page 0~6，占用 page 与 page+1 两页 */
void DRV_Oled_DrawCharBig(DRV_Oled* this, uint8_t x, uint8_t y, char ch);
void DRV_Oled_DrawStringBig(DRV_Oled* this, uint8_t x, uint8_t y, const char* s);
void DRV_Oled_PrintfBig(DRV_Oled* this, uint8_t page, const char* fmt, ...);

void DRV_Oled_Clear(DRV_Oled* this); /* 等价于 ClearBuf，之后仍需 DrawFrame */
#endif //ENVMETER_F103_DRV_Oled_H
