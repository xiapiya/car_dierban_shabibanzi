
#include "imu_app.h"

float yaw = 0;

#define JY901B_DELAY_MS_XXX(ms) delay_ms(ms)
/* Private function prototypes -----------------------------------------------*/
static uint8_t JY901B_CalculateChecksum(uint8_t *data, uint8_t length);
static int8_t JY901B_ParseGyroPacket(JY901B_t *jy, uint8_t *packet);
static int8_t JY901B_ParseAnglePacket(JY901B_t *jy, uint8_t *packet);
static float JY901B_ConvertGyroData(uint8_t low, uint8_t high);
static float JY901B_ConvertAngleData(uint8_t low, uint8_t high);
// �ײ㷢�ͺ����Ķ����?
static int8_t JY901B_SendCommand(JY901B_t *jy, uint8_t reg_addr, uint16_t data);
static int8_t JY901B_UnlockRegister(JY901B_t *jy);
static uint32_t JY901B_GetTick(JY901B_t *jy);

/* Exported functions --------------------------------------------------------*/

/**
 * @brief ����JY901Bʵ��
 * @param get_tick_func: �������ϵͳtick��ȡ���������� my_get_sys_tick
 */
int8_t JY901B_Create(JY901B_t *jy, uint32_t (*get_tick_func)(void))
{
    // �������?
    if (jy == NULL)
    {
        return -1;
    }

    // ����tick��ȡ����
    jy->get_tick_func = get_tick_func;

    // ��ʼ�����ݽṹ
    jy->data.gyro_z_raw = 0.0f;
    jy->data.gyro_z = 0.0f;
    jy->data.yaw = 0.0f;
    jy->data.version = 0;
    jy->data.timestamp = 0;
    jy->data.data_valid = 0;

    // ��ʼ��״̬
    jy->state = JY901B_STATE_IDLE;
    jy->enable = 1;
    jy->rx_index = 0;

    // ����ڲ����ջ�����?
    memset(jy->rx_buffer, 0, JY901B_BUFFER_SIZE);

    return 0;
}

/**
 * @brief �����������ݻ�����
 * @note  ����ѭ���е��ã����봮��2���յ�������
 */
void JY901B_ProcessBuffer(JY901B_t *jy, uint8_t *buffer, uint16_t length)
{
    // �������?
    if (jy == NULL || buffer == NULL || length == 0)
    {
        return;
    }

    // ����Ƿ�ʹ��?
    if (!jy->enable)
    {
        return;
    }

    // �������յ�������
    for (uint16_t i = 0; i < length; i++)
    {
        uint8_t byte = buffer[i];

        // ״̬���������ݰ�
        switch (jy->state)
        {
        case JY901B_STATE_IDLE:
            // Ѱ�����ݰ�ͷ 0x55
            if (byte == JY901B_HEADER)
            {
                jy->rx_buffer[0] = byte;
                jy->rx_index = 1;
                jy->state = JY901B_STATE_RECEIVING;
            }
            break;

        case JY901B_STATE_RECEIVING:
            // �������ݰ�
            jy->rx_buffer[jy->rx_index] = byte;
            jy->rx_index++;

            // ����Ƿ�����������ݰ�
            if (jy->rx_index >= JY901B_PACKET_SIZE)
            {
                // ��֤У���?
                uint8_t calculated_checksum = JY901B_CalculateChecksum(jy->rx_buffer, JY901B_PACKET_SIZE - 1);
                uint8_t received_checksum = jy->rx_buffer[JY901B_PACKET_SIZE - 1];

                if (calculated_checksum == received_checksum)
                {
                    // У�����ȷ���������ݰ�?
                    uint8_t packet_type = jy->rx_buffer[1];

                    if (packet_type == JY901B_TYPE_GYRO)
                    {
                        JY901B_ParseGyroPacket(jy, jy->rx_buffer);
                    }
                    else if (packet_type == JY901B_TYPE_ANGLE)
                    {
                        JY901B_ParseAnglePacket(jy, jy->rx_buffer);
                    }
                    // JY901B ���м��ٶȰ� 0x51��������?�������������ӽ���

                    jy->state = JY901B_STATE_DATA_READY;
                }
                else
                {
                    // У��ʹ���?
                    jy->state = JY901B_STATE_ERROR;
                }

                // ���ý���״̬
                jy->rx_index = 0;
                jy->state = JY901B_STATE_IDLE; // ������һ������ص�����״�?Ѱ����һ����ͷ
            }
            break;

        default:
            jy->state = JY901B_STATE_IDLE;
            break;
        }
    }
}

/**
 * @brief ��ȡJY901B״̬
 */
JY901B_State_t JY901B_GetState(JY901B_t *jy)
{
    if (jy == NULL)
        return JY901B_STATE_ERROR;
    return jy->state;
}

/**
 * @brief ʹ��/ʧ��JY901B
 */
int8_t JY901B_Enable(JY901B_t *jy, uint8_t enable)
{
    if (jy == NULL)
        return -1;

    jy->enable = enable;

    // ���ʧ�ܣ�������ݺ�״̬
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
 * @brief ��ȡ���ٶ�Z
 */
float JY901B_GetGyroZ(JY901B_t *jy)
{
    if (jy == NULL || !jy->enable || !jy->data.data_valid)
        return 0.0f;
    return jy->data.gyro_z;
}

/**
 * @brief ��ȡƫ����
 */
float JY901B_GetYaw(JY901B_t *jy)
{
    if (jy == NULL || !jy->enable || !jy->data.data_valid)
        return 0.0f;
    return jy->data.yaw;
}

/**
 * @brief ��ȡ��������
 */
JY901B_Data_t *JY901B_GetData(JY901B_t *jy)
{
    if (jy == NULL || !jy->enable || !jy->data.data_valid)
        return NULL;
    return &(jy->data);
}

/* ���������÷�����غ����������޸ĵ�? */

/**
 * @brief ��������
 */
int8_t JY901B_SaveConfig(JY901B_t *jy)
{
    if (jy == NULL || !jy->enable)
        return -1;

    // ���ͱ������FF AA 00 00 00
    uint8_t cmd[5] = {0xFF, 0xAA, 0x00, 0x00, 0x00};

    // ���ؼ��޸ġ��������ṩ�Ĵ���2���ͺ���
    RFID_SendCommand2(cmd, 5);

    // ��ʱ������ȷ���������������?
    JY901B_DELAY_MS_XXX(200);

    return 0;
}

/**
 * @brief ���ò�����
 */
int8_t JY901B_SetBaudRate(JY901B_t *jy, uint8_t baud_code)
{
    if (jy == NULL || !jy->enable)
        return -1;
    if (baud_code < 1 || baud_code > 7)
        return -1;

    if (JY901B_UnlockRegister(jy) != 0)
        return -1;
    if (JY901B_SendCommand(jy, JY901B_REG_BAUD, (uint16_t)baud_code) != 0)
        return -1;
    if (JY901B_SaveConfig(jy) != 0)
        return -1;

    return 0;
}

/**
 * @brief �������Ƶ��?
 */
int8_t JY901B_SetOutputRate(JY901B_t *jy, uint8_t rate_code)
{
    if (jy == NULL || !jy->enable)
        return -1;
    // ���Ƶ�ʴ��뷶Χ��飺1-13��������10 (����ԭ�����߼�)
    if (rate_code < 1 || rate_code > 13 || rate_code == 10)
        return -1;

    if (JY901B_UnlockRegister(jy) != 0)
        return -1;
    if (JY901B_SendCommand(jy, JY901B_REG_RRATE, (uint16_t)rate_code) != 0)
        return -1;
    if (JY901B_SaveConfig(jy) != 0)
        return -1;

    return 0;
}

/**
 * @brief ��ʼ�ֶ�У׼
 */
int8_t JY901B_StartManualCalibration(JY901B_t *jy)
{
    if (jy == NULL || !jy->enable)
        return -1;

    if (JY901B_UnlockRegister(jy) != 0)
        return -1;
    // ���ͽ����ֶ�У׼����
    if (JY901B_SendCommand(jy, JY901B_REG_MANUALCALI, 0x0001) != 0)
        return -1;
    if (JY901B_SaveConfig(jy) != 0)
        return -1;

    return 0;
}

/**
 * @brief ֹͣ�ֶ�У׼
 */
int8_t JY901B_StopManualCalibration(JY901B_t *jy)
{
    if (jy == NULL || !jy->enable)
        return -1;

    if (JY901B_UnlockRegister(jy) != 0)
        return -1;
    // �����˳��ֶ�У׼����
    if (JY901B_SendCommand(jy, JY901B_REG_MANUALCALI, 0x0004) != 0)
        return -1;
    if (JY901B_SaveConfig(jy) != 0)
        return -1;

    return 0;
}

/**
 * @brief Z��Ƕȹ���?
 */
int8_t JY901B_ResetYaw(JY901B_t *jy)
{
    if (jy == NULL || !jy->enable)
        return -1;

    if (JY901B_UnlockRegister(jy) != 0)
        return -1;
    // ����Z��Ƕȹ�������?
    if (JY901B_SendCommand(jy, JY901B_REG_CALIYAW, 0x0000) != 0)
        return -1;
    if (JY901B_SaveConfig(jy) != 0)
        return -1;

    return 0;
}

/* Private functions ---------------------------------------------------------*/

// ��ȡʱ����ĸ�������?
static uint32_t JY901B_GetTick(JY901B_t *jy)
{
    if (jy && jy->get_tick_func)
    {
        return jy->get_tick_func();
    }
    return 0;
}

/**
 * @brief ����У���?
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
 * @brief �������ٶ����ݰ�
 */
static int8_t JY901B_ParseGyroPacket(JY901B_t *jy, uint8_t *packet)
{
    // ���ٶ����ݰ���ʽ�� HWT101 ��ͬ
    jy->data.gyro_z_raw = JY901B_ConvertGyroData(packet[4], packet[5]);
    jy->data.gyro_z = JY901B_ConvertGyroData(packet[6], packet[7]);

    // ����ʱ�������Ч���?
    jy->data.timestamp = JY901B_GetTick(jy);
    jy->data.data_valid = 1;

    return 0;
}

/**
 * @brief �����Ƕ����ݰ�
 */
static int8_t JY901B_ParseAnglePacket(JY901B_t *jy, uint8_t *packet)
{
    // �Ƕ����ݰ���ʽ�� HWT101 ��ͬ
    jy->data.yaw = JY901B_ConvertAngleData(packet[6], packet[7]);
    jy->data.version = (uint16_t)((packet[9] << 8) | packet[8]);

    // ����ʱ�������Ч���?
    jy->data.timestamp = JY901B_GetTick(jy);
    jy->data.data_valid = 1;

    return 0;
}

/**
 * @brief ת�����ٶ�����
 */
static float JY901B_ConvertGyroData(uint8_t low, uint8_t high)
{
    int16_t raw_data = (int16_t)((high << 8) | low);
    // ά��Э�飺ԭʼֵ / 32768 * ����(Ĭ��2000)
    float gyro_value = (float)raw_data / 32768.0f * 2000.0f;
    return gyro_value;
}

/**
 * @brief ת���Ƕ�����
 */
static float JY901B_ConvertAngleData(uint8_t low, uint8_t high)
{
    int16_t raw_data = (int16_t)((high << 8) | low);
    // ά��Э�飺ԭʼֵ / 32768 * 180
    float angle_value = (float)raw_data / 32768.0f * 180.0f;
    return angle_value;
}

/**
 * @brief �������JY901B (�����޸�: ʹ�ô���2��������)
 */
static int8_t JY901B_SendCommand(JY901B_t *jy, uint8_t reg_addr, uint16_t data)
{
    if (jy == NULL)
        return -1;

    uint8_t data_low = (uint8_t)(data & 0xFF);
    uint8_t data_high = (uint8_t)((data >> 8) & 0xFF);

    // ��װ5�ֽ����0xFF 0xAA + �Ĵ�����ַ + ���ݵ��ֽ� + ���ݸ��ֽ�
    uint8_t cmd[5];
    cmd[0] = 0xFF;
    cmd[1] = 0xAA;
    cmd[2] = reg_addr;
    cmd[3] = data_low;
    cmd[4] = data_high;

    // ���ؼ��޸ġ��������ṩ�Ĵ���2���ͺ���
    RFID_SendCommand2(cmd, 5);

    // ��ʱ����
    JY901B_DELAY_MS_XXX(100);

    return 0;
}

/**
 * @brief �����Ĵ��� (�����޸�: ʹ�ô���2��������)
 */
static int8_t JY901B_UnlockRegister(JY901B_t *jy)
{
    if (jy == NULL)
        return -1;

    // ���ͽ������У�FF AA 69 88 B5
    uint8_t cmd[5] = {0xFF, 0xAA, 0x69, 0x88, 0xB5};

    // ���ؼ��޸ġ��������ṩ�Ĵ���2���ͺ���
    RFID_SendCommand2(cmd, 5);

    // ��ʱ����
    JY901B_DELAY_MS_XXX(100);

    return 0;
}
/**
 * @brief ��ȡ��ġ��Զ���? 0 �ȡ��Ƕ�
 */
float Get_My_Car_Yaw(void)
{
    float raw_yaw = JY901B_GetYaw(&jy901b);
    float final_yaw = raw_yaw - yaw_offset;

    // ��֤�Ƕ��� -180 �� 180 ֮��ѭ����
    if (final_yaw > 180.0f)
        final_yaw -= 360.0f;
    if (final_yaw < -180.0f)
        final_yaw += 360.0f;

    return final_yaw;
}
// void imu_task(void)
//{
//////	  // ��ȡ�����������?
//        if (jy901b.data.data_valid)
//        {
//            yaw = Get_My_Car_Yaw();
////						float roz = JY901B_GetGyroZ(&jy901b);
//            // �����������ӡ����������ʹ�����Լ��Ĵ���?1��ӡ����
//            my_USART1_Printf("Yaw: %.2f\r\n", yaw);
//
////            // ʹ�������������Ч��־���ȴ���һ�θ���?
//            jy901b.data.data_valid = 0;
//        }
//
//
//}
void imu_task(void)
{
    if (jy901b.data.data_valid)
    {
        float raw_yaw = JY901B_GetYaw(&jy901b); // 原始值
        yaw = Get_My_Car_Yaw();                  // 去偏移后的值

        //        my_USART1_Printf("Raw: %.2f, Final: %.2f\r\n", raw_yaw, yaw);

        jy901b.data.data_valid = 0;
    }
}