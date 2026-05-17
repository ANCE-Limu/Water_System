#ifndef __ADCX_H
#define __ADCX_H

#include "stm32f10x.h"

// ADC通道定义
#define ADC_CHANNEL_0   0
#define ADC_CHANNEL_1   1
#define ADC_CHANNEL_2   2
#define ADC_CHANNEL_3   3
#define ADC_CHANNEL_4   4
#define ADC_CHANNEL_5   5
#define ADC_CHANNEL_6   6
#define ADC_CHANNEL_7   7
#define ADC_CHANNEL_8   8
#define ADC_CHANNEL_9   9
#define ADC_CHANNEL_10  10
#define ADC_CHANNEL_11  11
#define ADC_CHANNEL_12  12
#define ADC_CHANNEL_13  13
#define ADC_CHANNEL_14  14
#define ADC_CHANNEL_15  15

// 函数声明
void ADCx_Init(void);
uint16_t Get_ADC_Value(uint8_t channel);
uint16_t Get_ADC_Average(uint8_t channel, uint8_t times);
uint16_t ADC_GetValue(uint8_t channel, uint8_t sample_time);

#endif
