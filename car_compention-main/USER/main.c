#include "mydefine.h"

Motor_t motor_one;
Motor_t motor_two;
Encoder motor_ones;
Encoder motor_twos;
JY901B_t jy901b;
	
// GPIO初始化函数
void Motor_GPIO_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    
    // 1. 开启时钟：除了 GPIOC，现在也要开启 GPIOB（因为用了 PB0）
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOC | RCC_AHB1Periph_GPIOB, ENABLE);
    
    // 2. 原来的配置保持不变（给 PC2, PC1, PC3 用的）
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_2 | GPIO_Pin_1 | GPIO_Pin_3; // 去掉坏掉的 Pin_0
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_OUT;
    GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_100MHz;
    GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_NOPULL;
    GPIO_Init(GPIOC, &GPIO_InitStructure);
    
    // 3. 【新增】配置新的引脚 PB0
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0; // 这里是 PB0
    GPIO_Init(GPIOB, &GPIO_InitStructure);    // 注意这里改成 GPIOB
    
    // 4. 设置初始状态
    GPIO_ResetBits(GPIOC, GPIO_Pin_2 | GPIO_Pin_1 | GPIO_Pin_3);
    GPIO_ResetBits(GPIOB, GPIO_Pin_0); // 复位 PB0
}







// 假设你有一个获取系统运行毫秒数的函数，例如来自 SysTick
// 如果没有，你需要实现一个，或者在初始化时传入 NULL (但这样时间戳功能不可用)
uint32_t my_get_sys_tick(void) {
    return system_tick; // 假设你的 usart.c 中定义的 system_tick 是全局可访问的毫秒计数
}

int main(void)
{ 

	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);//设置系统中断优先级分组2
	delay_init(168);		//延时初始化 
	uart_init(115200);	//串口1初始化波特率为115200
	TIM3_Int_Init(1000-1,84-1);// 定时器3初始化
	scheduler_init();// 调度器初始化	
	
	uart2_init(9600);
//	JY901B_Create(&jy901b, my_get_sys_tick); 
//	JY901B_StartManualCalibration(&jy901b);
//	my_USART1_Printf("校准完成");

	TIM14_PWM_Init(1000-1, 84-1); // 初始化PWM频率为 1kHz, 分辨率为1000级
	TIM13_PWM_Init(1000-1, 84-1);
	Motor_GPIO_Init();
	Motor_Create(&motor_one,TIM14,1,GPIOB,GPIO_Pin_0,GPIOC,GPIO_Pin_2,0);
	Motor_Create(&motor_two,TIM13,1,GPIOC,GPIO_Pin_1,GPIOC,GPIO_Pin_3,0);
	Motor_SetSpeed(&motor_one, 50);
	Motor_SetSpeed(&motor_two, 50);
	
	
	TIM4_Encoder_Init();
	Encoder_Driver_Init(&motor_ones, TIM4, 0);
	TIM8_Encoder_Init();
	Encoder_Driver_Init(&motor_twos, TIM8, 0);
	

	PID_Init();
	pid_running = true;  // 启动PID控制
  // 初始目标
	pid_set_target(&pid_speed_left, 24.8);
	pid_set_target(&pid_speed_right, 24.8);


	I2C1_Init();



	while(1)
	{

		scheduler_run();

	}
}

