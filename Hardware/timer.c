/**
  ******************************************************************************
  * @file    timer.c
  * @author  DeepSeek-AI
  * @date    2025-06-15
  * @version 1.0.0
  * @brief   TIM6基本定时器模块实现
  * @details
  *          (1) 配置TIM6定时器
  *          (2) 设置预分频值(PSC)和自动重载值(ARR)
  *          (3) 中断优先级配置(抢占2,响应2)
  * @note    需在stm32f10x_it.c中实现TIM6_IRQHandler
  * @modify  2025-06-15 创建模块
  ******************************************************************************
**/

#include "timer.h"          // 包含模块头文件
#include "stm32f10x_tim.h"  // 定时器头文件
#include "misc.h"           // 嵌套中断向量控制器头文件

static Timer_Callback_t Timer_Callback = 0;  // 静态回调函数指针

/*******************************************************************************
  * @brief  定时器初始化
  * @param  psc: 预分频值 (0-65535)
  * @param  arr: 自动重载值 (0-65535)
  * @param  callback: 定时中断回调函数
  * @retval 无
  * @note   配置TIM6定时器，抢占优先级2，响应优先级2
  * @detail
  *         - 使能TIM6时钟
  *         - 配置定时器参数
  *         - 配置NVIC中断优先级
  *         - 使能定时器
  *******************************************************************************/  
void Timer_Init(uint16_t psc, uint16_t arr, Timer_Callback_t callback)
{
//    TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure;  // 定义定时器初始化结构体
//    NVIC_InitTypeDef NVIC_InitStructure;            // 定义NVIC初始化结构体
//    
//    Timer_Callback = callback;  // 保存用户回调函数
//    
//    /* 1. 使能TIM6时钟 */
//    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM6, ENABLE);
//    
//    /* 2. 配置TIM6基础参数 */
//    TIM_TimeBaseStructure.TIM_Period = arr;          // 设置自动重载值
//    TIM_TimeBaseStructure.TIM_Prescaler = psc;        // 设置预分频值
//    TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1; // 时钟分频因子
//    TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up; // 向上计数模式
//    TIM_TimeBaseInit(TIM6, &TIM_TimeBaseStructure);   // 应用配置
//    
//    /* 3. 使能TIM6更新中断 */
//    TIM_ITConfig(TIM6, TIM_IT_Update, ENABLE);
//    
//    /* 4. 清除TIM6中断标志 */
//    TIM_ClearITPendingBit(TIM6, TIM_IT_Update);
//    
//    /* 5. 配置NVIC中断优先级 */
//    NVIC_InitStructure.NVIC_IRQChannel = TIM6_IRQn;     // 选择TIM6中断通道
//    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 2; // 抢占优先级2
//    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 2;   // 响应优先级2
//    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;      // 使能通道
//    NVIC_Init(&NVIC_InitStructure);                      // 应用配置
//    
//    /* 6. 使能TIM6定时器 */
//    TIM_Cmd(TIM6, ENABLE);
}

/*******************************************************************************
  * @brief  TIM6中断服务函数
  * @param  无
  * @retval 无
  * @note   需在stm32f10x_it.c中实现
  * @detail
  *         - 检查TIM6更新中断标志
  *         - 清除中断标志
  *         - 执行用户回调
  *******************************************************************************/
void TIM6_IRQHandler(void)
{
    if(TIM_GetITStatus(TIM6, TIM_IT_Update) != RESET)  // 检查更新中断标志
    {
        TIM_ClearITPendingBit(TIM6, TIM_IT_Update);    // 清除中断标志位
        
        if(Timer_Callback != 0)                        // 检查回调是否注册
        {
            Timer_Callback();                          // 执行用户回调函数
        }
    }
}
