/**
  ***********************************************************************************
  * @author  alinxx
  * @date    2023-10-09
  * @brief   2023-11-16 将IIC时序操作部分函数全部加关键词static声明为内部函数防冲突
  * @attention
    本驱动用于驱动I2C接口的0.96寸OLED，并提供需要的中英文字符及字符串、数值及图像
    显示接口
	  （1）OLED默认的的SCL和SDA引脚为PB6和PB7，如使用的是其他，请修改头文件中的管
	       理配置就行，无需修改底层代码
	  （2）OLED的字库头文件为OLED_Font.h，不在字库中的汉字及英文字符将无法显示
	  （3）OLED的图像头文件为OLED_Bmp.h，如里使用图像，需要包含该头文件
	  （4）需要在KEIL中Options for Target 'Flash' -> C/C++ -> Misc Controls添关键语
	       “--locale=english”，否则会出现很多个这样的error:#8：missing closing quote
	       错误信息，无法通过编译 
  ***********************************************************************************
**/

#ifndef __OLED_H
#define __OLED_H


/* 若要改变管脚 直接在此配置（默认SCL接PB6，SDA接PB7） */
#define  OLED_GPIO_PORT  GPIOB						// OLED使用的GPIO端口
#define  OLED_RCC	     RCC_APB2Periph_GPIOB		// OLED的GPIO时钟
#define  OLED_SCL_PIN    GPIO_Pin_6					// SCL时钟管脚
#define  OLED_SDA_PIN    GPIO_Pin_7					// SDA数据管脚



/* 定义延迟的时钟周期（F103可为1，F407建议为5） */
#define  OLED_Delay_CLK_COUNT  1



/*======================  功能函数定义  ===================*/
// OLED初始化函数
void OLED_Init(void);


/* 下面部分是 OLED 功能设置函数 */
// OLED清屏函数
void OLED_Clear(void);
// OLED设置颜色状态函数（正常或反色）
void OLED_SetColor(uint8_t colorState);
// OLED设置显示对比度函数
void OLED_SetContrast(uint8_t contrast);
// OLED点亮屏幕函数（屏幕唤醒）
void OLED_DisplayOn(void);
// OLED熄灭屏幕函数（屏幕睡眠）
void OLED_DisplayOff(void);
// OLED全屏点亮
void OLED_FullDisplayOn(void);
// OLED恢复正常显示（显示GDDRAM中的数据）
void OLED_DisplayRecover(void);


/* 下面部分是 OLED 显示字符及数字函数 */
// OLED显示ASCII字符函数
void OLED_ShowChar(uint8_t line, uint8_t column, char chr, uint8_t size);
// OLED显示数字（十进制，无符号数）
void OLED_ShowNum(uint8_t line, uint8_t column, uint32_t number, uint8_t length, uint8_t size);
// OLED显示带符号数字（十进制，带符号数）
void OLED_ShowSignedNum(uint8_t line, uint8_t column, int32_t number, uint8_t length, uint8_t size);
// OLED显示数字十六进制值（无符号十六进制数）
void OLED_ShowHexNum(uint8_t line, uint8_t column, uint32_t number, uint8_t length, uint8_t size);
// OLED显示数字二进制值（无符号二进制数）
void OLED_ShowBinNum(uint8_t line, uint8_t column, uint32_t number, uint8_t length, uint8_t size);


/* 下面部分是 OLED 显示中文字符及字符串函数（汉字字库位于 OLED_Font.h） */
// OLED显示中文字符
void OLED_ShowChsChar(uint8_t line, uint8_t column, char *chs, uint8_t size);
// OLED显示中英文字符串函数
void OLED_ShowString(uint8_t line, uint8_t column, char *str, uint8_t size);


/* 下面部分是 OLED 显示 BMP 图像（图像点阵位于 OLED_Bmp.h） */
// OLED显示点阵图片函数
void OLED_ShowBmp(uint8_t line, uint8_t column, uint8_t width, uint8_t height, uint8_t *BMP);


#endif
