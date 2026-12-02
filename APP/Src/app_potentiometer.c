//
// app_potentiometer.c —— 电位器 ADC 码 → 电压 / 占空比
//
// 全部整数运算。映射公式：
//     duty = (n − MIN) · 1000 / (MAX − MIN)
// 先夹紧再算，避免拧过头时出现 1001 或整数溢出；
// 中间用 int32 做差，防止 adc 比 MIN 小时无符号回绕成大正数。
//

#include "../Inc/app_potentiometer.h"

uint32_t APP_Pot_AdcToMillivolt(uint16_t adc) {
    /* mV = adc · 3300 / 4095，+4095/2 实现四舍五入 */
    return ((uint32_t) adc * APP_POT_ADC_VREF_MV + APP_POT_ADC_FULL_SCALE / 2u)
           / APP_POT_ADC_FULL_SCALE;
}

static int32_t pot_normalize(uint16_t adc) {
    int32_t n = (int32_t) adc;
#if APP_POT_INVERT
    n = (int32_t) APP_POT_ADC_FULL_SCALE - n;
#endif
    return n;
}

uint32_t APP_Pot_AdcToDuty(uint16_t adc) {
    const int32_t n = pot_normalize(adc);

    if (n <= (int32_t) APP_POT_ADC_MIN) {
        return 0u;
    }
    if (n >= (int32_t) APP_POT_ADC_MAX) {
        return APP_POT_DUTY_MAX;
    }

    const uint32_t span = APP_POT_ADC_MAX - APP_POT_ADC_MIN;
    /* + span/2 做四舍五入 */
    return ((uint32_t) (n - (int32_t) APP_POT_ADC_MIN) * APP_POT_DUTY_MAX
            + span / 2u) / span;
}

uint32_t APP_Pot_AdcToPercent(uint16_t adc) {
    return (APP_Pot_AdcToDuty(adc) + 5u) / 10u;
}
