/*
 * bsp_board.c —— 板级引脚表本体
 *
 * 这个文件只有三件事：
 *   1. 把 bsp_board.h 里的 Board_Signal 逐个落到真实引脚上；
 *   2. 按名字反查枚举（调试/配置用）；
 *   3. 自检：确认没有两只信号抢同一只脚。
 *
 * 加一条新信号 = 头文件枚举加一行 + 这里表里加一行。
 * 顺序随意，[BOARD_SIG_xxx] = 的下标会自己对齐。
 */

#include "bsp_board.h"
#include <string.h>

/* ============================================================
 * 表本体：板子"长什么样"的唯一真相
 *
 * 最后一列 name 建议写成 "信号/引脚/外设"，出问题时看串口打印
 * 一眼就能对上原理图。
 * ============================================================ */
const Board_PinDef g_board_pins[BOARD_SIG_COUNT] = {
    [BOARD_SIG_LED_PWM]   = {GPIOA, GPIO_PIN_0,  BOARD_FUNC_AF_PWM,   "LED_PWM / PA0 / TIM2_CH1"},
    [BOARD_SIG_LIGHT_ADC] = {GPIOA, GPIO_PIN_1,  BOARD_FUNC_ANALOG,   "LIGHT   / PA1 / ADC1_IN1"},
    [BOARD_SIG_POT_ADC]   = {GPIOA, GPIO_PIN_2,  BOARD_FUNC_ANALOG,   "POT     / PA2 / ADC1_IN2"},
    [BOARD_SIG_KEY_MODE]  = {GPIOB, GPIO_PIN_0,  BOARD_FUNC_GPIO_IT,  "KEY_MODE/ PB0 / EXTI0"},
    [BOARD_SIG_KEY_LEVEL] = {GPIOB, GPIO_PIN_1,  BOARD_FUNC_GPIO_IT,  "KEY_LV  / PB1 / EXTI1"},
    [BOARD_SIG_BUZZER]    = {GPIOA, GPIO_PIN_4,  BOARD_FUNC_GPIO_OUT, "BUZZER  / PA4 / GPIO_OUT"},
    [BOARD_SIG_OLED_SCL]  = {GPIOB, GPIO_PIN_6,  BOARD_FUNC_AF_I2C,   "OLED_SCL/ PB6 / I2C1_SCL"},
    [BOARD_SIG_OLED_SDA]  = {GPIOB, GPIO_PIN_7,  BOARD_FUNC_AF_I2C,   "OLED_SDA/ PB7 / I2C1_SDA"},
    [BOARD_SIG_UART_TX]   = {GPIOA, GPIO_PIN_9,  BOARD_FUNC_AF_UART,  "UART_TX / PA9 / USART1_TX"},
    [BOARD_SIG_UART_RX]   = {GPIOA, GPIO_PIN_10, BOARD_FUNC_AF_UART,  "UART_RX / PA10/ USART1_RX"},
};

/* ============================================================
 * 按名字反查
 *
 * 主要给"配置表/调试命令"用，例如串口收到 "LED_PWM" 时找出对应脚。
 * 名字匹配用 prefix 比较即可，允许传入 "LED_PWM / PA0 ..." 全串。
 * ============================================================ */
Board_Signal Board_SigFromName(const char *name) {
    if (name == NULL) {
        return BOARD_SIG_COUNT;
    }
    for (int i = 0; i < (int) BOARD_SIG_COUNT; i++) {
        size_t n = strcspn(g_board_pins[i].name, " /");  /* 取第一段直到空格或斜杠 */
        if (strncmp(name, g_board_pins[i].name, n) == 0) {
            return (Board_Signal) i;
        }
    }
    return BOARD_SIG_COUNT;
}

/* ============================================================
 * 自检
 *
 * 返回 0 = 通过；否则返回第一个有问题信号的 (id + 1)。
 * 在 main() 初始化完 HAL 之后调一次，Debug 版构建里有用；
 * Release 版可以直接不调，函数本身很便宜。
 *
 * 检查两项：
 *   - port 非空、pin 非 0（漏填表项会命中这里）；
 *   - 与前面所有项没有引脚重叠（按位与，兼容 pin 是多个位的写法）。
 * ============================================================ */
int Board_SelfCheck(void) {
    for (int i = 0; i < (int) BOARD_SIG_COUNT; i++) {
        const Board_PinDef *a = &g_board_pins[i];
        if (a->port == NULL || a->pin == 0u) {
            return i + 1;
        }
        for (int j = 0; j < i; j++) {
            const Board_PinDef *b = &g_board_pins[j];
            if (a->port == b->port && (a->pin & b->pin) != 0u) {
                return i + 1;
            }
        }
    }
    return 0;
}
