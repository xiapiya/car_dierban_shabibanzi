#ifndef __USART_H
#define __USART_H

#include "mydefine.h"



// 定义缓冲区大小
#define UART_RX_LEN_MAX 256 

// ============================================
// 外部可调用的变量 (只暴露处理用的缓冲区)
// ============================================
extern uint8_t UART1_Proc_Buffer[UART_RX_LEN_MAX]; // 串口1待处理货架
extern uint8_t UART1_Proc_Flag;                    // 串口1到货旗子
extern uint16_t UART1_Proc_Size;                   // 串口1货物大小

extern uint8_t UART2_Proc_Buffer[UART_RX_LEN_MAX]; // 串口2待处理货架
extern uint8_t UART2_Proc_Flag;                    // 串口2到货旗子
extern uint16_t UART2_Proc_Size;                   // 串口2货物大小

// ============================================
// 函数声明
// ============================================
void uart_init(u32 bound);
void uart2_init(u32 bound);

void UART_TASK(void);  // 串口1任务
void UART_TASK2(void); // 串口2任务

// 发送函数
int my_USART1_Printf(const char *format, ...);
int my_USART2_Printf(const char *format, ...);
void RFID_SendCommand(const uint8_t *cmd, uint8_t len);
void RFID_SendCommand2(const uint8_t *cmd, uint8_t len);

#endif
