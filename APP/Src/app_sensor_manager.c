//
// Created by wangm on 2026/12/1.
//

#include "app_sensor_manager.h"
#include "app_ldr.h"
#include "app_potentiometer.h"
#include <string.h>

void SensorPush(APP_SensorManager* this);
uint16_t GetRaw(APP_SensorManager* this, uint8_t index);

void APP_SensorManager_Init(APP_SensorManager* this, ADC_HandleTypeDef* hADCx, uint16_t period_ms) {
    BSP_Adc_Init(&this->bsp_adc, hADCx);
    BSP_Time_Init(&this->time, period_ms);
    memset(this->hist, 0, sizeof(this->hist));
    memset(this->hist_sum, 0, sizeof(this->hist_sum));
    memset(this->hist_pos, 0, sizeof(this->hist_pos));
    memset(this->hist_cnt, 0, sizeof(this->hist_cnt));
}

void APP_SensorManager_Update(APP_SensorManager* this) {
    if (!BSP_Time_PeriodControl(&this->time)) { return; }
    SensorPush(this);
    BSP_Adc_StartDma(&this->bsp_adc);
}

uint16_t APP_SensorManager_GetPotRaw(APP_SensorManager* this) {
    return GetRaw(this,SENSOR_IDX_POT);
}

uint16_t APP_SensorManager_GetLdrRaw(APP_SensorManager* this) {
    return GetRaw(this,SENSOR_IDX_LDR);
}

uint32_t APP_SensorManager_GetIllumination(APP_SensorManager* this) {
    return APP_Ldr_AdcToLightPercent(GetRaw(this, SENSOR_IDX_LDR));
}

uint32_t APP_SensorManager_GetPotentiometer(APP_SensorManager* this) {
    return APP_Pot_AdcToMillivolt(GetRaw(this, SENSOR_IDX_POT));
}


void SensorPush(APP_SensorManager* this) {
    for (uint16_t ch = 0; ch < BOARD_ADC_CHANNEL_COUNT; ++ch) {
        const uint16_t v = this->bsp_adc.channel_value[ch];
        const uint8_t p = this->hist_pos[ch];
        this->hist_sum[ch] -= this->hist[ch][p]; /* 扣掉要覆盖的旧值 */
        this->hist_sum[ch] += v;                 /* 加上新值 */
        this->hist[ch][p] = v;                   /* 存新值 */
        this->hist_pos[ch] = (uint8_t) ((p + 1u) % SENSOR_FILTER_LEN);
        if (this->hist_cnt[ch] < SENSOR_FILTER_LEN) { this->hist_cnt[ch]++; }
    }
}

uint16_t GetRaw(APP_SensorManager* this, uint8_t index) {
    if (index >= BOARD_ADC_CHANNEL_COUNT || this->hist_cnt[index] == 0u) { return 0; }
    return (uint16_t) (this->hist_sum[index] / this->hist_cnt[index]);
}
