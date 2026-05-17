#include "stm32f10x.h"                  // Device header
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#define USART_REC_LEN  			1024  	//定义最大接收字节数

uint16_t Data;
uint8_t Serial_RxData;		//定义串口接收的数据变量
uint8_t Serial_RxFlag;		//定义串口接收的标志位变量
uint8_t Serial_RxPacket[1024] = {0};	//增大缓冲区
uint8_t Serial_RxFlag;
char USART_RX_BUF[USART_REC_LEN];     //接收缓冲,最大USART_REC_LEN个字节.
u16 USART_RX_STA = 0;       //接收状态标记	  

// 环形缓冲区
#define RX_BUFFER_SIZE 1024
uint8_t rx_buffer[RX_BUFFER_SIZE];
volatile uint16_t rx_read_pos = 0;
volatile uint16_t rx_write_pos = 0;
volatile uint8_t rx_idle_flag = 0;

void Serial_Init(void)
{
    RCC_APB2PeriphClockCmd(RCC_APB2ENR_USART1EN, ENABLE);
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);
	
    GPIO_InitTypeDef GPIO_InitStruct;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_InitStruct.GPIO_Pin = GPIO_Pin_9;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStruct);
    
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_IN_FLOATING;  // 改为浮空输入
    GPIO_InitStruct.GPIO_Pin = GPIO_Pin_10;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStruct);	 
	
    USART_InitTypeDef USART_InitStruct;
    USART_InitStruct.USART_BaudRate = 115200;
    USART_InitStruct.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStruct.USART_Mode = USART_Mode_Tx | USART_Mode_Rx;
    USART_InitStruct.USART_Parity = USART_Parity_No;
    USART_InitStruct.USART_StopBits = USART_StopBits_1;
    USART_InitStruct.USART_WordLength = USART_WordLength_8b;
    USART_Init(USART1, &USART_InitStruct);
	 
    /*中断输出配置*/
    USART_ITConfig(USART1, USART_IT_RXNE, ENABLE);			//开启串口接收数据的中断
    USART_ITConfig(USART1, USART_IT_IDLE, ENABLE);			//开启空闲中断
	
    /*NVIC中断分组*/
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);			//配置NVIC为分组2
	
    /*NVIC配置*/
    NVIC_InitTypeDef NVIC_InitStructure;					//定义结构体变量
    NVIC_InitStructure.NVIC_IRQChannel = USART1_IRQn;		//选择配置NVIC的USART1线
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;			//指定NVIC线路使能
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;	//指定NVIC线路的抢占优先级为1
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;		//指定NVIC线路的响应优先级为1
    NVIC_Init(&NVIC_InitStructure);		
    
    USART_Cmd(USART1, ENABLE);
    
    // 初始化环形缓冲区
    rx_read_pos = 0;
    rx_write_pos = 0;
    rx_idle_flag = 0;
}

void USART_Byte(uint8_t Byte)//程序向电脑发送一个字节
{
   USART_SendData(USART1, Byte);
   while (USART_GetFlagStatus(USART1, USART_FLAG_TXE) == RESET);
}

void USART_array(uint8_t *Byte, uint16_t data)//发送一个数组
{
   uint16_t i;
   for(i = 0; i < data; i++)
   {
       USART_Byte(Byte[i]);
   }
}

void USART_String(char* str) {
    while (*str) {
        while (USART_GetFlagStatus(USART1, USART_FLAG_TXE) == RESET);
        USART_SendData(USART1, *str++);
    }
}

uint32_t USART_Pow(uint32_t x, uint32_t y)
{
    uint32_t i = 1;
    while(y--)
    {
        i *= x;
    }
    return i;
}

void USART_Number(uint32_t Byte, uint8_t data)
{
    uint8_t i;
    for(i = 0; i < data; i++)
    {
        USART_Byte(Byte / USART_Pow(10, data - 1 - i) % 10 + '0');
    }
}

/**
  * 函    数：使用printf需要重定向的底层函数
  * 参    数：保持原始格式即可，无需变动
  * 返 回 值：保持原始格式即可，无需变动
  */
int fputc(int ch, FILE *f)
{
    USART_Byte(ch);			//将printf的底层重定向到自己的发送字节函数
    return ch;
}

/**
  * 函    数：自己封装的prinf函数
  * 参    数：format 格式化字符串
  * 参    数：... 可变的参数列表
  * 返 回 值：无
  */
void Serial_Printf(char *format, ...)
{
    char String[100];				//定义字符数组
    va_list arg;					//定义可变参数列表数据类型的变量arg
    va_start(arg, format);			//从format开始，接收参数列表到arg变量
    vsprintf(String, format, arg);	//使用vsprintf打印格式化字符串和参数列表到字符数组中
    va_end(arg);					//结束变量arg
    USART_String(String);		//串口发送字符数组（字符串）
}

uint16_t USART_Receive(void)//电脑向程序发送一个字节
{
    if(USART_GetFlagStatus(USART1, USART_FLAG_RXNE) == SET)
    {
        Data = USART_ReceiveData(USART1);
    }
    return Data;
}

uint8_t Serial_GetRxFlag(void)
{
    if (Serial_RxFlag == 1)			//如果标志位为1
    {
        Serial_RxFlag = 0;
        return 1;					//则返回1，并自动清零标志位
    }
    return 0;						//如果标志位为0，则返回0
}

/**
  * 函    数：获取串口接收的数据
  * 参    数：无
  * 返 回 值：接收的数据，范围：0~255
  */
uint8_t Serial_GetRxData(void)
{
    return Serial_RxData;			//返回接收的数据变量
}

// 从环形缓冲区读取数据到主缓冲区
// 在Serial.c中添加这个函数（如果还没有）
void process_serial_data(void)
{
    if (rx_idle_flag && (rx_read_pos != rx_write_pos)) {
        uint16_t i = 0;
        
        // 复制数据到主缓冲区
        while (rx_read_pos != rx_write_pos && i < sizeof(Serial_RxPacket) - 1) {
            Serial_RxPacket[i++] = rx_buffer[rx_read_pos];
            rx_read_pos = (rx_read_pos + 1) % RX_BUFFER_SIZE;
        }
        Serial_RxPacket[i] = '\0'; // 确保字符串结束
        
        rx_idle_flag = 0;
        Serial_RxFlag = 1;
    }
}

/**
  * 函    数：USART1中断函数
  * 参    数：无
  * 返 回 值：无
  */
void USART1_IRQHandler(void)
{
    if (USART_GetITStatus(USART1, USART_IT_RXNE) != RESET) {
        // 接收数据中断
        uint8_t data = USART_ReceiveData(USART1);
        
        // 写入环形缓冲区
        uint16_t next_write_pos = (rx_write_pos + 1) % RX_BUFFER_SIZE;
        if (next_write_pos != rx_read_pos) { // 缓冲区未满
            rx_buffer[rx_write_pos] = data;
            rx_write_pos = next_write_pos;
        }
        
        USART_ClearITPendingBit(USART1, USART_IT_RXNE);
    }
    
    if (USART_GetITStatus(USART1, USART_IT_IDLE) != RESET) {
        // 空闲中断 - 一帧数据接收完成
        volatile uint8_t temp;
        temp = USART1->SR;
        temp = USART1->DR; // 读取DR寄存器清除空闲中断标志
        
        rx_idle_flag = 1; // 设置空闲标志
        USART_ClearITPendingBit(USART1, USART_IT_IDLE);
    }
}
