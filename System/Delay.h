#ifndef __DELAY_H
#define __DELAY_H

#include <stdint.h>
#include <stdbool.h>
#include "stm32f10x.h"

// 阻塞延时函数
void Delay_us(uint32_t us);
void Delay_ms(uint32_t ms);
void Delay_s(uint32_t s);

// 非阻塞延时结构体和函数
typedef struct {
    uint32_t start_time;
    uint32_t delay_time;
    bool is_running;
} DelayNonBlocking_t;

void DelayNB_Init(DelayNonBlocking_t *delay, uint32_t delay_time);
bool DelayNB_IsComplete(DelayNonBlocking_t *delay);

// SysTick相关函数
void SysTick_Init(void);
uint32_t GetCurrentTimeUs(void);
bool DelayNB_IsComplete(DelayNonBlocking_t *delay);

// 添加DelayNB_GetTick函数定义（与GetCurrentTimeUs功能相同）
#define DelayNB_GetTick() GetCurrentTimeUs()

#endif
