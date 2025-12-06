#ifndef __USART_H
#define __USART_H

#include "mydefine.h"

#define UART_RX_BUFFER_SIZE2 125

void uart_init(u32 bound);

/**
 * @brief USART1 中断服务程序（接收中断）
 */
void USART1_IRQHandler(void);

/**
 * @brief USART1 格式化打印（类似printf，支持%s %d等）
 * @param format: 格式字符串
 * @param ...: 可变参数
 * @retval 字符串长度
 */
int my_USART1_Printf(const char *format, ...);

/**
 * @brief USART1 发送命令（非格式化，适用于RFID等设备通讯）
 * @param cmd: 命令缓冲
 * @param len: 长度
 */
void RFID_SendCommand(const uint8_t *cmd, uint8_t len);

/**
 * @brief USART2 初始化（PA2 TX / PA3 RX，RFID专用）
 * @param bound: 波特率 (e.g., 115200)
 */
void uart2_init(u32 bound);

/**
 * @brief USART2 中断服务程序（接收中断）
 */
void USART2_IRQHandler(void);

/**
 * @brief USART2 格式化打印（类似printf，支持%s %d等）
 * @param format: 格式字符串
 * @param ...: 可变参数
 * @retval 字符串长度
 */
int my_USART2_Printf(const char *format, ...);

/**
 * @brief USART2 发送命令（非格式化，适用于RFID等设备通讯）
 * @param cmd: 命令缓冲
 * @param len: 长度
 */
void RFID_SendCommand2(const uint8_t *cmd, uint8_t len);

/**
 * @brief USART1 超时解析任务（主循环调用，打印接收缓冲）
 */
void UART_TASK(void);

/**
 * @brief USART2 超时解析任务（主循环调用，打印接收缓冲）
 */
void UART_TASK2(void);
#endif


