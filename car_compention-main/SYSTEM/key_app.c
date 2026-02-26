#include "key.h"

// 这里定义主人需要的全局变量喵
// key_val: 当前按键值
// key_down: 按键刚刚按下的瞬间（下降沿）
// key_up: 按键刚刚松开的瞬间（上升沿）
// key_old: 上一次的按键值
uint8_t key_down = 0;
uint8_t key_up = 0;
uint8_t key_val = 0;
uint8_t key_old = 0;

// 如果主人有LED数组，记得在外部引用哦，不然本喵编译会报错的
// extern uint8_t ucLed[6]; 

// 按键初始化函数：只配置 PE4 哦
void KEY_Init(void)
{
    GPIO_InitTypeDef  GPIO_InitStructure;

    // 1. 开启 GPIOE 的时钟
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOE, ENABLE);

    // 2. 配置 PE4 (对应板子上的 S1)
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_4; 
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN;     // 输入模式
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_100MHz;
    GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;     // 上拉（因为按下接地）
    GPIO_Init(GPIOE, &GPIO_InitStructure);
} 

// 底层读取函数：把 HAL_GPIO_ReadPin 变成了 GPIO_ReadInputDataBit
// 只有 PE4 一个键，所以本喵简化了逻辑
uint8_t key_read(void)
{
    uint8_t temp = 0;
    
    // 读取 PE4，如果是低电平(Bit_RESET)，说明按键被按下了
    if(GPIO_ReadInputDataBit(GPIOE, GPIO_Pin_4) == Bit_RESET) 
    {
        temp = 1; // 对应 S1 键，本喵给它编号为 1
    }
    
    return temp;
}


void key_task(void)
{
    // 1. 读取当前键值
    key_val = key_read();
    key_down = key_val & (key_val ^ key_old);
    key_up = ~key_val & (key_val ^ key_old);
    key_old = key_val;
    

    if(key_down == 1) // 如果检测到 S1 (PE4) 刚刚被按下
    {
			my_USART1_Printf("key_down 1\r\n");
    }
}
