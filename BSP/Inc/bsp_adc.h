//
// Created by wangm on 2026/12/1.
//

#ifndef LUXLAMP_F103_BSP_ADC_H
#define LUXLAMP_F103_BSP_ADC_H
#include "bsp_board.h"

typedef struct BSP_Adc {
    ADC_HandleTypeDef* hADCx;
    uint16_t channel_value[BOARD_ADC_CHANNEL_COUNT]; // dma缓冲区
} BSP_Adc;


void BSP_Adc_Init(BSP_Adc* this, ADC_HandleTypeDef* hADCx);
void BSP_Adc_Start(BSP_Adc* this);
uint32_t BSP_Adc_GetValue(BSP_Adc* this);
void BSP_Adc_StartDma(BSP_Adc* this);
uint16_t BSP_Adc_GetChannelValueDma(BSP_Adc* this, uint16_t index);

#endif //LUXLAMP_F103_BSP_ADC_H
