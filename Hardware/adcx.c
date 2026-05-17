#include "adcx.h"
#include "delay.h"

/**
  * @brief  ADC初始化
  * @param  无
  * @retval 无
  */
void ADCx_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    ADC_InitTypeDef ADC_InitStructure;
    
    // 开启GPIOA和ADC1时钟
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_ADC1, ENABLE);
    
    // 配置PA0-PA7为模拟输入
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0 | GPIO_Pin_1 | GPIO_Pin_2 | GPIO_Pin_3 | 
                                  GPIO_Pin_4 | GPIO_Pin_5 | GPIO_Pin_6 | GPIO_Pin_7;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AIN;
    GPIO_Init(GPIOA, &GPIO_InitStructure);
    
    // ADC参数配置
    ADC_InitStructure.ADC_Mode = ADC_Mode_Independent;                    // 独立模式
    ADC_InitStructure.ADC_ScanConvMode = DISABLE;                        // 单通道模式
    ADC_InitStructure.ADC_ContinuousConvMode = DISABLE;                  // 单次转换模式
    ADC_InitStructure.ADC_ExternalTrigConv = ADC_ExternalTrigConv_None;  // 软件触发
    ADC_InitStructure.ADC_DataAlign = ADC_DataAlign_Right;               // 右对齐
    ADC_InitStructure.ADC_NbrOfChannel = 1;                              // 1个转换通道
    ADC_Init(ADC1, &ADC_InitStructure);
    
    // 使能ADC1
    ADC_Cmd(ADC1, ENABLE);
    
    // ADC校准
    ADC_ResetCalibration(ADC1);
    while(ADC_GetResetCalibrationStatus(ADC1));
    ADC_StartCalibration(ADC1);
    while(ADC_GetCalibrationStatus(ADC1));
    
    Delay_ms(10);
}

/**
  * @brief  获取ADC转换值
  * @param  channel: ADC通道 0-15
  * @retval ADC转换值 (0-4095)
  */
uint16_t Get_ADC_Value(uint8_t channel)
{
    // 设置指定ADC的规则组通道，一个序列，采样时间
    ADC_RegularChannelConfig(ADC1, channel, 1, ADC_SampleTime_239Cycles5);
    
    // 启动ADC转换
    ADC_SoftwareStartConvCmd(ADC1, ENABLE);
    
    // 等待转换完成
    while(!ADC_GetFlagStatus(ADC1, ADC_FLAG_EOC));
    
    // 返回转换结果
    return ADC_GetConversionValue(ADC1);
}

/**
  * @brief  获取ADC平均值
  * @param  channel: ADC通道 0-15
  * @param  times: 采样次数
  * @retval ADC平均值 (0-4095)
  */
uint16_t Get_ADC_Average(uint8_t channel, uint8_t times)
{
    uint32_t temp_val = 0;
    uint8_t t;
    
    for(t = 0; t < times; t++)
    {
        temp_val += Get_ADC_Value(channel);
        Delay_us(100);
    }
    
    return temp_val / times;
}

/**
  * @brief  ADC获取值（兼容ph_sensor.c中的调用）
  * @param  channel: ADC通道
  * @param  sample_time: 采样时间
  * @retval ADC转换值
  */
uint16_t ADC_GetValue(uint8_t channel, uint8_t sample_time)
{
    // 设置指定ADC的规则组通道
    ADC_RegularChannelConfig(ADC1, channel, 1, sample_time);
    
    // 启动ADC转换
    ADC_SoftwareStartConvCmd(ADC1, ENABLE);
    
    // 等待转换完成
    while(!ADC_GetFlagStatus(ADC1, ADC_FLAG_EOC));
    
    // 返回转换结果
    return ADC_GetConversionValue(ADC1);
}
