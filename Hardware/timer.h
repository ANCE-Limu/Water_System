/**
  ******************************************************************************
  * @file    timer.h
  * @author  DeepSeek-AI
  * @date    2025-06-15
  * @version 1.0.0
  * @brief   基本定时器TIM6控制模块
  * @details
  *          (1) 提供TIM6定时器的初始化与中断控制
  *          (2) 支持异步通知机制
  *          (3) 可配置预分频值(PSC)和自动重载值(ARR)
  * @note    使用前需调用Timer_Init初始化并注册回调
  * @modify  2025-06-15 创建模块
  ******************************************************************************
**/

#ifndef __TIMER_H
#define __TIMER_H

#include "stm32f10x.h"  // 包含标准外设库

/*===================== 回调函数类型定义 =====================*/
typedef void (*Timer_Callback_t)(void);  // 定义定时器回调函数类型

/*===================== 外部接口函数 =====================*/
// 定时器初始化函数
// @param psc: 预分频值 (0-65535)
// @param arr: 自动重载值 (0-65535)
// @param callback: 定时中断回调函数指针
void Timer_Init(uint16_t psc, uint16_t arr, Timer_Callback_t callback);

#endif /* __TIMER_H */
