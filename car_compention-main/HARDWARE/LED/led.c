#include "led.h" 

// 喵！只剩一个灯了，数组大小改成1就好啦
uint8_t ucLed[1] = {1}; 

void LED_Init(void)
{    	 
  GPIO_InitTypeDef  GPIO_InitStructure;

  // 使能GPIOF时钟
  RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOF, ENABLE);

  // 喵注意：这里去掉了 GPIO_Pin_9，只保留 GPIO_Pin_10
  GPIO_InitStructure.GPIO_Pin = GPIO_Pin_10; 
  GPIO_InitStructure.GPIO_Mode = GPIO_Mode_OUT;           
  GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;          
  GPIO_InitStructure.GPIO_Speed = GPIO_Speed_100MHz;      
  GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;            
  GPIO_Init(GPIOF, &GPIO_InitStructure);                  
	
  // 初始化后先灭灯 (只操作 PF10)
  GPIO_SetBits(GPIOF, GPIO_Pin_10);
}


/**
 * @brief 更新LED显示 (本喵精简版)
 * @param ucLed Led数据储存数组 (现在 ucLed[0] 控制 PF10)
 */
void led_disp(uint8_t *ucLed)
{
    // 只有一个灯，不需要复杂的位运算拼凑了，直接看状态就行
    // 0 = 灭, 非0 = 亮
    uint8_t current_state = ucLed[0] ? 1 : 0; 
    
    // 记录旧状态，防止重复操作累坏本喵
    static uint8_t state_old = 0xff;     

    // 只有状态不一样的时候，本喵才动爪子去按开关
    if (current_state != state_old)
    {
        // 控制 PF10 
        // 既然是 ucLed[0] 为真时点亮，且上面Init是SetBits(灭)，说明低电平亮
        // 所以 1 (亮) -> Bit_RESET (低电平)
        //      0 (灭) -> Bit_SET   (高电平)
        GPIO_WriteBit(GPIOF, GPIO_Pin_10, current_state ? Bit_RESET : Bit_SET);

        // 记住现在的状态喵
        state_old = current_state;                
    }
}

/**
 * @brief LED 任务函数
 */
void led_task(void)
{
    led_disp(ucLed);                    
}
