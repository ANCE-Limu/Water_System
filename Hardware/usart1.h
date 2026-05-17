#ifndef __SERIAL_H_
#define __SERIAL_H_
#include <stdio.h>

void Serial_Init(void);
void USART_Byte(uint8_t Byte);
uint16_t USART_Receive(void);
void USART_array(uint8_t *Byte, uint16_t data);
void USART_String(char *Byte);
uint32_t USART_Pow(uint32_t x, uint32_t y);
void USART_Number(uint32_t Byte, uint8_t data);
void Serial_Printf(char *format, ...);
uint8_t Serial_GetRxFlag(void);
uint8_t Serial_GetRxData(void);

extern uint8_t Serial_RxPacket[];
extern uint8_t Serial_RxFlag;
extern u8  USART_RX_BUF[];
extern u16 USART_RX_STA;

// 新增函数声明
void process_serial_data(void);

#endif
