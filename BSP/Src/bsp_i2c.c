//
// Created by wangm on 2026/11/30.
//

#include "../Inc/bsp_i2c.h"

void BSP_I2c_Init(BSP_I2c* this, I2C_HandleTypeDef* hi2c, uint16_t address) {
    this->hi2c = hi2c;
    this->address = address;
}

HAL_StatusTypeDef BSP_I2c_Master_Transmit(BSP_I2c* this, uint8_t* data, uint16_t size, uint32_t timeout) {
    return HAL_I2C_Master_Transmit(this->hi2c, this->address, data, size, timeout);
}

HAL_StatusTypeDef BSP_I2c_Master_Receive(BSP_I2c* this, uint8_t* data, uint16_t size, uint32_t timeout) {
    return HAL_I2C_Master_Receive(this->hi2c, this->address, data, size, timeout);
}

HAL_StatusTypeDef BSP_I2c_IsDeviceReady(BSP_I2c* this, uint32_t Trials, uint32_t timeout) {
    return HAL_I2C_IsDeviceReady(this->hi2c, this->address, Trials, timeout);
}

void BSP_I2c_DeInit(BSP_I2c* this) {
    HAL_I2C_DeInit(this->hi2c);
}

void BSP_I2c_Reset(BSP_I2c* this) {
    HAL_I2C_DeInit(this->hi2c);
    HAL_I2C_Init(this->hi2c);
}
