#ifndef __IIC_H   //
#define __IIC_H
#include "mydefine.h"

void I2C1_Init(void);// I2C1初始化函数
void I2C1_Start(void);
void I2C1_Stop(void);
unsigned char I2C1_SendData(uint8_t slaveAddr, uint8_t* data, uint8_t len);
unsigned char I2C1_ReceiveData(uint8_t slaveAddr, uint8_t reg,uint8_t* data, uint8_t len);

#endif  