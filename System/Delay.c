#include "stm32f10x.h"
#include "Delay.h"

// 系统时间计数器（在SysTick中断中更新）
static volatile uint32_t system_time_us = 0;

// SysTick初始化标志
static bool systick_initialized = false;

/**
  * @brief  初始化SysTick定时器用于时间跟踪
  * @param  无
  * @retval 无
  */
void SysTick_Init(void)
{
    if (systick_initialized) return;
    
    // 配置SysTick每1us中断一次（假设系统时钟为72MHz）
    SysTick->LOAD = 72 - 1;              // 72MHz/72 = 1MHz -> 1us
    SysTick->VAL = 0x00;                 // 清空当前计数值
    SysTick->CTRL = SysTick_CTRL_CLKSOURCE_Msk | 
                    SysTick_CTRL_TICKINT_Msk | 
                    SysTick_CTRL_ENABLE_Msk; // 启用SysTick，使用处理器时钟，启用中断
    
    systick_initialized = true;
}

/**
  * @brief  SysTick中断处理函数
  * @param  无
  * @retval 无
  */
void SysTick_Handler(void)
{
    system_time_us++;
}

/**
  * @brief  获取当前系统时间（微秒）
  * @param  无
  * @retval 当前系统时间（微秒）
  */
uint32_t GetCurrentTimeUs(void)
{
    if (!systick_initialized) {
        SysTick_Init();
    }
    return system_time_us;
}

/**
  * @brief  阻塞式微秒延时
  * @param  us: 延时的微秒数
  * @retval 无
  */
void Delay_us(uint32_t us)
{
    if (!systick_initialized) {
        SysTick_Init();
    }
    
    uint32_t start = GetCurrentTimeUs();
    while ((GetCurrentTimeUs() - start) < us) {
        // 空循环等待
    }
}

/**
  * @brief  阻塞式毫秒延时
  * @param  ms: 延时的毫秒数
  * @retval 无
  */
void Delay_ms(uint32_t ms)
{
    while(ms--)
    {
        Delay_us(1000);
    }
}

/**
  * @brief  阻塞式秒延时
  * @param  s: 延时的秒数
  * @retval 无
  */
void Delay_s(uint32_t s)
{
    while(s--)
    {
        Delay_ms(1000);
    }
}

/**
  * @brief  初始化非阻塞延时对象
  * @param  delay: 延时对象指针
  * @param  delay_time: 延时时长（微秒）
  * @retval 无
  */
void DelayNB_Init(DelayNonBlocking_t *delay, uint32_t delay_time)
{
    if (!systick_initialized) {
        SysTick_Init();
    }
    
    delay->start_time = GetCurrentTimeUs();
    delay->delay_time = delay_time;
    delay->is_running = true;
}

/**
  * @brief  检查非阻塞延时是否完成
  * @param  delay: 延时对象指针
  * @retval true: 延时完成, false: 延时未完成
  */
bool DelayNB_IsComplete(DelayNonBlocking_t *delay)
{
    if (!delay->is_running)
        return true;
        
    uint32_t current_time = GetCurrentTimeUs();
    uint32_t elapsed_time;
    
    // 处理计数器溢出
    if (current_time >= delay->start_time) {
        elapsed_time = current_time - delay->start_time;
    } else {
        // 处理计数器回绕情况
        elapsed_time = (0xFFFFFFFF - delay->start_time) + current_time + 1;
    }
    
    if (elapsed_time >= delay->delay_time) {
        delay->is_running = false;
        return true;
    }
    
    return false;
}
