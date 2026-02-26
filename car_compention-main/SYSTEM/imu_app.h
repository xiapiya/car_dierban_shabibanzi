/**
 ******************************************************************************
 * @file    jy901b_driver.h
 * @brief   JY901B 陀螺仪驱动库头文件 (适配 USART2 SPL框架)
 * @author  XiFeng (Modified for JY901B & USART2)
 * @date    2025-06-27
 ******************************************************************************
 * @attention
 *
 * 本库专为 JY901B 陀螺仪传感器设计 (兼容HWT101协议)
 * 支持角速度、角度数据读取，寄存器配置，校准等功能
 *
 * 【重要修改说明】
 * 本驱动已修改为专用于用户的 USART2 框架。
 * 底层发送函数直接调用用户提供的 'RFID_SendCommand2'。
 *
 ******************************************************************************
 */

#ifndef __JY901B_DRIVER_H__
#define __JY901B_DRIVER_H__

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "mydefine.h"

/* Exported types ------------------------------------------------------------*/

/**
 * @brief JY901B状态枚举
 */
typedef enum {
    JY901B_STATE_IDLE = 0,        // 空闲
    JY901B_STATE_RECEIVING,       // 接收中
    JY901B_STATE_DATA_READY,      // 数据就绪
    JY901B_STATE_ERROR            // 错误
} JY901B_State_t;

/**
 * @brief JY901B数据结构体
 */
typedef struct {
    float gyro_z_raw;             // 原始角速度Z (°/s)
    float gyro_z;                 // 校准后角速度Z (°/s)
    float yaw;                    // 偏航角Z (°)
    uint16_t version;             // 版本号
    uint32_t timestamp;           // 时间戳 (需要用户提供ticks)
    uint8_t data_valid;           // 数据有效标志
} JY901B_Data_t;

/**
 * @brief JY901B驱动实体结构体
 */
typedef struct {
    // HW配置已被移除，直接使用硬编码的USART2接口
    JY901B_Data_t data;           // 传感器数据
    JY901B_State_t state;         // 当前状态
    uint8_t enable;               // 使能标志
    uint8_t rx_buffer[32];        // 驱动内部接收小缓冲区
    uint8_t rx_index;             // 接收索引
    uint32_t (*get_tick_func)(void); // 获取系统滴答的函数指针
} JY901B_t;

/* Exported constants --------------------------------------------------------*/
#define JY901B_PACKET_SIZE          11      // 数据包大小
#define JY901B_BUFFER_SIZE          32      // 接收缓冲区大小

/* JY901B协议常量 (维特智能标准协议) */
#define JY901B_HEADER               0x55    // 数据包头
#define JY901B_TYPE_ACC             0x51    // 加速度数据类型
#define JY901B_TYPE_GYRO            0x52    // 角速度数据类型
#define JY901B_TYPE_ANGLE           0x53    // 角度数据类型

/* 寄存器地址定义 */
#define JY901B_REG_SAVE             0x00    // 保存寄存器
#define JY901B_REG_RRATE            0x03    // 输出速率寄存器
#define JY901B_REG_BAUD             0x04    // 波特率寄存器
#define JY901B_REG_CALIYAW          0x76    // Z轴角度归零寄存器
#define JY901B_REG_MANUALCALI       0xA6    // 手动校准寄存器
#define JY901B_REG_NOAUTOCALI       0xA7    // 自动校准开关寄存器

/* Exported macros -----------------------------------------------------------*/

/* Exported functions prototypes ---------------------------------------------*/

/**
 * @brief 创建JY901B实体
 * @param jy: JY901B实体指针
 * @param get_tick_func: 指向获取系统毫秒级tick的函数指针(例如HAL_GetTick或自定义的get_system_tick)
 * @retval 0: 成功, -1: 参数错误
 */
int8_t JY901B_Create(JY901B_t* jy, uint32_t (*get_tick_func)(void));

/**
 * @brief 处理接收数据缓冲区
 * @param jy: JY901B实体指针
 * @param buffer: 接收数据缓冲区 (传入你的 uart_rx_buffer2)
 * @param length: 数据长度 (传入你的 uart_rx_index2)
 * @note 用户在主循环中调用此函数，解析串口中断接收到的数据
 */
void JY901B_ProcessBuffer(JY901B_t* jy, uint8_t* buffer, uint16_t length);

/**
 * @brief 获取角速度Z
 */
float JY901B_GetGyroZ(JY901B_t* jy);

/**
 * @brief 获取偏航角
 */
float JY901B_GetYaw(JY901B_t* jy);

/**
 * @brief 获取完整数据
 */
JY901B_Data_t* JY901B_GetData(JY901B_t* jy);

/**
 * @brief 设置波特率 (注意：修改后需要同步修改MCU串口2波特率)
 */
int8_t JY901B_SetBaudRate(JY901B_t* jy, uint8_t baud_code);

/**
 * @brief 设置输出频率
 */
int8_t JY901B_SetOutputRate(JY901B_t* jy, uint8_t rate_code);

/**
 * @brief 开始手动校准 (期间保持静止)
 */
int8_t JY901B_StartManualCalibration(JY901B_t* jy);

/**
 * @brief 停止手动校准
 */
int8_t JY901B_StopManualCalibration(JY901B_t* jy);

/**
 * @brief Z轴角度归零
 */
int8_t JY901B_ResetYaw(JY901B_t* jy);

/**
 * @brief 保存配置
 */
int8_t JY901B_SaveConfig(JY901B_t* jy);

/**
 * @brief 获取JY901B状态
 */
JY901B_State_t JY901B_GetState(JY901B_t* jy);

/**
 * @brief 使能/失能JY901B数据处理
 */
int8_t JY901B_Enable(JY901B_t* jy, uint8_t enable);
float Get_My_Car_Yaw(void);
void imu_task(void);

extern JY901B_t jy901b;
#ifdef __cplusplus
}
#endif

#endif /* __JY901B_DRIVER_H__ */
