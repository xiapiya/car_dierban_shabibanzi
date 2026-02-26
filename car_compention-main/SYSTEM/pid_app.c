#include "pid_app.h"

/* PID 控制器实例 */
PID_T pid_speed_left;    // 左轮速度 PID 控制器实例
PID_T pid_speed_right;   // 右轮速度 PID 控制器实例
PID_T pid_angle;

float basic_speed = 24.8;//34.8;//24.8 ;
extern float yaw ;
int pid_control_mode = 0;


/* 左轮 PID 参数 */
PidParams_t pid_params_left = {
    .kp = 2.8f,
    .ki = 0.18f,
    .kd = 0.12f,
    .out_min = -60.0f,
    .out_max = 60.0f,
};

/* 右轮 PID 参数 */
PidParams_t pid_params_right = {
    .kp = 2.4f,
    .ki = 0.15f,
    .kd = 0.2f,
    .out_min = -60.0f,
    .out_max = 60.0f,
};
PidParams_t pid_params_angle = {
    .kp = 12.0f,  
    .ki = 0.08f,  
    .kd = 35.0f,    
    .out_min = -80.0f,
    .out_max = 80.0f,
};


/* 巡线 PID 参数（已注释，不再使用） */
// PidParams_t pid_params_sensor = {
//     .kp = 15.0f,
//     .ki = 0.0f,
//     .kd = 5.0f,
//     .out_min = -30.0f,
//     .out_max = 30.0f,
// };

bool pid_running = false; // PID 控制使能开关

/**
 * @brief PID 初始化
 */
void PID_Init(void)
{
    // 初始化左轮速度 PID
    pid_init(&pid_speed_left,
             pid_params_left.kp,
             pid_params_left.ki,
             pid_params_left.kd,
             0.0f,
             pid_params_left.out_max);

    // 初始化右轮速度 PID
    pid_init(&pid_speed_right,
             pid_params_right.kp,
             pid_params_right.ki,
             pid_params_right.kd,
             0.0f,
             pid_params_right.out_max);

		// 初始化角度环PID
		pid_init(&pid_angle,
           pid_params_angle.kp, pid_params_angle.ki, pid_params_angle.kd,
           0.0f, pid_params_angle.out_max); // 目标角度设为0度（直线）
    /* 巡线 PID 初始化（已注释） */
    // pid_init(&pid_speed_sensor,
    //          pid_params_sensor.kp,
    //          pid_params_sensor.ki,
    //          pid_params_sensor.kd,
    //          0.0f,
    //          pid_params_sensor.out_max);

    // 设置初始目标速度为 0
    pid_set_target(&pid_speed_left, 0.0f);
    pid_set_target(&pid_speed_right, 0.0f);   
		pid_set_target(&pid_angle, 0.0f);

    /* 巡线目标（已注释） */
    // pid_set_target(&pid_speed_sensor, 0.0f);
}
void Angle_PID_control(void) // 角度环控制
{
  int angle_pid_output = 0;
  
//	my_USART1_Printf("yaw :%.2f angle_pid_output: %d\r\n",Yaw,angle_pid_output);
  // 使用位置式 PID 计算角度环输出
  angle_pid_output = pid_calculate_positional(&pid_angle, yaw);

  
  // 输出限幅
  angle_pid_output = pid_constrain(angle_pid_output, 
                                   pid_params_angle.out_min, 
                                   pid_params_angle.out_max);
	float left_angle = basic_speed + angle_pid_output;
	float right_angle = basic_speed - angle_pid_output;
  // 将差值作用在速度环的目标量上
  pid_set_target(&pid_speed_left, left_angle);
  pid_set_target(&pid_speed_right, right_angle);
	

//	// 建议放在 PID_Task 的最下面喵
  my_USART1_Printf("{Target}%.2f,%.2f %d, %.2f,%.2f\r\n", 
                  pid_angle.target,  // 目标量（通常是0）
                  yaw              , // 反馈量（当前角度）
									angle_pid_output,
									left_angle,
									right_angle,
									pid_control_mode
);
}



/**
 * @brief PID 控制任务（需定时调用，如 10ms）
 */
void PID_Task(void)
{
    int output_left = 0;
    int output_right = 0;

    /* 巡线修正变量（已注释，不再参与） */
    // float sensor_correction = 0.0f;

  
 
    // 检查 PID 是否使能
    if(pid_running == false)
    {
        Motor_SetSpeed(&motor_one, 0);
        Motor_SetSpeed(&motor_two, 0);
        return;
    }
		
		if(pid_control_mode == 0) // 角度环模式
		{
			Angle_PID_control(); // 执行角度环控制
		}
    /* 巡线 PID 计算（已注释） */
    // sensor_correction = pid_calculate_positional(&pid_speed_sensor, g_line_position_error);
    // sensor_correction = pid_constrain(sensor_correction,
    //                                   pid_params_sensor.out_min,
    //                                   pid_params_sensor.out_max);
//		// 使用位置式 PID 计算利用角度环计算输出
//		angle_pid_output = pid_calculate_positional(&pid_angle, Yaw);
//  
 
//    // 使用增量式 PID 计算速度控制输出
    output_left  = pid_calculate_incremental(&pid_speed_left, motor_ones.speed_cm_s);
    output_right = pid_calculate_incremental(&pid_speed_right, motor_twos.speed_cm_s);

//    /* 巡线修正应用（已注释） */
//    // output_left  -= (int)sensor_correction;
//    // output_right += (int)sensor_correction;

//    // 限幅
    output_left = pid_constrain(output_left, pid_params_left.out_min, pid_params_left.out_max);
    output_right = pid_constrain(output_right, pid_params_right.out_min, pid_params_right.out_max);

//    // 设置电机速度
    Motor_SetSpeed(&motor_one, (int8_t)output_left);
    Motor_SetSpeed(&motor_two, (int8_t)output_right);
//		// 将差值作用在速度环的目标量上
//		pid_set_target(&pid_speed_left, basic_speed - angle_pid_output);
//		pid_set_target(&pid_speed_right, basic_speed + angle_pid_output);
    // 打印速度 PID 信息
//    my_USART1_Printf("Target_Speed:%.1f,%.1f ,%.1f ,%.1f ,%d,%d\r\n",
//                     pid_speed_left.target,pid_speed_right.target,
//                     motor_ones.speed_cm_s,motor_twos.speed_cm_s,output_left,output_right);

    /* 巡线调试输出（已注释） */
    // my_USART1_Printf("{Line_Error}%d,{Correction}%d\r\n",
    //                  (int)(g_line_position_error * 100),
    //                  (int)sensor_correction);
}
