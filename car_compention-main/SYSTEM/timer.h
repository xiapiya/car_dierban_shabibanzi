#ifndef _TIMER_H
#define _TIMER_H

#include "mydefine.h"

void TIM3_Int_Init(u16 arr,u16 psc);
void TIM14_PWM_Init(u32 arr,u32 psc);
void TIM13_PWM_Init(u32 arr, u32 psc);
void TIM4_Encoder_Init(void);
void TIM8_Encoder_Init(void);
#endif
