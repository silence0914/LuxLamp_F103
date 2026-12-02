//
// Created by wangm on 2026/11/28.
//

#include "../Inc/drv_oled.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#define TIMEOUT 40u
#define CMD_BUF_SIZE 32

static const uint8_t s_font5x7[95 * 5] = {
    /*  空格 ! " # $  */
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x5F, 0x00, 0x00, 0x00, 0x07, 0x00, 0x07, 0x00,
    0x14, 0x7F, 0x14, 0x7F, 0x14, 0x24, 0x2A, 0x7F, 0x2A, 0x12,
    /*  % & ' ( )  */
    0x23, 0x13, 0x08, 0x64, 0x62, 0x36, 0x49, 0x55, 0x22, 0x50, 0x00, 0x05, 0x03, 0x00, 0x00,
    0x00, 0x1C, 0x22, 0x41, 0x00, 0x00, 0x41, 0x22, 0x1C, 0x00,
    /*  * + , - .  */
    0x14, 0x08, 0x3E, 0x08, 0x14, 0x08, 0x08, 0x3E, 0x08, 0x08, 0x00, 0x50, 0x30, 0x00, 0x00,
    0x08, 0x08, 0x08, 0x08, 0x08, 0x00, 0x60, 0x60, 0x00, 0x00,
    /*  / 0 1 2 3  */
    0x20, 0x10, 0x08, 0x04, 0x02, 0x3E, 0x51, 0x49, 0x45, 0x3E, 0x00, 0x42, 0x7F, 0x40, 0x00,
    0x42, 0x61, 0x51, 0x49, 0x46, 0x21, 0x41, 0x45, 0x4B, 0x31,
    /*  4 5 6 7 8  */
    0x18, 0x14, 0x12, 0x7F, 0x10, 0x27, 0x45, 0x45, 0x45, 0x39, 0x3C, 0x4A, 0x49, 0x49, 0x30,
    0x01, 0x71, 0x09, 0x05, 0x03, 0x36, 0x49, 0x49, 0x49, 0x36,
    /*  9 : ; < =  */
    0x06, 0x49, 0x49, 0x29, 0x1E, 0x00, 0x36, 0x36, 0x00, 0x00, 0x00, 0x56, 0x36, 0x00, 0x00,
    0x08, 0x14, 0x22, 0x41, 0x00, 0x14, 0x14, 0x14, 0x14, 0x14,
    /*  > ? @ A B  */
    0x00, 0x41, 0x22, 0x14, 0x08, 0x02, 0x01, 0x51, 0x09, 0x06, 0x32, 0x49, 0x79, 0x41, 0x3E,
    0x7E, 0x11, 0x11, 0x11, 0x7E, 0x7F, 0x49, 0x49, 0x49, 0x36,
    /*  C D E F G  */
    0x3E, 0x41, 0x41, 0x41, 0x22, 0x7F, 0x41, 0x41, 0x22, 0x1C, 0x7F, 0x49, 0x49, 0x49, 0x41,
    0x7F, 0x09, 0x09, 0x09, 0x01, 0x3E, 0x41, 0x49, 0x49, 0x7A,
    /*  H I J K L  */
    0x7F, 0x08, 0x08, 0x08, 0x7F, 0x00, 0x41, 0x7F, 0x41, 0x00, 0x20, 0x40, 0x41, 0x3F, 0x01,
    0x7F, 0x08, 0x14, 0x22, 0x41, 0x7F, 0x40, 0x40, 0x40, 0x40,
    /*  M N O P Q  */
    0x7F, 0x02, 0x0C, 0x02, 0x7F, 0x7F, 0x04, 0x08, 0x10, 0x7F, 0x3E, 0x41, 0x41, 0x41, 0x3E,
    0x7F, 0x09, 0x09, 0x09, 0x06, 0x3E, 0x41, 0x51, 0x21, 0x5E,
    /*  R S T U V  */
    0x7F, 0x09, 0x19, 0x29, 0x46, 0x46, 0x49, 0x49, 0x49, 0x31, 0x01, 0x01, 0x7F, 0x01, 0x01,
    0x3F, 0x40, 0x40, 0x40, 0x3F, 0x1F, 0x20, 0x40, 0x20, 0x1F,
    /*  W X Y Z [  */
    0x3F, 0x40, 0x38, 0x40, 0x3F, 0x63, 0x14, 0x08, 0x14, 0x63, 0x07, 0x08, 0x70, 0x08, 0x07,
    0x61, 0x51, 0x49, 0x45, 0x43, 0x00, 0x7F, 0x41, 0x41, 0x00,
    /*  \ ] ^ _ `  */
    0x02, 0x04, 0x08, 0x10, 0x20, 0x00, 0x41, 0x41, 0x7F, 0x00, 0x04, 0x02, 0x01, 0x02, 0x04,
    0x40, 0x40, 0x40, 0x40, 0x40, 0x00, 0x01, 0x02, 0x04, 0x00,
    /*  a b c d e  */
    0x20, 0x54, 0x54, 0x54, 0x78, 0x7F, 0x48, 0x44, 0x44, 0x38, 0x38, 0x44, 0x44, 0x44, 0x20,
    0x38, 0x44, 0x44, 0x48, 0x7F, 0x38, 0x54, 0x54, 0x54, 0x18,
    /*  f g h i j  */
    0x08, 0x7E, 0x09, 0x01, 0x02, 0x0C, 0x52, 0x52, 0x52, 0x3E, 0x7F, 0x08, 0x04, 0x04, 0x78,
    0x00, 0x44, 0x7D, 0x40, 0x00, 0x20, 0x40, 0x44, 0x3D, 0x00,
    /*  k l m n o  */
    0x7F, 0x10, 0x28, 0x44, 0x00, 0x00, 0x41, 0x7F, 0x40, 0x00, 0x7C, 0x04, 0x18, 0x04, 0x78,
    0x7C, 0x08, 0x04, 0x04, 0x78, 0x38, 0x44, 0x44, 0x44, 0x38,
    /*  p q r s t  */
    0x7C, 0x14, 0x14, 0x14, 0x08, 0x08, 0x14, 0x14, 0x18, 0x7C, 0x7C, 0x08, 0x04, 0x04, 0x08,
    0x48, 0x54, 0x54, 0x54, 0x20, 0x04, 0x3F, 0x44, 0x40, 0x20,
    /*  u v w x y  */
    0x3C, 0x40, 0x40, 0x20, 0x7C, 0x1C, 0x20, 0x40, 0x20, 0x1C, 0x3C, 0x40, 0x30, 0x40, 0x3C,
    0x44, 0x28, 0x10, 0x28, 0x44, 0x0C, 0x50, 0x50, 0x50, 0x3C,
    /*  z { | } ~  */
    0x44, 0x64, 0x54, 0x4C, 0x44, 0x00, 0x08, 0x36, 0x41, 0x00, 0x00, 0x00, 0x7F, 0x00, 0x00,
    0x00, 0x41, 0x36, 0x08, 0x00, 0x08, 0x08, 0x2A, 0x1C, 0x08,
};

static const uint8_t* Font5x7(char ch) {
    uint8_t c = (uint8_t) ch;
    if (c < 0x20u || c > 0x7Eu) c = (uint8_t) '?';
    return &s_font5x7[(uint16_t) (c - 0x20u) * 5u];
}

static HAL_StatusTypeDef Oled_Cmd(DRV_Oled* this, const uint8_t* cmd, uint16_t n) {
    uint8_t buf[1 + CMD_BUF_SIZE];
    if (n > CMD_BUF_SIZE) return HAL_ERROR;
    buf[0] = 0x00; /* 控制字节：后面全是命令 */
    memcpy(&buf[1], cmd, n);
    return DRV_Oled_TransmitData(this, buf, n + 1,TIMEOUT);
}

static HAL_StatusTypeDef Oled_SetPos(DRV_Oled* this, uint8_t page, uint8_t col) {
    uint8_t c[3];
    c[0] = (uint8_t) (0xB0u | (page & 0x07u));       /* 选页 */
    c[1] = (uint8_t) (col & 0x0Fu);                  /* 列低 4 位 */
    c[2] = (uint8_t) (0x10u | ((col >> 4) & 0x0Fu)); /* 列高 4 位 */
    return Oled_Cmd(this, c, 3);
}

HAL_StatusTypeDef DRV_Oled_DrawFrame(DRV_Oled* this) {
    HAL_StatusTypeDef st;
    for (int i = 0; i < OLED_PAGE_SIZE; ++i) {
        st = Oled_SetPos(this, (uint8_t) i, 0);
        if (st != HAL_OK) return st;
        /* arm[i] 第 0 字节就是 0x40，整页 128 列一次发完 */
        st = DRV_Oled_TransmitData(this, this->arm[i], OLED_PAGE_WIDTH + 1, TIMEOUT);
        if (st != HAL_OK) return st;
    }
    return HAL_OK;
}

HAL_StatusTypeDef DRV_Oled_DrawFrameRow(DRV_Oled* this, uint8_t row) {
    /* row 与 DRV_Oled_Printf 的 row 同义：0 起算的页号，不要再减 1 */
    if (row >= OLED_PAGE_SIZE) return HAL_ERROR;

    HAL_StatusTypeDef st = Oled_SetPos(this, row, 0);
    if (st != HAL_OK) return st;
    return DRV_Oled_TransmitData(this, this->arm[row],OLED_PAGE_WIDTH + 1, TIMEOUT);
}

HAL_StatusTypeDef DRV_Oled_Init(DRV_Oled* this, I2C_HandleTypeDef* hi2c, uint8_t address) {
    static const uint8_t ssd1306_init_seq[] = {
        0x00,       /* 控制字节：后面全是命令 */
        0xAE,       /* 关显示 —— 必须先关，改配置才生效 */
        0xD5, 0x80, /* 时钟分频 / 振荡频率 */
        0xA8, 0x3F, /* 多路复用比 = 64 行（0x3F = 63） */
        0xD3, 0x00, /* 显示偏移 = 0 */
        0x40,       /* 起始行 = 0 */
        0x8D, 0x14, /* 电荷泵开 —— 3.3V 供电的关键，漏了必黑屏 */
        0x20, 0x02, /* 页寻址模式：Oled_SetPos 用的是 0xB0/列地址命令 */
        0xA1,       /* 段重映射（左右方向） */
        0xC8,       /* COM 反向扫描（上下方向） */
        0xDA, 0x12, /* COM 引脚：交替配置，不左右反 */
        0x81, 0xCF, /* 对比度 0xCF */
        0xD9, 0xF1, /* 预充电周期 */
        0xDB, 0x40, /* VCOMH 取消电压 */
        0xA4,       /* 显示内容跟随 RAM（不是全亮） */
        0xA6,       /* 正常显示（非反白） */
        0x2E,       /* 关滚动 */
        0xAF        /* 开显示 */
    };
    HAL_StatusTypeDef st;
    BSP_I2c_Init(&this->i2c, hi2c, address);
    if (this->i2c.hi2c == NULL) return HAL_ERROR;

    /* 先确认屏在线，不在线直接返回，别让后面那一串命令白等超时 */
    if (BSP_I2c_IsDeviceReady(&this->i2c, 2, TIMEOUT) != HAL_OK) {
        return HAL_ERROR;
    }

    st = DRV_Oled_TransmitData(this, (uint8_t*) ssd1306_init_seq,
                               (uint16_t) sizeof(ssd1306_init_seq), TIMEOUT);
    if (st != HAL_OK) return st;

    /* 显存必须清零：arm 是结构体成员，不清就是随机内容（上电花屏） */
    memset(this->arm, 0, sizeof(this->arm));
    for (int i = 0; i < OLED_PAGE_SIZE; ++i) {
        this->arm[i][0] = 0x40;
    }

    HAL_Delay(100); /* 等电荷泵稳定，漏掉极易花屏 */
    return DRV_Oled_DrawFrame(this);
}

HAL_StatusTypeDef DRV_Oled_TransmitData(DRV_Oled* this, uint8_t* data, uint16_t size, uint32_t timeout) {
    if (this->i2c.hi2c == NULL) return HAL_ERROR;
    HAL_StatusTypeDef st = BSP_I2c_Master_Transmit(&this->i2c, data, size, timeout);
    if (st != HAL_OK) { BSP_I2c_Reset(&this->i2c); }
    return st;
}

HAL_StatusTypeDef DRV_Oled_ReceiveData(DRV_Oled* this, uint8_t* data, uint16_t size, uint32_t timeout) {
    if (this->i2c.hi2c == NULL) return HAL_ERROR;
    return BSP_I2c_Master_Receive(&this->i2c, data, size, timeout);
}

void DRV_Oled_Clear(DRV_Oled* this) {
    DRV_Oled_ClearBuf(this); /* 只清显存；要生效还得调 DRV_Oled_DrawFrame */
}

/* ========================= 文字显示：只改显存 arm[] ========================= */

void DRV_Oled_ClearBuf(DRV_Oled* this) {
    for (int p = 0; p < OLED_PAGE_SIZE; ++p) {
        memset(&this->arm[p][1], 0, OLED_PAGE_WIDTH);
    }
}

void DRV_Oled_SetPixel(DRV_Oled* this, uint8_t x, uint8_t y, bool on) {
    uint8_t* cell;
    uint8_t mask;

    if (x >= OLED_PAGE_WIDTH || y >= OLED_HEIGHT) return;

    cell = &this->arm[y >> 3][1 + x];
    mask = (uint8_t) (1u << (y & 0x07u));
    if (on) *cell |= mask;
    else *cell &= (uint8_t) ~mask;
}

void DRV_Oled_FillRect(DRV_Oled* this, uint8_t x, uint8_t y, uint8_t w, uint8_t h, bool on) {
    /* 用 uint16 循环，避免 x + i 超过 255 后回绕 */
    for (uint16_t j = 0; j < h; ++j) {
        for (uint16_t i = 0; i < w; ++i) {
            DRV_Oled_SetPixel(this, (uint8_t) (x + i), (uint8_t) (y + j), on);
        }
    }
}

void DRV_Oled_DrawChar(DRV_Oled* this, uint8_t x, uint8_t y, char ch) {
    const uint8_t* g = Font5x7(ch);

    /* 1) 先把这个 6×8 格子清 0。
     *    少了这步，SetPixel 是按位或，新字会叠在旧字上 —— 就是"数字攒成一坨"的原因 */
    DRV_Oled_FillRect(this, x, y, 6u, 8u, false);

    /* 2) 再画字形（只处理为 1 的位） */
    for (uint8_t k = 0; k < 5u; ++k) {
        for (uint8_t b = 0; b < 7u; ++b) {
            if (g[k] & (uint8_t) (1u << b)) {
                DRV_Oled_SetPixel(this, (uint8_t) (x + k), (uint8_t) (y + b), true);
            }
        }
    }
    /* 第 6 列故意不画，当字间距（已在上面被清掉） */
}

uint8_t DRV_Oled_DrawString(DRV_Oled* this, uint8_t x, uint8_t y, const char* s) {
    while (*s != '\0') {
        if ((uint16_t) x + 6u > OLED_PAGE_WIDTH) { break; } /* 放不下就停，不越界 */
        DRV_Oled_DrawChar(this, x, y, *s++);
        x = (uint8_t) (x + 6u);
    }
    return x;
}

void DRV_Oled_Printf(DRV_Oled* this, uint8_t row, const char* fmt, ...) {
    char line[OLED_TEXT_COLS + 1];
    va_list ap;
    int len, i;

    if (row >= OLED_PAGE_SIZE) return;

    va_start(ap, fmt);
    len = vsnprintf(line, sizeof(line), fmt, ap);
    va_end(ap);
    if (len < 0) return;
    if (len > OLED_TEXT_COLS) len = OLED_TEXT_COLS;

    for (i = len; i < OLED_TEXT_COLS; ++i) line[i] = ' ';
    line[OLED_TEXT_COLS] = '\0';

    /* 整行先擦一遍：双保险。字符不透明后补空格已经能擦，但这一行只花 1024 次位操作，
     * 换来"整行长度变化一定干净"，值 */
    DRV_Oled_FillRect(this, 0, (uint8_t) (row * OLED_PAGE_HEIGHT), OLED_PAGE_WIDTH, OLED_PAGE_HEIGHT, false);

    DRV_Oled_DrawString(this, 0, (uint8_t) (row * OLED_PAGE_HEIGHT), line);
}

void DRV_Oled_DrawCharBig(DRV_Oled* this, uint8_t x, uint8_t y, char ch) {
    const uint8_t* g = Font5x7(ch);

    /* 同样先清 12×16 的格子，否则大字也会叠成一坨 */
    DRV_Oled_FillRect(this, x, y, 12u, 16u, false);

    for (uint8_t k = 0; k < 5u; ++k) {
        for (uint8_t b = 0; b < 7u; ++b) {
            uint8_t px, py;
            if ((g[k] & (uint8_t) (1u << b)) == 0) continue;

            px = (uint8_t) (x + k * 2u);
            py = (uint8_t) (y + b * 2u);
            /* 1 个点放大成 2x2 */
            DRV_Oled_SetPixel(this, px, py, true);
            DRV_Oled_SetPixel(this, (uint8_t) (px + 1u), py, true);
            DRV_Oled_SetPixel(this, px, (uint8_t) (py + 1u), true);
            DRV_Oled_SetPixel(this, (uint8_t) (px + 1u), (uint8_t) (py + 1u), true);
        }
    }
}

void DRV_Oled_DrawStringBig(DRV_Oled* this, uint8_t x, uint8_t y, const char* s) {
    while (*s != '\0') {
        if ((uint16_t) x + 12u > OLED_PAGE_WIDTH) return;
        DRV_Oled_DrawCharBig(this, x, y, *s++);
        x = (uint8_t) (x + 12u);
    }
}

void DRV_Oled_PrintfBig(DRV_Oled* this, uint8_t page, const char* fmt, ...) {
    char line[OLED_BIG_COLS + 1];
    va_list ap;
    int len, i;

    if ((uint16_t) page + 1u >= OLED_PAGE_SIZE) return; /* 需要连续两页 */

    va_start(ap, fmt);
    len = vsnprintf(line, sizeof(line), fmt, ap);
    va_end(ap);
    if (len < 0) return;
    if (len > OLED_BIG_COLS) len = OLED_BIG_COLS;

    for (i = len; i < OLED_BIG_COLS; ++i) line[i] = ' ';
    line[OLED_BIG_COLS] = '\0';

    /* 先擦两页高度，再画 */
    DRV_Oled_FillRect(this, 0, (uint8_t) (page * OLED_PAGE_HEIGHT), OLED_PAGE_WIDTH,
                      (uint8_t) (OLED_PAGE_HEIGHT * 2u), false);

    DRV_Oled_DrawStringBig(this, 0, (uint8_t) (page * OLED_PAGE_HEIGHT), line);
}
