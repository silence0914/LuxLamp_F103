//
// app_convert.h —— ADC 码 → 物理量 的纯换算工具
//
// 这一层没有状态、不碰 HAL、不需要任何外设句柄：
// 吃一个 uint16_t 的 ADC 码，吐一个物理量。
// 好处是可以拿到 PC 上用 gcc 单独编译，先把表格算对再上板。
//
// 全部整数 + 查表实现，不依赖 %f / libm（nano.specs 下 float 打印不可用）。
//

#ifndef ENVMETER_F103_APP_CONVERT_H
#define ENVMETER_F103_APP_CONVERT_H

#include <stdint.h>
#include <stdbool.h>

/* ==================================================================
 * 一、电路参数（换模块 / 换分压电阻只改这里）
 * ================================================================== */

#define CONV_ADC_FULL_SCALE    4095u    /* 12 位满量程 */
#define CONV_ADC_VREF_MV       3300u    /* VDDA = 3.3V */
#define CONV_DIV_RFIX_OHM      10000u   /* 模块上的固定分压电阻，丝印 103 */

/* 传感器接在分压的哪一侧：
 *   1 = 接 GND 侧（固定电阻在上，VCC—Rfix—节点—传感器—GND）
 *   0 = 接 VCC 侧（传感器在上，VCC—传感器—节点—Rfix—GND）
 *
 * 判断方法：遮住光敏 / 捏住热敏（电阻变大），看 ADC 码往哪边走。
 *   码变大 → 传感器在 GND 侧 → 填 1
 *   码变小 → 传感器在 VCC 侧 → 填 0
 * 填错了现象很直观：温度会随加热而下降，照度会随变暗而上升。
 */
#define CONV_NTC_ON_LOW_SIDE   1
#define CONV_LDR_ON_LOW_SIDE   1

/* ==================================================================
 * 二、对外接口
 * ================================================================== */

/* ADC 码 → 电压（毫伏），0 ~ 3300 */
uint32_t Conv_AdcToMillivolt(uint16_t adc);

/* ADC 码 → 分压节点上传感器的等效电阻（欧姆）。
 * on_low_side 传 CONV_NTC_ON_LOW_SIDE 之类的方向标志。
 * adc = 0 返回 0；adc 满量程返回 UINT32_MAX（电阻无穷大），调用方自己夹紧。 */
uint32_t Conv_AdcToResistanceOhm(uint16_t adc, bool on_low_side);

/* ADC 码 → 温度 ×10（单位 0.1°C），246 表示 24.6°C，可以为负。
 * 基于 NTC 10k / B3950 查表 + 线性插值，超出表范围时夹在两端。 */
int32_t Conv_AdcToTemperature10(uint16_t adc);

/* ADC 码 → 相对照度 0~100（对数刻度，20% ≈ 一个数量级），不是真实 lux */
uint32_t Conv_AdcToLightPercent(uint16_t adc);

/* ADC 码 → 照度 lux×10，1234 表示 123.4 lux。
 * 精度受 LDR 离散性和 γ 假设限制，只适合"大概量级"。 */
uint32_t Conv_AdcToLux10(uint16_t adc);

/* 0.1°C 定点数 → "24.6" / "-3.2"，返回 buf。
 * 避开 nano.specs 不支持 %f 的限制。 */
const char* Conv_Temp10ToStr(int32_t t10, char* buf, uint32_t buf_size);

#endif //ENVMETER_F103_APP_CONVERT_H
