/**  
  ******************************************************************************  
   水质监测系统主程序  

(1) 初始化所有硬件模块  
(2) 每3秒采集温度、PH值、浊度  
(3) OLED显示监测数据  
(4) PH值大于9.00时蜂鸣器报警1秒  
(5)使用前确保所有传感器正确连接  

  ******************************************************************************  
**/ 

/*======================== 依赖头文件 =======================*/  
#include "stm32f10x.h"              // 包含STM32F10x系列芯片标准外设库头文件
#include "delay.h"                  // 包含SysTick延时模块头文件
#include "OLED.h"                   // 包含OLED显示模块头文件
#include "Beep.h"                   // 包含蜂鸣器驱动头文件
#include "DS18B20.h"                // 包含温度传感器驱动头文件
#include "ph_sensor.h"              // 包含PH传感器驱动头文件
#include "TS300B.h"                 // 包含浊度传感器驱动头文件
#include "timer.h"                  // 包含定时器模块头文件
#include <stdio.h>                  // 包含标准输入输出库，用于格式化字符串
#include "usart1.h"
#include "adc.h"
#include "LED.h"

/*===================== 全局变量定义 =====================*/
volatile uint8_t data_update_flag = 0;      // 数据更新标志，用于定时器中断
float current_temperature = 0.0f;           // 当前温度值
float current_ph = 0.0f;                    // 当前PH值  
int current_turbidity = 0;             			// 当前浊度值
char ph_status_str[16] = "正常";            // PH状态字符串
char tur_status_str[16] = "正常";           // 浊度状态字符串

DelayNonBlocking_t  beep_delsy;
DelayNonBlocking_t  beep_delsy_bit;
DelayNonBlocking_t  Sensor_Data_Update_delsy;

uint8_t beep_bit=0;
uint8_t beep_bit1=0;


//非阻塞延时报警控制
void beep_sound()
{
	 if(beep_bit==0)
	 {
	     Buzzer_On();
		 beep_bit=1;
		  DelayNB_Init(&beep_delsy,1000000);		// 报警1秒
		 
	 }		 
	 
	if(DelayNB_IsComplete(&beep_delsy)&&beep_bit1==0)
	{
		  beep_bit1=1;
	    Buzzer_Off();

			if(DelayNB_IsComplete(&beep_delsy_bit))
			{
	     	 DelayNB_Init(&beep_delsy_bit,2000000);		// 间隔2秒
           beep_bit1=0;
					 beep_bit=0;
			}

	}
}



DelayNonBlocking_t  led_delsy;
DelayNonBlocking_t  led_delsy_bit;
uint8_t led_bit=0;
uint8_t led_bit1=0;

void led_light()
{
	 if(led_bit==0)
	 {
	     LED_Off();
		   led_bit=1;
		  DelayNB_Init(&led_delsy,1000000);
		 
	 }		 
	 
	if(DelayNB_IsComplete(&led_delsy)&&led_bit1==0)
	{
		  led_bit1=1;
	   
      LED_On();
			if(DelayNB_IsComplete(&led_delsy_bit))
			{
	     	 DelayNB_Init(&led_delsy_bit,2000000);
           led_bit1=0;
					 led_bit=0;
			}

	}
}

/*******************************************************************************  
  * @brief  定时器中断回调函数
  * @param  无  
  * @retval 无  
  * @note   每3秒触发一次数据采集标志
  *******************************************************************************/ 
void Timer3s_Callback(void)
{
    data_update_flag = 1;                   // 设置数据更新标志
}



//  * @brief  系统硬件初始化函数

void System_Init(void)
{
  
    
    /* OLED显示屏初始化 */
    OLED_Init();                            // 初始化OLED显示屏
    OLED_Clear();                           // 清空OLED显示内容
    /* 蜂鸣器初始化 */
    

    DS18B20_Init();
    /* PH传感器初始化 */
    PH_Init();                              // 初始化PH传感器
    
    /* 浊度传感器初始化 */
	
		Adc_Init();		  								//ADC初始化	
		TS300B_Init();                  // 浊度传感器初始化
	
	
    /* 显示系统启动信息 */
    OLED_ShowString(1, 1, "Water Monitor", 8);    // 显示系统标题，使用8像素字体

    OLED_ShowString(3, 1, "Buzzer:1s", 8);        // 显示蜂鸣器报警时长
    OLED_ShowString(4, 1, "Update:3s", 8);        // 显示3秒更新间隔
    OLED_ShowString(5, 1, "Init Done...", 8);     // 显示初始化完成信息
    Delay_ms(2000);                         // 延时2秒显示启动信息
    OLED_Clear(); 

    /* 蜂鸣器启动提示音 - 短鸣100ms */
    //Beep_BeepMs(100);                       // 蜂鸣器短鸣提示系统启动
	   DelayNB_Init(&beep_delsy_bit,100);
		 DelayNB_Init(&led_delsy_bit,100);

		  DelayNB_Init(&Sensor_Data_Update_delsy,3000000);

}

  uint8_t last_ph_state = 0;       // 上一次PH状态：0-正常，1-异常

/*******************************************************************************  
  * @brief  传感器数据采集函数
  * @param  无  
  * @retval 无  
  * @note   读取所有传感器数据并更新全局变量
  *******************************************************************************/




void Sensor_Data_Update(void)
{
   
    
    /* 读取温度传感器数据 */
    current_temperature = DS18B20_ReadTemp();  // 读取DS18B20温度值
    
    /* 读取PH传感器数据 */
    current_ph = PH_GetData();                    // 读取PH传感器值
		
	
    /* 读取浊度传感器数据 */
    current_turbidity = TS300B_GetTurbidity(); // 读取浊度值
     printf(
                "AT+MQTTPUB=0,\"$oc/devices/68f6200e0a9ab42ae586a41c_1008611/sys/properties/report\",\"{\\\"services\\\":[{\\\"service_id\\\":\\\"11111\\\"\\,\\\"properties\\\":{\\\"current_temperature\\\":%.1f\\,\\\"current_ph\\\":%.1f\\,\\\"current_turbidity\\\":%d}}]}\",0,0\r\n",
                current_temperature,current_ph,current_turbidity);
   
}


/*******************************************************************************  
  * @brief  OLED数据显示函数
  * @param  无  
  * @retval 无  
  * @note   格式化并显示所有传感器数据到OLED，使用8像素字体避免重叠
  *******************************************************************************/ 
void OLED_Display_Update(void)
{
    char display_buffer[32];                // 显示缓冲区
    
    /* 显示标题和分隔线 */
    OLED_ShowString(1, 1, "Water Monitor", 8);  // 第1行显示标题
   
    
    /* 显示温度数据 - 第3行 */
    OLED_ShowString(3, 1, "Temp", 8);          // 显示温度标签
    sprintf(display_buffer, "%.1f""""C", current_temperature);  // 格式化温度值，保留2位小数
    OLED_ShowString(3, 40, display_buffer, 8);  // 显示温度数值
    
    /* 显示PH值数据 - 第4行 */
    OLED_ShowString(4, 1, "PH:", 8);            // 显示PH值标签
    sprintf(display_buffer, "%.2f"" ""PH", current_ph);  // 格式化PH值，保留2位小数
    OLED_ShowString(4, 40, display_buffer, 8);   // 显示PH数值
    
    /* 显示浊度数据 - 第5行 */
    OLED_ShowString(5, 1, "Turb:", 8);          // 显示浊度标签
    sprintf(display_buffer, "%04d"" ""NTU", current_turbidity);  // 格式化浊度值，保留1位小数
    OLED_ShowString(5, 40, display_buffer, 8);  // 显示浊度数值
    
    /* 显示PH状态 - 第6行 */
    OLED_ShowString(6, 1, "PH_St:", 8);     // 显示PH状态标签
    OLED_ShowString(6, 40, ph_status_str, 8);   // 显示PH状态信息
    
    /* 显示浊度状态 - 第7行 */
    OLED_ShowString(7, 1, "TB_St:", 8);    // 显示浊度状态标签
    OLED_ShowString(7, 40, tur_status_str, 8);  // 显示浊度状态信息
}


/*******************************************************************************  
  * @brief  主函数  
  * @param  None  
  * @retval None  
  * @note   程序唯一入口，完成初始化后进入主循环  
  * @detail  
  *         - 系统初始化
  *         - 主循环检测数据更新标志
  *         - 更新传感器数据和显示
  *******************************************************************************/ 
void esp8266_wifi_init()
{
   printf("AT+RST\r\n");
	 Delay_ms(500);
	 printf("AT+CWMODE=1\r\n"); 
	 Delay_ms(1000);
	 printf("AT+CWJAP=\"CX\",\"00000000\"\r\n"); 
	 Delay_ms(1000);
	 printf("AT+MQTTUSERCFG=0,1,\"NULL\",\"68f77e1b0a9ab42ae586f88c_10086\",\"414784e4da25adbabcf90e7b3fb19571b38625a18cd40d37433a0d8a77abe1d9\",0,0,\"\"\r\n");
   Delay_ms(1000);
   printf("AT+MQTTCLIENTID=0,\"68f77e1b0a9ab42ae586f88c_10086_0_0_2025102112\"\r\n");
   Delay_ms(1000);
	 printf("AT+MQTTCONN=0,\"e2e628fe3e.st1.iotda-device.cn-east-3.myhuaweicloud.com\",1883,1\r\n");
	 Delay_ms(1000);
	 printf("AT+MQTTSUB=0,\"$oc/devices/68f77e1b0a9ab42ae586f88c_10086/sys/messages/up\",1\r\n");
	 Delay_ms(1000);
	
}
//PH值判断是否与状态显示报警 函数
void PH(){
						/* PH异常检测与状态更新 - 当PH值大于9.00时触发蜂鸣器报警 */
			if(current_ph > 8.50f || current_ph < 6.50f)                     // 检测PH值是否大于9.00
			{	
				OLED_ShowString(6,40,"        ",8);   
				OLED_ShowString(6,40,"NO",8);
            
			  beep_sound();

				/* 只有当状态从正常变为异常时才触发报警，避免重复报警 */
					if(last_ph_state == 0)
						{
							last_ph_state = 1;                // 更新状态为异常
					
						}
				}
				else
				{
					OLED_ShowString(6,40,"        ",8);
 
          OLED_ShowString(6,40,"Normal",8);
					Buzzer_Off();	//蜂鸣器关闭

					last_ph_state = 0;                     // 更新状态为正常
						
				}
					
}

	//浑浊度判断是否与状态显示报警 函数
void Tur(){
		if(current_turbidity > 100)      // 检测浑浊度是否大于100
		{	
				OLED_ShowString(7,40,"        ",8);
				OLED_ShowString(7,40,"NO",8);
						
				//LED报警
				led_light();

			/* 只有当状态从正常变为异常时才触发报警，避免重复报警 */
				if(last_ph_state == 0)
					{
						last_ph_state = 1;                // 更新状态为异常
					}
			}
			else
			{
				OLED_ShowString(7,40,"        ",8);   
        OLED_ShowString(7,40,"Normal",8);
				//LED关闭
				LED_On();		
				last_ph_state = 0;                     // 更新状态为正常
						
			}
}


int main(void)
{	
	
	  Serial_Init();
    /* 配置中断优先级分组（抢占优先级2位，子优先级2位） */  
    //NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);  // 配置中断优先级分组，需在使能任何中断前调用 
    
    /* 系统硬件初始化 */ 
    System_Init();                          // 初始化所有硬件模块
    esp8266_wifi_init();       
   
	
		Buzzer_Init();
	  LED_Init();

    while(1)
    {
            data_update_flag = 0;           // 清除数据更新标志
            
            /* 更新传感器数据 */
            Sensor_Data_Update();           // 采集所有传感器数据
            
            /* 更新OLED显示 */
			      if(DelayNB_IsComplete(&Sensor_Data_Update_delsy))
						{
							   DelayNB_Init(&Sensor_Data_Update_delsy,3000000);

						     OLED_Display_Update();          // 刷新OLED显示内容
						}
			   				
					PH();	//PH值判断是否与状态显示报警
					
					Tur();		//浑浊度判断是否与状态显示报警
    }
}
