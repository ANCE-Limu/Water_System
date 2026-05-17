#include "TS300B.h"
#include "delay.h"
#include "adc.h"

//////////////////////////////////////////////////////////////////////////////////	 
//TS-300B浊度传感器驱动代码	   
//修改日期:2024/1/15
//版本：V2.0
//********************************************************************************

/**
  * @brief  TS-300B传感器初始化
  * @param  无
  * @retval 无
  * @note   初始化ADC1通道1(PA1)用于读取浊度传感器模拟输出
  */
void TS300B_Init(void)
{ 	
    // 定义ADC和GPIO初始化结构体
	ADC_InitTypeDef ADC_InitStructure; 
	GPIO_InitTypeDef GPIO_InitStructure;

    // 使能GPIOA和ADC1的时钟
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_ADC1, ENABLE);	  

    // 配置ADC时钟分频因子为6，72MHz/6=12MHz，ADC最大时间不能超过14MHz
	RCC_ADCCLKConfig(RCC_PCLK2_Div6);   

    // 配置PA1引脚为模拟输入模式
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_1;     // 选择引脚1
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AIN; // 设置为模拟输入模式
	GPIO_Init(GPIOA, &GPIO_InitStructure);        // 初始化GPIOA

    // 复位ADC1，将ADC1的全部寄存器重设为缺省值
	ADC_DeInit(ADC1);  

    // 配置ADC工作参数
	ADC_InitStructure.ADC_Mode = ADC_Mode_Independent;                   // ADC工作在独立模式
	ADC_InitStructure.ADC_ScanConvMode = DISABLE;                        // 单通道模式，不扫描
	ADC_InitStructure.ADC_ContinuousConvMode = DISABLE;                  // 单次转换模式
	ADC_InitStructure.ADC_ExternalTrigConv = ADC_ExternalTrigConv_None;  // 软件触发转换
	ADC_InitStructure.ADC_DataAlign = ADC_DataAlign_Right;               // ADC数据右对齐
	ADC_InitStructure.ADC_NbrOfChannel = 1;                              // 转换通道数为1
	ADC_Init(ADC1, &ADC_InitStructure);                                  // 初始化ADC1

    // 使能ADC1
	ADC_Cmd(ADC1, ENABLE);	

    // 复位ADC1校准寄存器
	ADC_ResetCalibration(ADC1);	 
    // 等待复位校准结束
	while(ADC_GetResetCalibrationStatus(ADC1));

    // 开始ADC1校准
	ADC_StartCalibration(ADC1);	
    // 等待校准结束
	while(ADC_GetCalibrationStatus(ADC1));	 
}

/**
  * @brief  获取原始ADC值
  * @param  无
  * @retval 原始ADC值(int类型)
  */
int TS300B_GetRawADCValue(void)
{
    return Get_Adc_Average(ADC_Channel_1, 50); // 50次取平均值
}

/**
  * @brief  获取平均原始ADC值
  * @param  times: 采样次数
  * @retval 平均原始ADC值(int类型)
  */
int TS300B_GetRawADCValue_Average(uint8_t times)
{
    return Get_Adc_Average(ADC_Channel_1, times);
}

/**
  * @brief  获取电压值
  * @param  无
  * @retval 电压值(int类型，放大了100倍)
  */
int TS300B_GetVoltageValue(void)
{
    int ad1 = TS300B_GetRawADCValue();    // 获取原始ADC值
    int v1 = ad1 / 12.42;                 // 得到1通道电压值，放大了100倍
    v1 = v1 * 2;                          // 得到传感器输出电压值，放大了100倍
    return v1;
}

/**
  * @brief  获取平均电压值
  * @param  times: 采样次数
  * @retval 平均电压值(int类型，放大了100倍)
  */
int TS300B_GetVoltageValue_Average(uint8_t times)
{
    int ad1 = TS300B_GetRawADCValue_Average(times); // 获取平均原始ADC值
    int v1 = ad1 / 12.42;                           // 得到1通道电压值，放大了100倍
    v1 = v1 * 2;                                    // 得到传感器输出电压值，放大了100倍
    return v1;
}

/**
  * @brief  读取浊度值
  * @param  无
  * @retval 浊度值(int类型)
  */
int TS300B_ReadTurbidity(void)
{
    int v1 = TS300B_GetVoltageValue();    // 获取电压值
    int result;
    
    // 把电压转换成浑浊度
    if (8.65 * v1 >= 3291) {
        result = 0;
    } else {
        result = 3291 - 8.65 * v1;
    }
    
    return result;
}

/**
  * @brief  获取浊度值（兼容主程序）
  * @param  无
  * @retval 浊度值(int类型)
  */
int TS300B_GetTurbidity(void)
{
    return TS300B_ReadTurbidity();
}

/**
  * @brief  读取平均浊度值
  * @param  times: 采样次数
  * @retval 平均浊度值(int类型)
  */
int TS300B_ReadTurbidity_Average(uint8_t times)
{
    int v1 = TS300B_GetVoltageValue_Average(times); // 获取平均电压值
    int result;
    
    // 把电压转换成浑浊度
    if (8.65 * v1 >= 3291) {
        result = 0;
    } else {
        result = 3291 - 8.65 * v1;
    }
    
    return result;
}
