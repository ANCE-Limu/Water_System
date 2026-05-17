#include "LED.h"

/**
  * @brief  初始化LED（假设使用PA4引脚，你可以根据需要修改）
  * @param  无
  * @retval 无
  */
void LED_Init(void)
{
    
    // 开启GPIOA时钟
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);
      GPIO_InitTypeDef GPIO_InitStructure;

    // 配置PA4为推挽输出
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_4;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStructure);
    
    // 初始状态为关闭（高电平，不亮）
  
}

/**
  * @brief  LED亮（输出低电平）
  * @param  无
  * @retval 无
  */
void LED_On(void)
{
    GPIO_ResetBits(GPIOA, GPIO_Pin_4);  // 输出低电平，LED亮
}

/**
  * @brief  LED灭（输出高电平）
  * @param  无
  * @retval 无
  */
void LED_Off(void)
{
    GPIO_SetBits(GPIOA, GPIO_Pin_4);    // 输出高电平，LED灭
}

/**
  * @brief  LED状态切换
  * @param  无
  * @retval 无
  */
void LED_Toggle(void)
{
    GPIO_WriteBit(GPIOA, GPIO_Pin_4, 
                 (BitAction)(1 - GPIO_ReadOutputDataBit(GPIOA, GPIO_Pin_4)));
}
