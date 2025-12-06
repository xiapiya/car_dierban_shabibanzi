#include "sensor_iic.h"

//unsigned char Digtal;
//unsigned char Anolog[8]={0};
//unsigned char rx_buff[256]={0};
//unsigned char Normal[8]={0};

//void Sensor_Task(void)
//{
//	
//	//获取传感器归一化结果
//			IIC_Anolog_Normalize(0xff);//所有通道归一化都打开
//			delay_ms(10);//设置完，需要等上一会。stm8的运算速度没stm32快，等一下，让传感器把数据刷新一下。
//			if(IIC_Get_Anolog(Normal,8)){
//			my_USART1_Printf("Normalize %d-%d-%d-%d-%d-%d-%d-%d\r\n",Normal[0],Normal[1],Normal[2],Normal[3],Normal[4],Normal[5],Normal[6],Normal[7]);

//			}
//	
//}


unsigned char Digtal;
unsigned char Anolog[8]={0};
unsigned char rx_buff[256]={0};
unsigned char Normal[8]={0};

// (竖起耳朵) 喵！新增的变量在这里~ ?
float gray_weights[8] = {-4.0f, -3.0f, -2.0f, -1.0f, 1.0f, 2.0f, 3.0f, 4.0f}; // 8路灰度通道权重表
float g_line_position_error = 0.0f; // 循迹误差值，记得初始化哦~ ??

// 删掉那些调试打印，保留关键信息
void Sensor_Task(void)
{
    Digtal = ~IIC_Get_Digtal();
    
    float weighted_sum = 0.0f;
    unsigned char black_line_count = 0;
    
    for(unsigned char i = 0; i < 8; i++)
    {
        if((Digtal >> i) & 0x01) 
        {
            weighted_sum += gray_weights[i];
            black_line_count++;
        }
    }
    
    if(black_line_count > 0)
    {
        g_line_position_error = weighted_sum / (float)black_line_count;
    }
    else
    {
        g_line_position_error = 0.0f; // 丢线处理
    }
    
    // 用整数方式打印
    int error_x100 = (int)(g_line_position_error * 100);
//    my_USART1_Printf("Error: %d, Count: %d\r\n", error_x100, black_line_count);
}