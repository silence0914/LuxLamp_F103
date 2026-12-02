//
// Created by wangm on 2026/12/1.
//

#include "bsp_adc.h"

#include <string.h>

void BSP_Adc_Init(BSP_Adc* this, ADC_HandleTypeDef* hADCx) {
    this->hADCx = hADCx;
    memset(this->channel_value, 0, sizeof(this->channel_value));
}

void BSP_Adc_Start(BSP_Adc* this) { HAL_ADC_Start(this->hADCx); }

void BSP_Adc_StartDma(BSP_Adc* this) {
    HAL_ADC_Start_DMA(this->hADCx, (uint32_t*) this->channel_value,BOARD_ADC_CHANNEL_COUNT);
}

uint32_t BSP_Adc_GetValue(BSP_Adc* this) { return HAL_ADC_GetValue(this->hADCx); }

uint16_t BSP_Adc_GetChannelValueDma(BSP_Adc* this, uint16_t index) { return this->channel_value[index - 1]; }
