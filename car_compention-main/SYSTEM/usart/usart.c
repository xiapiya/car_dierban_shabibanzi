#include "usart.h"

// ==========================================
// 变量定义区
// ==========================================

// --- 串口1 (USART1) ---
static uint8_t UART1_DMA_Rx_Buffer[UART_RX_LEN_MAX]; // 硬件默默工作的区域 (Static)
uint8_t UART1_Proc_Buffer[UART_RX_LEN_MAX];          // 主人处理的货架 (Public)
uint8_t UART1_Proc_Flag = 0;                         // 到货通知旗
uint16_t UART1_Proc_Size = 0;                        // 货物大小

// --- 串口2 (USART2) ---
static uint8_t UART2_DMA_Rx_Buffer[UART_RX_LEN_MAX]; // 硬件默默工作的区域 (Static)
uint8_t UART2_Proc_Buffer[UART_RX_LEN_MAX];          // 主人处理的货架 (Public)
uint8_t UART2_Proc_Flag = 0;                         // 到货通知旗
uint16_t UART2_Proc_Size = 0;                        // 货物大小

// ==========================================
// 内部函数：配置 DMA
// ==========================================

// 配置 USART1_RX -> DMA2_Stream2_Channel4
static void USART1_DMA_Config(void)
{
    DMA_InitTypeDef DMA_InitStructure;

    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_DMA2, ENABLE);

    DMA_DeInit(DMA2_Stream2);
    while (DMA_GetCmdStatus(DMA2_Stream2) != DISABLE);

    DMA_InitStructure.DMA_Channel = DMA_Channel_4;
    DMA_InitStructure.DMA_PeripheralBaseAddr = (uint32_t)&USART1->DR;
    // 【重点】DMA 目的地是那个 static 的硬件缓冲区
    DMA_InitStructure.DMA_Memory0BaseAddr = (uint32_t)UART1_DMA_Rx_Buffer;
    DMA_InitStructure.DMA_DIR = DMA_DIR_PeripheralToMemory;
    DMA_InitStructure.DMA_BufferSize = UART_RX_LEN_MAX;
    DMA_InitStructure.DMA_PeripheralInc = DMA_PeripheralInc_Disable;
    DMA_InitStructure.DMA_MemoryInc = DMA_MemoryInc_Enable;
    DMA_InitStructure.DMA_PeripheralDataSize = DMA_PeripheralDataSize_Byte;
    DMA_InitStructure.DMA_MemoryDataSize = DMA_MemoryDataSize_Byte;
    DMA_InitStructure.DMA_Mode = DMA_Mode_Normal;
    DMA_InitStructure.DMA_Priority = DMA_Priority_Medium;
    DMA_InitStructure.DMA_FIFOMode = DMA_FIFOMode_Disable;
    DMA_InitStructure.DMA_FIFOThreshold = DMA_FIFOThreshold_Full;
    DMA_InitStructure.DMA_MemoryBurst = DMA_MemoryBurst_Single;
    DMA_InitStructure.DMA_PeripheralBurst = DMA_PeripheralBurst_Single;

    DMA_Init(DMA2_Stream2, &DMA_InitStructure);
    DMA_Cmd(DMA2_Stream2, ENABLE);
}

// 配置 USART2_RX -> DMA1_Stream5_Channel4
static void USART2_DMA_Config(void)
{
    DMA_InitTypeDef DMA_InitStructure;

    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_DMA1, ENABLE);

    DMA_DeInit(DMA1_Stream5);
    while (DMA_GetCmdStatus(DMA1_Stream5) != DISABLE);

    DMA_InitStructure.DMA_Channel = DMA_Channel_4;
    DMA_InitStructure.DMA_PeripheralBaseAddr = (uint32_t)&USART2->DR;
    // 【重点】DMA 目的地是那个 static 的硬件缓冲区
    DMA_InitStructure.DMA_Memory0BaseAddr = (uint32_t)UART2_DMA_Rx_Buffer;
    DMA_InitStructure.DMA_DIR = DMA_DIR_PeripheralToMemory;
    DMA_InitStructure.DMA_BufferSize = UART_RX_LEN_MAX;
    DMA_InitStructure.DMA_PeripheralInc = DMA_PeripheralInc_Disable;
    DMA_InitStructure.DMA_MemoryInc = DMA_MemoryInc_Enable;
    DMA_InitStructure.DMA_PeripheralDataSize = DMA_PeripheralDataSize_Byte;
    DMA_InitStructure.DMA_MemoryDataSize = DMA_MemoryDataSize_Byte;
    DMA_InitStructure.DMA_Mode = DMA_Mode_Normal;
    DMA_InitStructure.DMA_Priority = DMA_Priority_Medium;
    DMA_InitStructure.DMA_FIFOMode = DMA_FIFOMode_Disable;
    DMA_InitStructure.DMA_FIFOThreshold = DMA_FIFOThreshold_Full;
    DMA_InitStructure.DMA_MemoryBurst = DMA_MemoryBurst_Single;
    DMA_InitStructure.DMA_PeripheralBurst = DMA_PeripheralBurst_Single;

    DMA_Init(DMA1_Stream5, &DMA_InitStructure);
    DMA_Cmd(DMA1_Stream5, ENABLE);
}

// ==========================================
// 初始化函数
// ==========================================

void uart_init(u32 bound)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    USART_InitTypeDef USART_InitStructure;
    NVIC_InitTypeDef NVIC_InitStructure;

    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE);
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1, ENABLE);

    // PA9 TX, PA10 RX
    GPIO_PinAFConfig(GPIOA, GPIO_PinSource9, GPIO_AF_USART1);
    GPIO_PinAFConfig(GPIOA, GPIO_PinSource10, GPIO_AF_USART1);

    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_9 | GPIO_Pin_10;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    USART_InitStructure.USART_BaudRate = bound;
    USART_InitStructure.USART_WordLength = USART_WordLength_8b;
    USART_InitStructure.USART_StopBits = USART_StopBits_1;
    USART_InitStructure.USART_Parity = USART_Parity_No;
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;
    USART_Init(USART1, &USART_InitStructure);

    // 1. 开启 DMA 接收请求
    USART_DMACmd(USART1, USART_DMAReq_Rx, ENABLE);
    // 2. 配置 DMA
    USART1_DMA_Config();
    // 3. 开启空闲中断 (IDLE)
    USART_ITConfig(USART1, USART_IT_IDLE, ENABLE);

    USART_Cmd(USART1, ENABLE);

    NVIC_InitStructure.NVIC_IRQChannel = USART1_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 3;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 3;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);
}

void uart2_init(u32 bound)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    USART_InitTypeDef USART_InitStructure;
    NVIC_InitTypeDef NVIC_InitStructure;

    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE);
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART2, ENABLE);
	  // 先将PA2(TX)配置为推挽输出并拉高，防止上电乱码
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_2;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_OUT;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;
    GPIO_Init(GPIOA, &GPIO_InitStructure);
    GPIO_SetBits(GPIOA, GPIO_Pin_2);  // TX拉高（串口空闲状态）
    
    // 短暂延时，确保电平稳定
    for(volatile int i = 0; i < 1000; i++);

    // PA2 TX, PA3 RX
    GPIO_PinAFConfig(GPIOA, GPIO_PinSource2, GPIO_AF_USART2);
    GPIO_PinAFConfig(GPIOA, GPIO_PinSource3, GPIO_AF_USART2);

    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_2 | GPIO_Pin_3;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    USART_InitStructure.USART_BaudRate = bound;
    USART_InitStructure.USART_WordLength = USART_WordLength_8b;
    USART_InitStructure.USART_StopBits = USART_StopBits_1;
    USART_InitStructure.USART_Parity = USART_Parity_No;
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;
    USART_Init(USART2, &USART_InitStructure);

    // 1. 开启 DMA 接收请求
    USART_DMACmd(USART2, USART_DMAReq_Rx, ENABLE);
    // 2. 配置 DMA
    USART2_DMA_Config();
    // 3. 开启空闲中断 (IDLE)
    USART_ITConfig(USART2, USART_IT_IDLE, ENABLE);

    USART_Cmd(USART2, ENABLE);

    NVIC_InitStructure.NVIC_IRQChannel = USART2_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 3;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 3;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);
}

// ==========================================
// 中断服务函数 (负责搬运到待处理区)
// ==========================================

void USART1_IRQHandler(void)
{
    uint32_t temp;
    uint16_t curr_len;

    if (USART_GetITStatus(USART1, USART_IT_IDLE) != RESET)
    {
        temp = USART1->SR;
        temp = USART1->DR;
        (void)temp;

        DMA_Cmd(DMA2_Stream2, DISABLE);
        
        // ?? 修改这里！清除 Stream2 的所有标志位
        DMA_ClearFlag(DMA2_Stream2, 
                      DMA_FLAG_TCIF2 |   // 传输完成
                      DMA_FLAG_HTIF2 |   // 半传输
                      DMA_FLAG_TEIF2 |   // 传输错误
                      DMA_FLAG_DMEIF2 |  // 直接模式错误
                      DMA_FLAG_FEIF2);   // FIFO错误

        curr_len = UART_RX_LEN_MAX - DMA_GetCurrDataCounter(DMA2_Stream2);

        if (curr_len > 0)
        {
            memcpy(UART1_Proc_Buffer, UART1_DMA_Rx_Buffer, curr_len);
            UART1_Proc_Size = curr_len;
            UART1_Proc_Flag = 1;
        }

        memset(UART1_DMA_Rx_Buffer, 0, UART_RX_LEN_MAX);
        DMA_SetCurrDataCounter(DMA2_Stream2, UART_RX_LEN_MAX);
        DMA_Cmd(DMA2_Stream2, ENABLE);
    }
}

void USART2_IRQHandler(void)
{
    uint32_t temp;
    uint16_t curr_len;

    if (USART_GetITStatus(USART2, USART_IT_IDLE) != RESET)
    {
        temp = USART2->SR;
        temp = USART2->DR;
        (void)temp;

        DMA_Cmd(DMA1_Stream5, DISABLE);
        
        // 修改：正确清除 Stream5 的所有相关标志位
        DMA_ClearFlag(DMA1_Stream5, 
                      DMA_FLAG_TCIF5 | 
                      DMA_FLAG_HTIF5 | 
                      DMA_FLAG_TEIF5 | 
                      DMA_FLAG_DMEIF5 | 
                      DMA_FLAG_FEIF5);

        curr_len = UART_RX_LEN_MAX - DMA_GetCurrDataCounter(DMA1_Stream5);

        if (curr_len > 0)
        {
            memcpy(UART2_Proc_Buffer, UART2_DMA_Rx_Buffer, curr_len);
            UART2_Proc_Size = curr_len;
            UART2_Proc_Flag = 1;
        }

        memset(UART2_DMA_Rx_Buffer, 0, UART_RX_LEN_MAX);
        DMA_SetCurrDataCounter(DMA1_Stream5, UART_RX_LEN_MAX);
        DMA_Cmd(DMA1_Stream5, ENABLE);
    }
}

// ==========================================
// 任务处理函数 (完全照抄主人的逻辑喵！)
// ==========================================

// 串口1处理任务
void UART_TASK(void)
{
    // 1. 检查"到货通知旗"
    if (UART1_Proc_Flag == 0)
        return; // 旗子没举起来，说明没新货，直接返回

    // 2. 放下旗子，表示我们已经注意到新货了
    UART1_Proc_Flag = 0;

    // 3. 处理 "待处理货架" (Proc_Buffer) 中的数据
    

    
    my_USART1_Printf("Master, UART1 Data: %s\r\n", UART1_Proc_Buffer);

    // 4. 清空"待处理货架"，为下次接收做准备
    memset(UART1_Proc_Buffer, 0, sizeof(UART1_Proc_Buffer));

}

// 串口2处理任务
void UART_TASK2(void)
{
    // 1. 检查"到货通知旗"
    if (UART2_Proc_Flag == 0)
        return; // 旗子没举起来，说明没新货，直接返回
    
    // 2. 放下旗子
    UART2_Proc_Flag = 0;

    // 3. 处理 "待处理货架" (Proc_Buffer) 中的数据
    
    // 调用驱动库解析函数
    JY901B_ProcessBuffer(&jy901b, UART2_Proc_Buffer, UART2_Proc_Size);
//    
    // 或者打印出来看看
 //   my_USART2_Printf("Master, UART2 Data: %s\r\n", UART2_Proc_Buffer);

    // 4. 清空"待处理货架"，为下次接收做准备
    memset(UART2_Proc_Buffer, 0, sizeof(UART2_Proc_Buffer));
    UART2_Proc_Size = 0;
}

// ==========================================
// 发送函数工具
// ==========================================

int my_USART1_Printf(const char *format, ...)
{
    char buffer[512];
    va_list arg;
    int len, i;

    va_start(arg, format);
    len = vsnprintf(buffer, sizeof(buffer), format, arg);
    va_end(arg);

    for (i = 0; i < len; i++)
    {
        while (USART_GetFlagStatus(USART1, USART_FLAG_TXE) == RESET);
        USART_SendData(USART1, buffer[i]);
    }
    while (USART_GetFlagStatus(USART1, USART_FLAG_TC) != SET);
    return len;
}

int my_USART2_Printf(const char *format, ...)
{
    char buffer[512];
    va_list arg;
    int len, i;

    va_start(arg, format);
    len = vsnprintf(buffer, sizeof(buffer), format, arg);
    va_end(arg);

    for (i = 0; i < len; i++)
    {
        while (USART_GetFlagStatus(USART2, USART_FLAG_TXE) == RESET);
        USART_SendData(USART2, buffer[i]);
    }
    while (USART_GetFlagStatus(USART2, USART_FLAG_TC) != SET);
    return len;
}

void RFID_SendCommand(const uint8_t *cmd, uint8_t len)
{
    uint8_t i;
    for (i = 0; i < len; i++) {
        while (USART_GetFlagStatus(USART1, USART_FLAG_TXE) == RESET);
        USART_SendData(USART1, cmd[i]);
    }
    while (USART_GetFlagStatus(USART1, USART_FLAG_TC) == RESET);
}

void RFID_SendCommand2(const uint8_t *cmd, uint8_t len)
{
    uint8_t i;
    for (i = 0; i < len; i++) {
        while (USART_GetFlagStatus(USART2, USART_FLAG_TXE) == RESET);
        USART_SendData(USART2, cmd[i]);
    }
    while (USART_GetFlagStatus(USART2, USART_FLAG_TC) == RESET);
}
