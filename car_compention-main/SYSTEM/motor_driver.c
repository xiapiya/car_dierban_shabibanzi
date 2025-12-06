/**
 ******************************************************************************
 * @file    motor_driver.c
 * @brief   L298N 电机驱动库源文件
 * @author  XiFeng
 * @date    2025-11-05
 ******************************************************************************
 * @attention
 *
 * 本库专为L298N电机驱动芯片设计
 * L298N控制逻辑:
 * - 正转: IN1=1, IN2=0, PWM控制速度
 * - 反转: IN1=0, IN2=1, PWM控制速度
 * - 停止: IN1=0, IN2=0
 * - 刹车: IN1=1, IN2=1 (短路制动)
 *
 ******************************************************************************
 */

/* Includes ------------------------------------------------------------------*/
#include "motor_driver.h"

/* Private typedef -----------------------------------------------------------*/

/* Private define ------------------------------------------------------------*/

/* Private macro -------------------------------------------------------------*/

/* Private variables ---------------------------------------------------------*/

/* Private function prototypes -----------------------------------------------*/
static uint32_t Speed_To_PWM(int8_t speed);
static int8_t Motor_ValidateParams(Motor_t *motor);
static void Motor_SetCompare(TIM_TypeDef* TIMx, uint8_t channel, uint32_t value);

/* Exported functions --------------------------------------------------------*/

/**
 * @brief 创建电机实体
 */
int8_t Motor_Create(Motor_t *motor,
                    TIM_TypeDef* TIMx,
                    uint8_t tim_channel,
                    GPIO_TypeDef* in1_port,
                    uint16_t in1_pin,
                    GPIO_TypeDef* in2_port,
                    uint16_t in2_pin,
                    uint8_t reverse)
{
    // 参数检查
    if (motor == NULL || TIMx == NULL || 
        in1_port == NULL || in2_port == NULL)
    {
        return -1;
    }

    // 检查通道有效性 (1~4)
    if (tim_channel < 1 || tim_channel > 4)
    {
        return -1;
    }

    // 初始化硬件配置
    motor->hw.TIMx = TIMx;
    motor->hw.tim_channel = tim_channel;
    motor->hw.in1_port = in1_port;
    motor->hw.in1_pin = in1_pin;
    motor->hw.in2_port = in2_port;
    motor->hw.in2_pin = in2_pin;

    // 初始化电机状态
    motor->speed = 0;
    motor->state = MOTOR_STATE_STOP;
    motor->enable = 1;
    motor->reverse = reverse;

    // 使能定时器
    TIM_Cmd(motor->hw.TIMx, ENABLE);
    
    // 设置初始状态：停止 (IN1=0, IN2=0, PWM=0)
    GPIO_ResetBits(motor->hw.in1_port, motor->hw.in1_pin);
    GPIO_ResetBits(motor->hw.in2_port, motor->hw.in2_pin);
    Motor_SetCompare(motor->hw.TIMx, motor->hw.tim_channel, 0);

    return 0;
}

/**
 * @brief 设置电机速度
 */
int8_t Motor_SetSpeed(Motor_t *motor, int8_t speed)
{
		uint32_t pwm_value;
		int8_t actual_speed;
    // 参数检查
    if (Motor_ValidateParams(motor) != 0)
    {
        return -1;
    }

    // 速度范围检查
    if (speed < MOTOR_SPEED_MIN || speed > MOTOR_SPEED_MAX)
    {
        return -1;
    }

    // 检查电机是否使能
    if (!motor->enable)
    {
        return -1;
    }

    // 保存速度值
    motor->speed = speed;

    // 处理停止
    if (speed == 0)
    {
        // L298N停止逻辑: IN1=0, IN2=0
        GPIO_ResetBits(motor->hw.in1_port, motor->hw.in1_pin);
        GPIO_ResetBits(motor->hw.in2_port, motor->hw.in2_pin);
        Motor_SetCompare(motor->hw.TIMx, motor->hw.tim_channel, 0);
        motor->state = MOTOR_STATE_STOP;
        return 0;
    }

    // L298N控制逻辑:
    // 正转: IN1=1, IN2=0
    // 反转: IN1=0, IN2=1
    // reverse参数: 反装电机需要将速度取反
    
    actual_speed = motor->reverse ? -speed : speed;
    pwm_value = Speed_To_PWM(actual_speed < 0 ? -actual_speed : actual_speed);
    
    if (actual_speed > 0) 
    {
        // 正转: IN1=1, IN2=0
        GPIO_SetBits(motor->hw.in1_port, motor->hw.in1_pin);
        GPIO_ResetBits(motor->hw.in2_port, motor->hw.in2_pin);
        motor->state = MOTOR_STATE_FORWARD;
    } 
    else 
    {
        // 反转: IN1=0, IN2=1
        GPIO_ResetBits(motor->hw.in1_port, motor->hw.in1_pin);
        GPIO_SetBits(motor->hw.in2_port, motor->hw.in2_pin);
        motor->state = MOTOR_STATE_BACKWARD;
    }
    
    // 设置PWM占空比
    Motor_SetCompare(motor->hw.TIMx, motor->hw.tim_channel, pwm_value);

    return 0;
}

/**
 * @brief 停止电机
 */
int8_t Motor_Stop(Motor_t *motor)
{
    // 参数检查
    if (Motor_ValidateParams(motor) != 0)
    {
        return -1;
    }

    // L298N停止逻辑: IN1=0, IN2=0
    GPIO_ResetBits(motor->hw.in1_port, motor->hw.in1_pin);
    GPIO_ResetBits(motor->hw.in2_port, motor->hw.in2_pin);
    Motor_SetCompare(motor->hw.TIMx, motor->hw.tim_channel, 0);

    // 更新状态
    motor->speed = 0;
    motor->state = MOTOR_STATE_STOP;

    return 0;
}

/**
 * @brief 获取电机状态
 */
MotorState_t Motor_GetState(Motor_t *motor)
{
    // 参数检查
    if (Motor_ValidateParams(motor) != 0)
    {
        return MOTOR_STATE_ERROR;
    }

    return motor->state;
}

/**
 * @brief 使能/失能电机
 */
int8_t Motor_Enable(Motor_t *motor, uint8_t enable)
{
    // 参数检查
    if (Motor_ValidateParams(motor) != 0)
    {
        return -1;
    }

    motor->enable = enable;

    // 如果失能，立即停止电机
    if (!enable)
    {
        GPIO_ResetBits(motor->hw.in1_port, motor->hw.in1_pin);
        GPIO_ResetBits(motor->hw.in2_port, motor->hw.in2_pin);
        Motor_SetCompare(motor->hw.TIMx, motor->hw.tim_channel, 0);
        motor->speed = 0;
        motor->state = MOTOR_STATE_STOP;
    }

    return 0;
}

/* Private functions ---------------------------------------------------------*/

/**
 * @brief 将速度值转换为PWM比较值
 * @param speed: 速度值 (0 到 100)
 * @retval PWM比较值 (0 到 MOTOR_PWM_PERIOD)
 */
static uint32_t Speed_To_PWM(int8_t speed)
{
		uint32_t pwm_value;
		uint8_t abs_speed;
	
		abs_speed = speed;

    // 如果速度为0，直接返回0
    if (abs_speed == 0)
    {
        return 0;
    }

		
    // 转换为PWM值：速度百分比 * PWM周期
    pwm_value = (uint32_t)abs_speed * MOTOR_PWM_PERIOD / 100;

    // PWM阈值提升逻辑
    if (pwm_value > 0 && pwm_value < MOTOR_MIN_PWM_THRESHOLD)
    {
        pwm_value = MOTOR_MIN_PWM_THRESHOLD;
    }

    // 确保不超过最大值
    if (pwm_value > MOTOR_PWM_PERIOD)
    {
        pwm_value = MOTOR_PWM_PERIOD;
    }

    return pwm_value;
}

/**
 * @brief 验证电机参数有效性
 * @param motor: 电机实体指针
 * @retval 0: 有效, -1: 无效
 */
static int8_t Motor_ValidateParams(Motor_t *motor)
{
    if (motor == NULL ||
        motor->hw.TIMx == NULL ||
        motor->hw.in1_port == NULL ||
        motor->hw.in2_port == NULL)
    {
        return -1;
    }

    return 0;
}

/**
 * @brief 设置定时器比较值(标准库版本)
 * @param TIMx: 定时器
 * @param channel: 通道 (1~4)
 * @param value: 比较值
 */
static void Motor_SetCompare(TIM_TypeDef* TIMx, uint8_t channel, uint32_t value)
{
    switch(channel)
    {
        case 1:
            TIM_SetCompare1(TIMx, value);
            break;
        case 2:
            TIM_SetCompare2(TIMx, value);
            break;
        case 3:
            TIM_SetCompare3(TIMx, value);
            break;
        case 4:
            TIM_SetCompare4(TIMx, value);
            break;
        default:
            break;
    }
}
