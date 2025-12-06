#include "encoder_driver.h"

/**
 * @brief 初始化编码器驱动
 * @param encoder: 编码器结构体指针
 * @param TIMx: 定时器外设（如 TIM4）
 * @param reverse: 方向反转标志 (0-正常, 1-反转)
 */
void Encoder_Driver_Init(Encoder* encoder, TIM_TypeDef *TIMx, unsigned char reverse)
{
  encoder->TIMx = TIMx;
  encoder->reverse = reverse;
  
  // 清零计数器（标准库直接操作寄存器）
  TIMx->CNT = 0;

  // 初始化数据结构
  encoder->count = 0;
  encoder->total_count = 0;
  encoder->speed_cm_s = 0.0f;
  
  // 使能定时器（如果初始化函数中未使能）
  TIM_Cmd(TIMx, ENABLE);
}

/**
 * @brief 更新编码器数据 (应周期性调用, 例如10ms一次)
 * @param encoder: 编码器结构体指针
 */
void Encoder_Driver_Update(Encoder* encoder)
{
  // 1. 读取原始计数值（强制转为 int16_t 处理溢出）
  encoder->count = (int16_t)(encoder->TIMx->CNT);
  
  // 2. 处理编码器反向
  if (encoder->reverse != 0)
  {
    encoder->count = -encoder->count;
  }

  // 3. 清零硬件计数器，为下个周期做准备
  encoder->TIMx->CNT = 0;

  // 4. 累计总数
  encoder->total_count += encoder->count;

  // 5. 计算速度 (cm/s)
  // 速度 = (计数值 / PPR) * 周长 / 采样时间
  encoder->speed_cm_s = (float)encoder->count / ENCODER_PPR * WHEEL_CIRCUMFERENCE_CM / SAMPLING_TIME_S;
}

/**
 * @brief 编码器任务函数（周期性调用）
 */
void Encoder_Task(void)
{
  Encoder_Driver_Update(&motor_twos);
  Encoder_Driver_Update(&motor_ones);
//	my_USART1_Printf("hello\r\n");

//  my_USART1_Printf("motor_ones:%.2f %.2f\r\n", 
//             motor_ones.speed_cm_s,motor_twos.speed_cm_s);
}
