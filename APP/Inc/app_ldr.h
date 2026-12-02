//
// Created by wangm on 2026/12/2.
//

#ifndef LUXLAMP_F103_APP_LDR_H
#define LUXLAMP_F103_APP_LDR_H
#include <stdint.h>

/* ==================================================================
 * 一、电路参数（换模块 / 换分压电阻只改这里）
 * ================================================================== */

#define APP_LDR_ADC_FULL_SCALE    4095u    /* 12 位满量程 */
#define APP_LDR_ADC_VREF_MV       3300u    /* VDDA = 3.3V */
#define APP_LDR_LDR_RFIX_OHM      10000u   /* 分压里的固定电阻，丝印 103 */

/* 光敏接在分压的哪一侧：
 *   1 = GND 侧（VCC—Rfix—节点—光敏—GND）：遮光时光敏变大，ADC 码变大
 *   0 = VCC 侧（VCC—光敏—节点—Rfix—GND）：遮光时 ADC 码变小
 * 判断方法：用手遮住光敏，看 ADC 码往哪边走。
 * 填错了现象很直观：越遮越"亮"。
 */
#define APP_LDR_ON_LOW_SIDE   1

/* ==================================================================
 * 二、对外接口
 * ================================================================== */

/* ADC 码 → 电压（毫伏），0 ~ 3300 */
uint32_t APP_Ldr_AdcToMillivolt(uint16_t adc);

/* ADC 码 → 光敏电阻等效阻值（欧姆）。
 * adc = 0 返回 0；adc 满量程返回 UINT32_MAX（视为断路），调用方自己夹紧。 */
uint32_t APP_Ldr_AdcToLdrOhm(uint16_t adc);

/* ADC 码 → 相对照度 0~100（对数刻度，20% ≈ 一个数量级），不是真实 lux。
 * 标定：0.1 lux→0%，1→20%，10→40%，100→60%，1000→80%，10000→100% */
uint32_t APP_Ldr_AdcToLightPercent(uint16_t adc);

/* ADC 码 → 照度 lux×10，1234 表示 123.4 lux。
 * 精度受光敏离散性和 γ 假设限制，只适合"大概量级"。 */
uint32_t APP_Ldr_AdcToLux10(uint16_t adc);

#endif //LUXLAMP_F103_APP_LDR_H
