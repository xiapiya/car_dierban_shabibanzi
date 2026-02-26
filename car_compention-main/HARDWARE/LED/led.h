#ifndef __LED_H
#define __LED_H

#include "mydefine.h"

// 把它暴露出去，方便在 main.c 里改状态
extern uint8_t ucLed[1];

void LED_Init(void);
void led_task(void);





#endif
