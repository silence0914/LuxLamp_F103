//
// Created by wangm on 2026/12/1.
//

#ifndef LUXLAMP_F103_APP_SENSOR_MANAGER_H
#define LUXLAMP_F103_APP_SENSOR_MANAGER_H
#include "bsp_adc.h"
#include "timer.h"

#define SENSOR_FILTER_LEN  8
#define SENSOR_IDX_LDR     0    /* Rank1 = ADC_CHANNEL_1 = PA1 光敏   */
#define SENSOR_IDX_POT     1    /* Rank2 = ADC_CHANNEL_2 = PA2 电位器 */

typedef struct APP_SensorManager {
    BSP_Adc bsp_adc;
    BSP_Time time;
    // 滤波所需参数;
    uint16_t hist[BOARD_ADC_CHANNEL_COUNT][SENSOR_FILTER_LEN];
    uint32_t hist_sum[BOARD_ADC_CHANNEL_COUNT]; /* 当前窗口内所有值的和 */
    uint8_t hist_pos[BOARD_ADC_CHANNEL_COUNT];  /* 下一个写入位置 */
    uint8_t hist_cnt[BOARD_ADC_CHANNEL_COUNT];  /* 已填入几个（上电初期不足 N） */
} APP_SensorManager;

void APP_SensorManager_Init(APP_SensorManager* this, ADC_HandleTypeDef* hADCx, uint16_t period_ms);
void APP_SensorManager_Update(APP_SensorManager* this); // 根据period 定时手动采集数据;  需要放在 主while循环中;

uint16_t APP_SensorManager_GetPotRaw(APP_SensorManager* this);
uint16_t APP_SensorManager_GetLdrRaw(APP_SensorManager* this);

/* 照度：返回 0~100 的“相对照度”百分比（对数刻度，20% ≈ 一个数量级） */
uint32_t APP_SensorManager_GetIllumination(APP_SensorManager* this);
/* 电位器：返回毫伏 0~3300 */
uint32_t APP_SensorManager_GetPotentiometer(APP_SensorManager* this);

#endif //LUXLAMP_F103_APP_SENSOR_MANAGER_H
