#ifndef __TS300B_H
#define __TS300B_H

#include "sys.h"
#include "stm32f10x.h"
#include "adc.h"  // 添加adc.h头文件

//////////////////////////////////////////////////////////////////////////////////	 
//TS-300B浊度传感器驱动代码	   
//修改日期:2024/1/15
//版本：V2.0
//********************************************************************************

// 函数声明
void TS300B_Init(void);                          // 初始化TS-300B传感器
int TS300B_GetTurbidity(void);                   // 获取浊度值（主程序兼容）
int TS300B_ReadTurbidity(void);                  // 读取浊度值
int TS300B_ReadTurbidity_Average(uint8_t times); // 读取平均浊度值

// 新增函数
int TS300B_GetRawADCValue(void);                 // 获取原始ADC值
int TS300B_GetVoltageValue(void);                // 获取电压值
int TS300B_GetRawADCValue_Average(uint8_t times); // 获取平均原始ADC值
int TS300B_GetVoltageValue_Average(uint8_t times); // 获取平均电压值

#endif
