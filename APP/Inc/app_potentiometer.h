//
// app_potentiometer.h —— 电位器 ADC 码 → 电压 / 占空比
//
// 与 app_dimmer 里光敏那部分同一套路：纯整数、无状态、不碰 HAL、不用 libm，
// 可以单独拿到 PC 上编译验证。
//
// 硬件：5 kΩ 线性电位器，两端接 3.3V / GND，抽头 → PA2（ADC1_IN2，Rank2）。
//       全程分压，所以 ADC 码与实际位置基本线性。
//

#ifndef LUXLAMP_F103_APP_POTENTIOMETER_H
#define LUXLAMP_F103_APP_POTENTIOMETER_H

#include <stdint.h>

/* ==================================================================
 * 一、参数（换电位器 / 改行程只动这里）
 * ================================================================== */

#define APP_POT_ADC_FULL_SCALE   4095u    /* 12 位满量程 */
#define APP_POT_ADC_VREF_MV      3300u    /* VDDA = 3.3V */

/* 有效行程：真电位器拧到底也到不了 0 / 4095，按实测把两端收一点，
 * 免得"最后几十个码没反应"。改之前先打印原始 ADC 看实际范围。 */
#define APP_POT_ADC_MIN          0u
#define APP_POT_ADC_MAX          4095u

/* 拧的方向反了改 1（等价于把电位器两端的两根线对调） */
#define APP_POT_INVERT           0

/* 占空比满刻度：对应 TIM2 ARR = 999，结果可直接写 CCR */
#define APP_POT_DUTY_MAX         1000u

/* ==================================================================
 * 二、对外接口
 * ================================================================== */

/* ADC 码 → 电压（毫伏），0 ~ 3300 */
uint32_t APP_Pot_AdcToMillivolt(uint16_t adc);

/* ADC 码 → 占空比 0~1000（线性映射、四舍五入、越界夹紧） */
uint32_t APP_Pot_AdcToDuty(uint16_t adc);

/* ADC 码 → 0~100 百分比，仅用于显示 */
uint32_t APP_Pot_AdcToPercent(uint16_t adc);

#endif //LUXLAMP_F103_APP_POTENTIOMETER_H
