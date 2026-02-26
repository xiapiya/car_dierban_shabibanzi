#ifndef MYDEFINE_H_
#define MYDEFINE_H_

#include "sys.h"
#include "stdio.h"	
#include "stm32f4xx_conf.h"
#include "delay.h"
#include "stdarg.h"
#include "string.h"
#include "pid.h"  // 包含核心PID库
#include "math.h"
#include "stdint.h"
#include "stdbool.h"
#include "wit_c_sdk.h"
#include "REG.h"
#include "hardware_iic.h"
#include "iic.h"
#include "gw_grayscale_sensor.h"


#include "usart.h"	
#include "timer.h"
#include "scheduler.h"
#include "motor_driver.h"
#include "encoder_driver.h"
#include "pid.h"
#include "pid_app.h"
#include "imu_app.h"
#include "sensor_iic.h"
#include "key_app.h"
#include "led.h" 


//extern uint8_t  uart_rx_buffer2[UART_RX_BUFFER_SIZE2];
//extern uint16_t uart_rx_index2;
//extern uint32_t uart_rx_ticks2;
extern volatile u32 system_tick;

// 用于标记IMU数据是否更新（替代官方的s_cDataUpdate）
volatile static uint32_t s_uiWitRegUpdate = 0;

extern float yaw_offset ;
#endif /* MYDEFINE_H_ */
