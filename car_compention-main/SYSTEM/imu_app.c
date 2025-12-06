
#include "imu_app.h"



#define JY901B_DELAY_MS_XXX(ms)  delay_ms(ms)
/* Private function prototypes -----------------------------------------------*/
static uint8_t JY901B_CalculateChecksum(uint8_t *data, uint8_t length);
static int8_t JY901B_ParseGyroPacket(JY901B_t *jy, uint8_t *packet);
static int8_t JY901B_ParseAnglePacket(JY901B_t *jy, uint8_t *packet);
static float JY901B_ConvertGyroData(uint8_t low, uint8_t high);
static float JY901B_ConvertAngleData(uint8_t low, uint8_t high);
// 底层发送函数改动最大
static int8_t JY901B_SendCommand(JY901B_t *jy, uint8_t reg_addr, uint16_t data);
static int8_t JY901B_UnlockRegister(JY901B_t *jy);
static uint32_t JY901B_GetTick(JY901B_t *jy);

/* Exported functions --------------------------------------------------------*/

/**
 * @brief 创建JY901B实体
 * @param get_tick_func: 传入你的系统tick获取函数，例如 my_get_sys_tick
 */
int8_t JY901B_Create(JY901B_t* jy, uint32_t (*get_tick_func)(void))
{
    // 参数检查
    if (jy == NULL)
    {
        return -1;
    }

    // 保存tick获取函数
    jy->get_tick_func = get_tick_func;

    // 初始化数据结构
    jy->data.gyro_z_raw = 0.0f;
    jy->data.gyro_z = 0.0f;
    jy->data.yaw = 0.0f;
    jy->data.version = 0;
    jy->data.timestamp = 0;
    jy->data.data_valid = 0;

    // 初始化状态
    jy->state = JY901B_STATE_IDLE;
    jy->enable = 1;
    jy->rx_index = 0;

    // 清空内部接收缓冲区
    memset(jy->rx_buffer, 0, JY901B_BUFFER_SIZE);

    return 0;
}

/**
 * @brief 处理接收数据缓冲区
 * @note  在主循环中调用，传入串口2接收到的数据
 */
void JY901B_ProcessBuffer(JY901B_t* jy, uint8_t* buffer, uint16_t length)
{
    // 参数检查
    if (jy == NULL || buffer == NULL || length == 0)
    {
        return;
    }

    // 检查是否使能
    if (!jy->enable)
    {
        return;
    }

    // 处理接收到的数据
    for (uint16_t i = 0; i < length; i++)
    {
        uint8_t byte = buffer[i];

        // 状态机处理数据包
        switch (jy->state)
        {
            case JY901B_STATE_IDLE:
                // 寻找数据包头 0x55
                if (byte == JY901B_HEADER)
                {
                    jy->rx_buffer[0] = byte;
                    jy->rx_index = 1;
                    jy->state = JY901B_STATE_RECEIVING;
                }
                break;

            case JY901B_STATE_RECEIVING:
                // 接收数据包
                jy->rx_buffer[jy->rx_index] = byte;
                jy->rx_index++;

                // 检查是否接收完整数据包
                if (jy->rx_index >= JY901B_PACKET_SIZE)
                {
                    // 验证校验和
                    uint8_t calculated_checksum = JY901B_CalculateChecksum(jy->rx_buffer, JY901B_PACKET_SIZE - 1);
                    uint8_t received_checksum = jy->rx_buffer[JY901B_PACKET_SIZE - 1];

                    if (calculated_checksum == received_checksum)
                    {
                        // 校验和正确，解析数据包
                        uint8_t packet_type = jy->rx_buffer[1];

                        if (packet_type == JY901B_TYPE_GYRO)
                        {
                            JY901B_ParseGyroPacket(jy, jy->rx_buffer);
                        }
                        else if (packet_type == JY901B_TYPE_ANGLE)
                        {
                            JY901B_ParseAnglePacket(jy, jy->rx_buffer);
                        }
                        // JY901B 还有加速度包 0x51，如果需要可以在这里添加解析

                        jy->state = JY901B_STATE_DATA_READY;
                    }
                    else
                    {
                        // 校验和错误
                        jy->state = JY901B_STATE_ERROR;
                    }

                    // 重置接收状态
                    jy->rx_index = 0;
                    jy->state = JY901B_STATE_IDLE; // 解析完一个包后回到空闲状态寻找下一个包头
                }
                break;

            default:
                jy->state = JY901B_STATE_IDLE;
                break;
        }
    }
}

/**
 * @brief 获取JY901B状态
 */
JY901B_State_t JY901B_GetState(JY901B_t* jy)
{
    if (jy == NULL) return JY901B_STATE_ERROR;
    return jy->state;
}

/**
 * @brief 使能/失能JY901B
 */
int8_t JY901B_Enable(JY901B_t* jy, uint8_t enable)
{
    if (jy == NULL) return -1;

    jy->enable = enable;

    // 如果失能，清空数据和状态
    if (!enable)
    {
        jy->data.gyro_z_raw = 0.0f;
        jy->data.gyro_z = 0.0f;
        jy->data.yaw = 0.0f;
        jy->data.version = 0;
        jy->data.timestamp = 0;
        jy->data.data_valid = 0;
        jy->state = JY901B_STATE_IDLE;
        jy->rx_index = 0;
    }

    return 0;
}

/**
 * @brief 获取角速度Z
 */
float JY901B_GetGyroZ(JY901B_t* jy)
{
    if (jy == NULL || !jy->enable || !jy->data.data_valid) return 0.0f;
    return jy->data.gyro_z;
}

/**
 * @brief 获取偏航角
 */
float JY901B_GetYaw(JY901B_t* jy)
{
    if (jy == NULL || !jy->enable || !jy->data.data_valid) return 0.0f;
    return jy->data.yaw;
}

/**
 * @brief 获取完整数据
 */
JY901B_Data_t* JY901B_GetData(JY901B_t* jy)
{
    if (jy == NULL || !jy->enable || !jy->data.data_valid) return NULL;
    return &(jy->data);
}

/* 以下是配置发送相关函数，核心修改点 */

/**
 * @brief 保存配置
 */
int8_t JY901B_SaveConfig(JY901B_t* jy)
{
    if (jy == NULL || !jy->enable) return -1;

    // 发送保存命令：FF AA 00 00 00
    uint8_t cmd[5] = {0xFF, 0xAA, 0x00, 0x00, 0x00};
    
    // 【关键修改】调用你提供的串口2发送函数
    RFID_SendCommand2(cmd, 5); 

    // 延时处理，确保传感器保存完成
    JY901B_DELAY_MS_XXX(200); 

    return 0;
}

/**
 * @brief 设置波特率
 */
int8_t JY901B_SetBaudRate(JY901B_t* jy, uint8_t baud_code)
{
    if (jy == NULL || !jy->enable) return -1;
    if (baud_code < 1 || baud_code > 7) return -1;

    if (JY901B_UnlockRegister(jy) != 0) return -1;
    if (JY901B_SendCommand(jy, JY901B_REG_BAUD, (uint16_t)baud_code) != 0) return -1;
    if (JY901B_SaveConfig(jy) != 0) return -1;

    return 0;
}

/**
 * @brief 设置输出频率
 */
int8_t JY901B_SetOutputRate(JY901B_t* jy, uint8_t rate_code)
{
    if (jy == NULL || !jy->enable) return -1;
    // 输出频率代码范围检查：1-13，但跳过10 (根据原代码逻辑)
    if (rate_code < 1 || rate_code > 13 || rate_code == 10) return -1;

    if (JY901B_UnlockRegister(jy) != 0) return -1;
    if (JY901B_SendCommand(jy, JY901B_REG_RRATE, (uint16_t)rate_code) != 0) return -1;
    if (JY901B_SaveConfig(jy) != 0) return -1;

    return 0;
}

/**
 * @brief 开始手动校准
 */
int8_t JY901B_StartManualCalibration(JY901B_t* jy)
{
    if (jy == NULL || !jy->enable) return -1;

    if (JY901B_UnlockRegister(jy) != 0) return -1;
    // 发送进入手动校准命令
    if (JY901B_SendCommand(jy, JY901B_REG_MANUALCALI, 0x0001) != 0) return -1;
    if (JY901B_SaveConfig(jy) != 0) return -1;

    return 0;
}

/**
 * @brief 停止手动校准
 */
int8_t JY901B_StopManualCalibration(JY901B_t* jy)
{
    if (jy == NULL || !jy->enable) return -1;

    if (JY901B_UnlockRegister(jy) != 0) return -1;
    // 发送退出手动校准命令
    if (JY901B_SendCommand(jy, JY901B_REG_MANUALCALI, 0x0004) != 0) return -1;
    if (JY901B_SaveConfig(jy) != 0) return -1;

    return 0;
}

/**
 * @brief Z轴角度归零
 */
int8_t JY901B_ResetYaw(JY901B_t* jy)
{
    if (jy == NULL || !jy->enable) return -1;

    if (JY901B_UnlockRegister(jy) != 0) return -1;
    // 发送Z轴角度归零命令
    if (JY901B_SendCommand(jy, JY901B_REG_CALIYAW, 0x0000) != 0) return -1;
    if (JY901B_SaveConfig(jy) != 0) return -1;

    return 0;
}

/* Private functions ---------------------------------------------------------*/

// 获取时间戳的辅助函数
static uint32_t JY901B_GetTick(JY901B_t *jy)
{
    if (jy && jy->get_tick_func) {
        return jy->get_tick_func();
    }
    return 0;
}

/**
 * @brief 计算校验和
 */
static uint8_t JY901B_CalculateChecksum(uint8_t *data, uint8_t length)
{
    uint8_t checksum = 0;
    for (uint8_t i = 0; i < length; i++)
    {
        checksum += data[i];
    }
    return checksum;
}

/**
 * @brief 解析角速度数据包
 */
static int8_t JY901B_ParseGyroPacket(JY901B_t *jy, uint8_t *packet)
{
    // 角速度数据包格式与 HWT101 相同
    jy->data.gyro_z_raw = JY901B_ConvertGyroData(packet[4], packet[5]);
    jy->data.gyro_z = JY901B_ConvertGyroData(packet[6], packet[7]);

    // 更新时间戳和有效标志
    jy->data.timestamp = JY901B_GetTick(jy);
    jy->data.data_valid = 1;

    return 0;
}

/**
 * @brief 解析角度数据包
 */
static int8_t JY901B_ParseAnglePacket(JY901B_t *jy, uint8_t *packet)
{
    // 角度数据包格式与 HWT101 相同
    jy->data.yaw = JY901B_ConvertAngleData(packet[6], packet[7]);
    jy->data.version = (uint16_t)((packet[9] << 8) | packet[8]);

    // 更新时间戳和有效标志
    jy->data.timestamp = JY901B_GetTick(jy);
    jy->data.data_valid = 1;

    return 0;
}

/**
 * @brief 转换角速度数据
 */
static float JY901B_ConvertGyroData(uint8_t low, uint8_t high)
{
    int16_t raw_data = (int16_t)((high << 8) | low);
    // 维特协议：原始值 / 32768 * 量程(默认2000)
    float gyro_value = (float)raw_data / 32768.0f * 2000.0f;
    return gyro_value;
}

/**
 * @brief 转换角度数据
 */
static float JY901B_ConvertAngleData(uint8_t low, uint8_t high)
{
    int16_t raw_data = (int16_t)((high << 8) | low);
    // 维特协议：原始值 / 32768 * 180
    float angle_value = (float)raw_data / 32768.0f * 180.0f;
    return angle_value;
}

/**
 * @brief 发送命令到JY901B (核心修改: 使用串口2发送数组)
 */
static int8_t JY901B_SendCommand(JY901B_t *jy, uint8_t reg_addr, uint16_t data)
{
    if (jy == NULL) return -1;

    uint8_t data_low = (uint8_t)(data & 0xFF);
    uint8_t data_high = (uint8_t)((data >> 8) & 0xFF);

    // 组装5字节命令：0xFF 0xAA + 寄存器地址 + 数据低字节 + 数据高字节
    uint8_t cmd[5];
    cmd[0] = 0xFF;
    cmd[1] = 0xAA;
    cmd[2] = reg_addr;
    cmd[3] = data_low;
    cmd[4] = data_high;

    // 【关键修改】调用你提供的串口2发送函数
    RFID_SendCommand2(cmd, 5);

    // 延时处理
    JY901B_DELAY_MS_XXX(100);

    return 0;
}

/**
 * @brief 解锁寄存器 (核心修改: 使用串口2发送数组)
 */
static int8_t JY901B_UnlockRegister(JY901B_t *jy)
{
    if (jy == NULL) return -1;

    // 发送解锁序列：FF AA 69 88 B5
    uint8_t cmd[5] = {0xFF, 0xAA, 0x69, 0x88, 0xB5};

    // 【关键修改】调用你提供的串口2发送函数
    RFID_SendCommand2(cmd, 5);

    // 延时处理
    JY901B_DELAY_MS_XXX(100);

    return 0;
}
void imu_task(void)
{
//	  // 获取解析后的数据
        if (jy901b.data.data_valid)
        {
            float yaw = JY901B_GetYaw(&jy901b);
						float roz = JY901B_GetGyroZ(&jy901b);
            // 可以在这里打印出来看看，使用你自己的串口1打印函数
            my_USART1_Printf("Yaw: %.2f   %.2f\r\n", yaw,roz);
            
////            // 使用完后可以清除有效标志，等待下一次更新
//            jy901b.data.data_valid = 0; 
        }
//	
	
}
