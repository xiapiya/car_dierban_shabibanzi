#include "scheduler.h"


// 全局变量，用于存储任务数量
uint8_t task_num;
extern int pid_control_mode ;

void Time_Stop()
{	
	if(system_tick >= 7000)
	{
		pid_running = false; 
		pid_control_mode = 1;
		Motor_Stop(&motor_one);
		Motor_Stop(&motor_two);
	}
}

typedef struct {
    void (*task_func)(void);
    uint32_t rate_ms;
    uint32_t last_run;
} task_t;


// 静态任务数组，每个任务包含：函数指针、执行周期（毫秒）、上次运行时间（毫秒）
static task_t scheduler_task[] =
{
	
	{UART_TASK,1,0},// 自收自发 测试串口是否正常  
	{Encoder_Task,10,0},
	{PID_Task,10,0},
	{UART_TASK2,1,0},// imu超时接收处理
	{imu_task,10,0},
	{key_task,10,0},
//	{Sensor_Task,10,0},
	{led_task,1,0},
//	{Time_Stop,1,0},
};

/**
 * @brief 调度器初始化函数
 * 计算任务数组元素个数，并将结果存储到 task_num 中
 */
void scheduler_init(void)
{
    // 计算任务数组元素个数，并将结果存储到 task_num 中
    task_num = sizeof(scheduler_task) / sizeof(task_t);
}

/**
 * @brief 调度器运行函数
 * 遍历任务数组，检查是否有任务需要执行。如果当前时间已经达到任务执行周期，则执行该任务并更新上次运行时间
 */
void scheduler_run(void)
{
		u8 i = 0;
    // 遍历任务数组中的所有任务
    for (i = 0; i < task_num; i++)
    {
        // 获取当前系统时间（毫秒）
        u32 now_time = system_tick;

        // 检查当前时间是否达到任务执行时间
        if (now_time >= scheduler_task[i].rate_ms + scheduler_task[i].last_run)
        {
            // 更新任务上次运行时间为当前时间
            scheduler_task[i].last_run = now_time;

            // 执行任务
            scheduler_task[i].task_func();
        }
    }
}


