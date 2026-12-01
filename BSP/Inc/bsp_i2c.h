//
// Created by wangm on 2026/11/30.
//

#ifndef LUXLAMP_F103_BSP_I2C_H
#define LUXLAMP_F103_BSP_I2C_H

#define BSP_I2C_BUF_SIZE 512u
#define BSP_I2C_DMA_CHUCK 64u

#include "stm32f1xx_hal.h"

typedef struct BSP_I2c {
    I2C_HandleTypeDef* hi2c;
    uint16_t address;
} BSP_I2c;

void BSP_I2c_Init(BSP_I2c* this, I2C_HandleTypeDef* hi2c, uint16_t address);
HAL_StatusTypeDef BSP_I2c_Master_Transmit(BSP_I2c* this, uint8_t* data, uint16_t size, uint32_t timeout);
HAL_StatusTypeDef BSP_I2c_Master_Receive(BSP_I2c* this, uint8_t* data, uint16_t size, uint32_t timeout);
HAL_StatusTypeDef BSP_I2c_IsDeviceReady(BSP_I2c* this, uint32_t timeout);


#endif //LUXLAMP_F103_BSP_I2C_H
