#include "mydefine.h"

Motor_t motor_one;
Motor_t motor_two;
Encoder motor_ones;
Encoder motor_twos;
JY901B_t jy901b;
	
// 增加一个全局变量来记录上电时的偏置量
float yaw_offset = 0.0f;
// GPIO初始化函数
void Motor_GPIO_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    
    // 1. 开启时钟：只需要 GPIOC 即可 (如果其他外设没用 GPIOB)
    // 如果你其他地方没用 PB0，这里可以去掉 GPIOB 的时钟，省电！
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOC, ENABLE);
    
    // 2. 配置引脚
    // 原来的 PC2, PC1, PC3 加上新的 PC5 (替代 PB0)
    // 注意：PC0 是坏的，不要加进去
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_1 | GPIO_Pin_2 | GPIO_Pin_3 | GPIO_Pin_5; 
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_OUT;
    GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_100MHz;
    GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_NOPULL;
    GPIO_Init(GPIOC, &GPIO_InitStructure);
    
    // 3. 设置初始状态 (全部复位)
    GPIO_ResetBits(GPIOC, GPIO_Pin_1 | GPIO_Pin_2 | GPIO_Pin_3 | GPIO_Pin_5);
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
	uart2_init(115200);
	TIM3_Int_Init(1000-1,84-1);// 定时器3初始化
	scheduler_init();// 调度器初始化	
	KEY_Init();
	LED_Init();	

	JY901B_Create(&jy901b, my_get_sys_tick); 

//	// 1. 等待模块启动
//	delay_ms(1200); 

	// 2. 重点在这里！手动解析一段时间的数据喵
	// 假设数据解析是在 UART_TASK2 里做的，我们手动运行它一段时间
	for(int i = 0; i < 200; i++) {
		UART_TASK2(); // 只要这个函数里包含了解析串口缓冲区的逻辑
		delay_ms(5);  // 给串口数据一点流入和解析的时间
	}

	// 3. 此时数据已经更新到结构体里了，再捕获偏移量
	yaw_offset = JY901B_GetYaw(&jy901b);
//	my_USART1_Printf("Captured Yaw Offset: %.2f\r\n", yaw_offset);

	TIM14_PWM_Init(1000-1, 84-1); // 初始化PWM频率为 1kHz, 分辨率为1000级
	TIM13_PWM_Init(1000-1, 84-1);
	Motor_GPIO_Init();
	Motor_Create(&motor_one, TIM14, 1, GPIOC, GPIO_Pin_5, GPIOC, GPIO_Pin_2, 1);
	Motor_Create(&motor_two,TIM13,1,GPIOC,GPIO_Pin_1,GPIOC,GPIO_Pin_3,1);
//	/** pid之后用不到了 **/
//	Motor_SetSpeed(&motor_one, 50);
//	Motor_SetSpeed(&motor_two, 50);

	
	TIM4_Encoder_Init();
	Encoder_Driver_Init(&motor_ones, TIM4, 1);
	TIM8_Encoder_Init();
	Encoder_Driver_Init(&motor_twos, TIM8, 1);
	

	PID_Init();
	pid_running = true;  // 启动PID控制
  // 初始目标
//	pid_set_target(&pid_speed_left, 24.8);
//	pid_set_target(&pid_speed_right, 24.8);



	I2C1_Init();



	while(1)
	{

		scheduler_run();

	}
}

