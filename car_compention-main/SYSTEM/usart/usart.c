
#include "usart.h"	


//串口接收相关变量
#define UART_RX_BUFFER_SIZE 125
uint8_t uart_rx_buffer[UART_RX_BUFFER_SIZE];//接收缓存区
uint16_t uart_rx_index;//接收指针
//超时相关变量
#define UART_TIMEOUT_MS 100
// 串口1专属超时计数器
static volatile uint32_t uart1_last_rx_tick = 0;

// 串口接收相关变量（不变）
#define UART_RX_BUFFER_SIZE2 125 // 你可能忘了定义这个，但假设它也是125
uint8_t uart_rx_buffer2[UART_RX_BUFFER_SIZE2];  // 接收缓存区
uint16_t uart_rx_index2;  // 接收指针
// 超时相关变量（不变）
#define UART_TIMEOUT_MS2 10


// 串口2专属超时计数器
static volatile uint32_t uart2_last_rx_tick = 0;

void uart_init(u32 bound)
{
  // GPIO端口设置
  GPIO_InitTypeDef GPIO_InitStructure;
	USART_InitTypeDef USART_InitStructure;
	NVIC_InitTypeDef NVIC_InitStructure;
	
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA,ENABLE); //使能GPIOA时钟
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1,ENABLE);//使能USART1时钟
 
	// 串口1对应引脚复用映射
	GPIO_PinAFConfig(GPIOA,GPIO_PinSource9,GPIO_AF_USART1); //GPIOA9复用为USART1
	GPIO_PinAFConfig(GPIOA,GPIO_PinSource10,GPIO_AF_USART1); //GPIOA10复用为USART1
	
	//USART1端口配置
  GPIO_InitStructure.GPIO_Pin = GPIO_Pin_9 | GPIO_Pin_10; //GPIOA9与GPIOA10
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;//复用功能
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;	//速度50MHz
	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP; //推挽复用输出
	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP; //上拉
	GPIO_Init(GPIOA,&GPIO_InitStructure); //初始化PA9，PA10

  //USART1 初始化设置
	USART_InitStructure.USART_BaudRate = bound;//波特率设置
	USART_InitStructure.USART_WordLength = USART_WordLength_8b;//字长为8位数据格式
	USART_InitStructure.USART_StopBits = USART_StopBits_1;//一个停止位
	USART_InitStructure.USART_Parity = USART_Parity_No;//无奇偶校验位
	USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;//无硬件数据流控制
	USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;	//收发模式
  USART_Init(USART1, &USART_InitStructure); //初始化串口1
	
  USART_Cmd(USART1, ENABLE);  //使能串口1 
	
	USART_ClearFlag(USART1, USART_FLAG_TC);
	
	USART_ITConfig(USART1, USART_IT_RXNE, ENABLE);//开启相关中断

	//Usart1 NVIC 配置
  NVIC_InitStructure.NVIC_IRQChannel = USART1_IRQn;//串口1中断通道
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority=3;//抢占优先级3
	NVIC_InitStructure.NVIC_IRQChannelSubPriority =3;		//子优先级3
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;			//IRQ通道使能
	NVIC_Init(&NVIC_InitStructure);	//根据指定的参数初始化VIC寄存器

}

void USART1_IRQHandler(void)                	//串口1中断服务程序
{
	
	if(USART_GetITStatus(USART1, USART_IT_RXNE) != RESET)  //接收中断
	{
		 //记录当前时间
       uart1_last_rx_tick = system_tick;
       //把数据存入数组
       uart_rx_buffer[uart_rx_index++] = USART_ReceiveData(USART1);
  } 
} 

// 格式化串口打印函数
int my_USART1_Printf(const char *format, ...)
{
    char buffer[512];  // 临时存储格式化后的字符串
    va_list arg;       // 处理可变参数
    int len;           // 最终字符串长度
    int i;

    va_start(arg, format);
    // 格式化字符串到buffer
    len = vsnprintf(buffer, sizeof(buffer), format, arg);
    va_end(arg);

    // 通过USART2发送buffer中的内容
    for(i = 0; i < len; i++)
    {
        while(USART_GetFlagStatus(USART1, USART_FLAG_TXE) == RESET);
        USART_SendData(USART1, buffer[i]);
    }

    // 等待发送完成
   while(USART_GetFlagStatus(USART1,USART_FLAG_TC)!=SET);//等待发送结束

   return len;
}

// 串口2发送函数(非格式化发送 适用于设备之间的串口通讯)
void RFID_SendCommand(const uint8_t *cmd, uint8_t len)
{
		uint8_t i =0;

    for (i = 0; i < len; i++) {
        while (USART_GetFlagStatus(USART1, USART_FLAG_TXE) == RESET);
        USART_SendData(USART1, cmd[i]);
    }
    while (USART_GetFlagStatus(USART1, USART_FLAG_TC) == RESET);
}


/**
 * @brief USART2 初始化（**改动：从USART1到USART2，引脚PA2 TX / PA3 RX**）
 * @param bound: 波特率
 */
void uart2_init(u32 bound)
{
    // GPIO端口设置
    GPIO_InitTypeDef GPIO_InitStructure;
    USART_InitTypeDef USART_InitStructure;
    NVIC_InitTypeDef NVIC_InitStructure;
    
    // **改动：RCC时钟 - USART2挂APB1 + GPIOA**
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE);  // 使能GPIOA时钟
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART2, ENABLE);  // **改：APB1 for USART2**
 
    // **改动：串口2对应引脚复用映射 - PA2 TX / PA3 RX**
    GPIO_PinAFConfig(GPIOA, GPIO_PinSource2, GPIO_AF_USART2);  // **改：PA2 -> GPIO_AF_USART2**
    GPIO_PinAFConfig(GPIOA, GPIO_PinSource3, GPIO_AF_USART2);  // **改：PA3 -> GPIO_AF_USART2**
    
    // USART2端口配置
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_2 | GPIO_Pin_3;  // **改：PA2与PA3**
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;  // 复用功能
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;  // 速度50MHz
    GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;  // 推挽复用输出
    GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;  // 上拉
    GPIO_Init(GPIOA, &GPIO_InitStructure);  // 初始化PA2，PA3

    // **改动：USART2 初始化设置**
    USART_InitStructure.USART_BaudRate = bound;  // 波特率设置
    USART_InitStructure.USART_WordLength = USART_WordLength_8b;  // 字长为8位数据格式
    USART_InitStructure.USART_StopBits = USART_StopBits_1;  // 一个停止位
    USART_InitStructure.USART_Parity = USART_Parity_No;  // 无奇偶校验位
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;  // 无硬件数据流控制
    USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;  // 收发模式
    USART_Init(USART2, &USART_InitStructure);  // **改：初始化串口2**
    
    USART_Cmd(USART2, ENABLE);  // **改：使能串口2**
    
    USART_ClearFlag(USART2, USART_FLAG_TC);  // **改：清标志**
    
    USART_ITConfig(USART2, USART_IT_RXNE, ENABLE);  // **改：开启RXNE中断**

    // **改动：USART2 NVIC 配置**
    NVIC_InitStructure.NVIC_IRQChannel = USART2_IRQn;  // **改：串口2中断通道**
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 3;  // 抢占优先级3
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 3;  // 子优先级3
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;  // IRQ通道使能
    NVIC_Init(&NVIC_InitStructure);  // 根据指定的参数初始化VIC寄存器
}

/**
 * @brief USART2中断服务程序（**改动：从USART1到USART2**）
 */
void USART2_IRQHandler(void)  // **改：函数名为USART2_IRQHandler**
{    
    if (USART_GetITStatus(USART2, USART_IT_RXNE) != RESET)  // **改：接收中断 - USART2**
    {
        // 记录当前时间
        uart2_last_rx_tick = system_tick;
        // 把数据存入数组
        uart_rx_buffer2[uart_rx_index2++] = USART_ReceiveData(USART2);  // **改：USART2接收数据**
    } 
} 

/**
 * @brief 格式化串口打印函数（USART2版）
 * @param format: 格式字符串
 * @param ...: 可变参数
 * @retval 字符串长度
 */
int my_USART2_Printf(const char *format, ...)  // **改：函数名为my_USART2_Printf**
{
    char buffer[512];  // 临时存储格式化后的字符串
    va_list arg;  // 处理可变参数
    int len;  // 最终字符串长度
    int i;

    va_start(arg, format);
    // 格式化字符串到buffer
    len = vsnprintf(buffer, sizeof(buffer), format, arg);
    va_end(arg);

    // **改动：通过USART2发送buffer中的内容**
    for (i = 0; i < len; i++)
    {
        while (USART_GetFlagStatus(USART2, USART_FLAG_TXE) == RESET);  // **改：USART2 TXE**
        USART_SendData(USART2, buffer[i]);  // **改：USART2发送数据**
    }

    // 等待发送完成
    while (USART_GetFlagStatus(USART2, USART_FLAG_TC) != SET);  // **改：USART2 TC**

    return len;
}

/**
 * @brief 串口2发送函数（非格式化发送，适用于设备之间的串口通讯，如RFID）
 * @param cmd: 命令缓冲
 * @param len: 长度
 */
void RFID_SendCommand2(const uint8_t *cmd, uint8_t len)
{
    uint8_t i = 0;

    for (i = 0; i < len; i++) {
        while (USART_GetFlagStatus(USART2, USART_FLAG_TXE) == RESET);  // **改：USART2 TXE**
        USART_SendData(USART2, cmd[i]);  // **改：USART2发送**
    }
    while (USART_GetFlagStatus(USART2, USART_FLAG_TC) == RESET);  // **改：USART2 TC**
}


// 串口超时解析
void UART_TASK(void)
{

  if (uart_rx_index == 0)
      return;

  if (system_tick - uart1_last_rx_tick > UART_TIMEOUT_MS) 
	{
    // 清空接收缓冲区
			
		my_USART1_Printf("%s\r\n", uart_rx_buffer);
    memset(uart_rx_buffer, 0, uart_rx_index);
    uart_rx_index = 0;
  }
}

// 串口超时解析（不变，但打印用新函数）
void UART_TASK2(void)
{
    if (uart_rx_index2 == 0)
        return;

    if (system_tick - uart2_last_rx_tick > UART_TIMEOUT_MS2) 
    {
//        // 清空接收缓冲区
      

   // 将接收到的数据缓冲区交给驱动库解析
            JY901B_ProcessBuffer(&jy901b, uart_rx_buffer2, uart_rx_index2);
// my_USART1_Printf("%s\r\n", uart_rx_buffer2);  // **改：用my_USART2_Printf打印**
        memset(uart_rx_buffer2, 0, uart_rx_index2);
        uart_rx_index2 = 0;
    }
}

