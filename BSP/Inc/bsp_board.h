/*
 * bsp_board.h —— 板级引脚表：这块板子"哪个脚干什么"的唯一描述
 *
 * 设计意图
 *   1. 全项目只有这里允许出现 GPIOA / GPIO_PIN_x 这类字面量。
 *      驱动层（DRV/APP）只认信号名 BOARD_SIG_xxx，换板时不用全项目搜索替换。
 *   2. 用"表"而不是一堆 #define，是为了能被遍历：
 *      自检（两只脚重复）、调试时打印整张表、以后自动生成接线图。
 *   3. 这张表只负责"描述"，不负责"初始化"。
 *      真正的初始化仍由 CubeMX 生成在 main.c / stm32f1xx_hal_msp.c。
 *      → 改引脚时两边必须同步改，否则表和实际硬件会对不上。
 */

#ifndef LUXLAMP_F103_BSP_BOARD_H
#define LUXLAMP_F103_BSP_BOARD_H

#include "stm32f103xb.h"
#include "stm32f1xx_hal.h"

/* ============================================================
 * 一、信号枚举
 *
 * 按"用途"命名，不按引脚命名。顺序不重要，但下面 g_board_pins
 * 用 [BOARD_SIG_xxx] 指定下标，所以顺序改了也不会错位。
 * ============================================================ */
typedef enum {
    BOARD_SIG_LED_PWM = 0, /* PA0   TIM2_CH1，1 kHz PWM 输出 */
    BOARD_SIG_LIGHT_ADC,   /* PA1   ADC1_IN1，光敏模块 AO */
    BOARD_SIG_POT_ADC,     /* PA2   ADC1_IN2，B5K 电位器抽头 */
    BOARD_SIG_KEY_MODE,    /* PB0   EXTI0，模式键，按下接 GND */
    BOARD_SIG_KEY_MUTE,    /* PB1   EXTI1，静音键，按下接 GND */
    BOARD_SIG_BUZZER,      /* PA4   有源蜂鸣器，低电平响 */
    BOARD_SIG_OLED_SCL,    /* PB6   I2C1_SCL */
    BOARD_SIG_OLED_SDA,    /* PB7   I2C1_SDA */
    BOARD_SIG_UART_TX,     /* PA9   USART1_TX → CH340 */
    BOARD_SIG_UART_RX,     /* PA10  USART1_RX ← CH340 */

    BOARD_SIG_COUNT /* 必须永远是最后一个，表的大小靠它 */
} Board_Signal;

/* ============================================================
 * 二、引脚用途
 *
 * 只是给"这张表"加一列语义，便于人读和以后做检查
 * （例如以后可以写 Board_VerifyMode() 核对 PA0 是否真的是 AF_PP）。
 * ============================================================ */
typedef enum {
    BOARD_FUNC_GPIO_OUT = 0, /* 普通推挽输出 */
    BOARD_FUNC_GPIO_IT,      /* 外部中断输入 */
    BOARD_FUNC_AF_PWM,       /* 定时器复用，PWM 输出 */
    BOARD_FUNC_AF_UART,      /* 串口复用 */
    BOARD_FUNC_AF_I2C,       /* I2C 复用（开漏） */
    BOARD_FUNC_ANALOG        /* 模拟输入 */
} Board_Func;

/* ============================================================
 * 三、表项
 *
 * 没有 sig 字段：数组下标就是 Board_Signal，少一个字段就少一处
 * 能写错的地方。代价是 g_board_pins[] 必须按枚举顺序排——
 * 这一点由下面的指定初始化（[BOARD_SIG_xxx] = ...）保证。
 * ============================================================ */
typedef struct {
    GPIO_TypeDef* port;
    uint16_t pin;
    Board_Func func;
    const char* name; /* 调试打印用，建议带上"引脚/外设" */
} Board_PinDef;

/* 表本体在 bsp_board.c 里；这里是声明 */
extern const Board_PinDef g_board_pins[BOARD_SIG_COUNT];

/* ============================================================
 * 四、访问函数（static inline：和宏一样零开销，但有类型检查）
 * ============================================================ */
static inline const Board_PinDef* Board_Def(Board_Signal sig) {
    return &g_board_pins[sig];
}

static inline GPIO_TypeDef* Board_Port(Board_Signal sig) {
    return g_board_pins[sig].port;
}

static inline uint16_t Board_PinOf(Board_Signal sig) {
    return g_board_pins[sig].pin;
}

static inline Board_Func Board_FuncOf(Board_Signal sig) {
    return g_board_pins[sig].func;
}

static inline const char* Board_Name(Board_Signal sig) {
    return g_board_pins[sig].name;
}

/* 信号名 → 枚举（调试/配置表用；找不到返回 BOARD_SIG_COUNT） */
Board_Signal Board_SigFromName(const char* name);

/* ============================================================
 * 五、板级常量
 *
 * 极性、频率、量程这类"这块板特有的数字"集中在这里，
 * 不要散落在各个驱动里，否则改一处忘一处。
 * ============================================================ */
#define BOARD_BUZZER_ON_STATE    GPIO_PIN_RESET /* 有源蜂鸣器低电平触发 */
#define BOARD_KEY_PRESSED_STATE  GPIO_PIN_RESET /* 按键按下接 GND */

#define BOARD_PWM_FREQ_HZ        1000u          /* TIM2: 72MHz/72/1000 */
#define BOARD_PWM_DUTY_MAX       1000u          /* ARR+1，占空比用千分比 0~1000 */

#define BOARD_LIGHT_ADC_CHANNEL  ADC_CHANNEL_1  /* PA1 */
#define BOARD_POT_ADC_CHANNEL    ADC_CHANNEL_2  /* PA2 */
#define BOARD_ADC_CHANNEL_COUNT  2

#define BOARD_OLED_I2C_ADDR_8BIT 0x78u          /* SSD1306 常见地址，7 位 0x3C */
#define BOARD_UART_BAUDRATE      115200u

/* ============================================================
 * 六、自检
 *
 * 在 main() 里调一次（Debug 版本），防止表里两只脚写成同一个：
 *   返回值 0 = 通过；否则返回"出问题的信号 id + 1"（0 留给"通过"）。
 * 只查表和逻辑，不读硬件寄存器。
 * ============================================================ */
int Board_SelfCheck(void);

#endif // LUXLAMP_F103_BSP_BOARD_H
