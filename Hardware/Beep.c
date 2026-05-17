#include "Beep.h"
#include "delay.h"

/**
  * @brief  初始化蜂鸣器（PA3引脚）
  * @param  无
  * @retval 无
  */
void Buzzer_Init(void)
{
    
    // 开启GPIOA时钟
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);
     GPIO_InitTypeDef GPIO_InitStructure;

    // 配置PA3为推挽输出
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_3;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStructure);
    
    // 初始状态为关闭（高电平，不响）
    GPIO_SetBits(GPIOA, GPIO_Pin_3);
}

/**
  * @brief  蜂鸣器响（输出低电平）
  * @param  无
  * @retval 无
  */
void Buzzer_On(void)
{
    GPIO_ResetBits(GPIOA, GPIO_Pin_3);  // 输出低电平，蜂鸣器响
}

/**
  * @brief  蜂鸣器不响（输出高电平）
  * @param  无
  * @retval 无
  */
void Buzzer_Off(void)
{
    GPIO_SetBits(GPIOA, GPIO_Pin_3);    // 输出高电平，蜂鸣器不响
}
