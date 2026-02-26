#ifndef __KEY_H
#define __KEY_H	 

#include "mydefine.h"

// 导出变量给外部使用
extern uint8_t key_down;
extern uint8_t key_up;
extern uint8_t key_val;

// 函数声明
void KEY_Init(void);
void key_task(void);
uint8_t key_read(void);

#endif
