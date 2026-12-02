//
// Created by wangm on 2026/11/30.
//

#ifndef LUXLAMP_F103_BSP_I2C_H
#define LUXLAMP_F103_BSP_I2C_H

#include "stm32f1xx_hal.h"

typedef struct BSP_I2c {
    I2C_HandleTypeDef* hi2c;
    uint16_t address;
} BSP_I2c;

void BSP_I2c_Init(BSP_I2c* this, I2C_HandleTypeDef* hi2c, uint16_t address);
HAL_StatusTypeDef BSP_I2c_Master_Transmit(BSP_I2c* this, uint8_t* data, uint16_t size, uint32_t timeout);
HAL_StatusTypeDef BSP_I2c_Master_Receive(BSP_I2c* this, uint8_t* data, uint16_t size, uint32_t timeout);
HAL_StatusTypeDef BSP_I2c_IsDeviceReady(BSP_I2c* this, uint32_t Trials, uint32_t timeout);
void BSP_I2c_DeInit(BSP_I2c* this);
void BSP_I2c_Reset(BSP_I2c* this);


#endif //LUXLAMP_F103_BSP_I2C_H
