#ifndef __BUZZER_H
#define __BUZZER_H

#include "stm32f10x.h"

// 函数声明
void Buzzer_Init(void);
void Buzzer_On(void);   // 蜂鸣器响（低电平）
void Buzzer_Off(void);  // 蜂鸣器不响（高电平）

#endif
