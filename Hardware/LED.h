#ifndef __LED_H
#define __LED_H

#include "stm32f10x.h"

// 函数声明
void LED_Init(void);
void LED_On(void);     // LED亮（低电平）
void LED_Off(void);    // LED灭（高电平）
void LED_Toggle(void); // LED状态切换

#endif

