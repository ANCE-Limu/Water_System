/**
  * 数据存储格式：
  * 纵向8点，高位在下，先从左到右，再从上到下
  * 每一个Bit对应一个像素点
  * 
  *      B0 B0                  B0 B0
  *      B1 B1                  B1 B1
  *      B2 B2                  B2 B2
  *      B3 B3  ------------->  B3 B3 --
  *      B4 B4                  B4 B4  |
  *      B5 B5                  B5 B5  |
  *      B6 B6                  B6 B6  |
  *      B7 B7                  B7 B7  |
  *                                    |
  *  -----------------------------------
  *  |   
  *  |   B0 B0                  B0 B0
  *  |   B1 B1                  B1 B1
  *  |   B2 B2                  B2 B2
  *  --> B3 B3  ------------->  B3 B3
  *      B4 B4                  B4 B4
  *      B5 B5                  B5 B5
  *      B6 B6                  B6 B6
  *      B7 B7                  B7 B7
  * 
  * 坐标轴定义：
  * 左上角为(0, 0)点
  * 横向向右为X轴，取值范围：1~128
  * 纵向向下为Y轴，取值范围：1~8行（每行8像素）
  * 
  *       1             X轴           128 
  *      .------------------------------->
  *    1 |
  *      |
  *      |
  *      |
  *  Y轴 |
  *      |
  *      |
  *      |
  *    8 |
  * 
  */


#include "stm32f10x.h"      // 包含stm32F103头文件
#include "OLED.h"           // 包含引脚定义信息
#include "OLED_Font.h"      // 包含OLED字库文件


/* 定义 SCL 和 SDA 引脚输出电平调用 */
#define  OLED_W_SCL(x)  GPIO_WriteBit(OLED_GPIO_PORT, OLED_SCL_PIN, (BitAction)(x))
#define  OLED_W_SDA(x)  GPIO_WriteBit(OLED_GPIO_PORT, OLED_SDA_PIN, (BitAction)(x))



/*******************************************************************************
  * @brief  OLED的GPIO引脚初始化函数（内部函数）
  * @param  无
  * @retval 无
*******************************************************************************/
static void OLED_I2C_GPIO_Init(void)
{
	// 打开GPIO端口时钟
	RCC_APB2PeriphClockCmd(OLED_RCC, ENABLE);
	
	// 定义结构体变量，配置GPIO的引脚（SCL和SDA）驱动 IIC
	GPIO_InitTypeDef GPIO_InitStructure;
 	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_OD;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_InitStructure.GPIO_Pin = OLED_SCL_PIN | OLED_SDA_PIN;
 	GPIO_Init(GPIOB, &GPIO_InitStructure);
	// 初始化GPIOx（通过结构体变量）
	GPIO_Init(OLED_GPIO_PORT, &GPIO_InitStructure);
	
	// 拉高电平（空闲态，为IIC传输数据作准备）
	GPIO_SetBits(OLED_GPIO_PORT, OLED_SCL_PIN | OLED_SDA_PIN);
}



/* 下面部分是 OLED IIC 命令及数据传输时序软件模拟实现函数（内部函数）  */

/*******************************************************************************
  * @brief  IIC 延时函数（内部函数）
  * @说明   用于产生数个时钟周期的延迟
  * @param  无
  * @retval 无
*******************************************************************************/
static void OLED_I2C_Delay(void)
{
	uint8_t t = OLED_Delay_CLK_COUNT;
	while(t--);
}


/*********************************************************************************
  * @brief  IIC 启动信号函数（内部函数，模拟IIC启动信号，时钟和数据管脚都由高到低）
  * @说明   起始条件：SCL高电平期间，SDA从高电平切换到低电平
  * @param  无
  * @retval 无
*********************************************************************************/
static void OLED_I2C_Start(void)
{
	OLED_W_SDA(1);		//数据管脚输出1（初始状态：数据管脚高电平）
	OLED_W_SCL(1);		//时钟管脚输出1（初始状态：时钟管脚高电平）
	OLED_I2C_Delay();	//延时（状态保持一定时间）
	
	OLED_W_SDA(0);		//数据管脚输出0（启动信号）
	OLED_I2C_Delay();	//延时（状态保持一定时间，让从机读）
	OLED_W_SCL(0);		//时钟管脚输出0（准备发送数据）
	OLED_I2C_Delay();	//状态保持
}


/*********************************************************************************
  * @brief  IIC 停止信号函数（内部函数，模拟IIC停止信号，时钟和数据管脚都由高到低）
  * @说明   终止条件：SCL高电平期间，SDA从低电平切换到高电平
  * @param  无
  * @retval 无
*********************************************************************************/
static void OLED_I2C_Stop(void)
{
	OLED_W_SDA(0);		//数据管脚输出0（准备发送停止信号）
	OLED_W_SCL(1);		//时钟管脚输出1（SCL高电平）
	OLED_I2C_Delay();	//延时（（状态保持一定时间）	
	OLED_W_SDA(1);		//数据管脚输出1（电平由低到高，产生停止信号）
}


/*******************************************************************************
  * @brief  IIC 接收应答函数（内部函数） 
  * @说明   主机在发送完一个字节之后，在下一个时钟接收一位数据，判断从机是否应答
  * @param  无
  * @retval 无
*******************************************************************************/
static void OLED_I2C_WaitAck(void)
{
	OLED_W_SDA(1);		//数据管脚输出1（释放SDA，让从机控制SDA）
	OLED_I2C_Delay();	//延时（状态保持）
	OLED_W_SCL(1);		//时钟管脚输出1（读取应答信号）
	OLED_I2C_Delay();	//延时（状态保持）
	OLED_W_SCL(0);		//时钟管脚输出0（读取完毕）	
	OLED_I2C_Delay();	//延时（状态保持）
}


/*******************************************************************************
  * @brief  IIC 发送一个字节函数（内部函数）
  * @说明   SCL低电平期间，主机将数据位依次放到SDA线上（高位先行），然后释放SCL
            从机将在SCL高电平期间读取数据位，所以SCL高电平期间SDA不允许有数据变
            化，依次循环上述过程8次，即可发送一个字节
  * @param  byte：要发送的字节数据
  * @retval 无
*******************************************************************************/
static void OLED_I2C_SendByte(uint8_t byte)
{
	uint8_t i;
	
	for (i = 0; i < 8; i++)
	{
		// 发送1位数据（依次从高位到低位发送）
		OLED_W_SDA(byte & (0x80 >> i));
		
		OLED_W_SCL(1);		//时钟管脚输出1（拉高时钟电平，让从机读SDA）	
		OLED_I2C_Delay();	//延时（状态保持）
		OLED_W_SCL(0);		//时钟管脚输出0（拉低时钟电平，准备发送）	
		OLED_I2C_Delay();	//延时（状态保持）
	}
}


/*******************************************************************************
  * @brief  OLED 写入命令函数（内部函数）
  * @说明   根据通讯协议，在写入数据前要发送一个控制字节（Control byte）来通知
            模块接下来发送的一个字节是数据还是命令。0x00：接下来发送的是命令。
  * @param  command：要写入的命令
  * @retval 无
*******************************************************************************/
static void OLED_WriteCommand(uint8_t command)
{
	OLED_I2C_Start();			//IIC启动
	
	OLED_I2C_SendByte(0x78);	//从机地址
	OLED_I2C_WaitAck();			//接收应答
	
	OLED_I2C_SendByte(0x00);	//写命令
	OLED_I2C_WaitAck();			//接收应答
	
	OLED_I2C_SendByte(command);	//发送命令字节（写命令）
	OLED_I2C_WaitAck();			//接收应答
	
	OLED_I2C_Stop();			//IIC停止
}


/*******************************************************************************
  * @brief  OLED 写入数据函数（内部函数）
  * @说明   根据通讯协议，在写入数据前要发送一个控制字节（Control byte）来通知
            模块接下来发送的一个字节是数据还是命令。0x40：接下来发送的是数据。  
  * @param  data：要写入的数据
  * @retval 无
*******************************************************************************/
static void OLED_WriteData(uint8_t data)
{
	OLED_I2C_Start();			//IIC启动
	
	OLED_I2C_SendByte(0x78);	//从机地址
	OLED_I2C_WaitAck();			//接收应答
	
	OLED_I2C_SendByte(0x40);	//发送控制字节（写数据）
	OLED_I2C_WaitAck();			//接收应答
	
	OLED_I2C_SendByte(data);	//发送数据字节
	OLED_I2C_WaitAck(); 		//接收应答
	
	OLED_I2C_Stop();			//IIC停止
}


/*********************************************************************************
  * @brief  OLED设置光标位置（写入数据的地址，内部函数）
  * @说明   页地址模式，在GDDRAM访问后(读/写), 列地址指针将自动增加1。如果列地址指
            针到达列终止地址, 列地址指针将复位到列起始地址, 但页地址指针不会改变。
            为了访问GDDRAM中下一页的内容, 用户必须设置新的页地址和列地址。
            通常在页地址模式下访问GDDRAM, 需要如下步骤来定义起始RAM访问指针指向:
              -通过命令(B0h-B7h)设置目标显示位置页起始地址
              -通过命令(00h-0Fh)设置列起始地址低位
              -通过命令(10h-1Fh)设置列起始地址高位
  * @param  page 以左上角为原点，向下方向的坐标，行坐标（即页地址），范围：0~7
  * @param  cole 以左上角为原点，向右方向的坐标，即列坐标，范围：0~127
  * @retval 无
*********************************************************************************/
static void OLED_SetCursor(uint8_t page, uint8_t col)
{
	OLED_WriteCommand(0xB0 | page);					//设置页地址（0xb0 + page)
	OLED_WriteCommand(0x10 | ((col & 0xF0) >> 4));	//设置显示位置一列高4地址
	OLED_WriteCommand(0x00 | (col & 0x0F));			//设置显示位置一列低4地址
}




/* 下面部分是 OLED 功能设置函数  */


/*******************************************************************************
  * @brief  OLED清屏函数
  * @param  无
  * @retval 无
*******************************************************************************/
void OLED_Clear(void)
{  
	uint8_t page, col;	// 定义页和列
	
	for (page = 0; page < 8; page++)
	{
		OLED_SetCursor(page, 0);	// 设置每一页的起始写入地址
		
		// 连续写入128列的数据（每行/页 128列，写入1个数据，列地址指针将自动增加1）
		for(col = 0; col < 128; col++)
		{
			OLED_WriteData(0x00);
		}
	}
}


/*******************************************************************************
  * @brief  OLED 设置颜色状态函数（正常或反色）
  * @param  colorState：0表示正常显示，1表示反色显示
  * @retval 无
*******************************************************************************/
void OLED_SetColor(uint8_t colorState)
{
	if(colorState == 0)		
		OLED_WriteCommand(0xA6);		//正常显示
	else		
		OLED_WriteCommand(0xA7);		//反色显示
}


/*******************************************************************************
  * @brief  OLED设置显示对比度函数
  * @说明   设置对比度(Set Contrast Control for BANK0)(81h),此命令用于设置屏幕
            对比度。此芯片有256级对比度(从00h至FFh)。
  * @param  contrast：对比度（0-100）
  * @retval 无
*******************************************************************************/
void OLED_SetContrast(uint8_t contrast)
{
	contrast = contrast * 2.55;		//转换为 00 - FF
	
	OLED_WriteCommand(0x81);		//设置对比度控制
	OLED_WriteCommand(contrast);	//写入新的对比度值
}


/*******************************************************************************
  * @brief  OLED点亮屏幕函数（屏幕唤醒）
  * @param  无
  * @retval 无
*******************************************************************************/
void OLED_DisplayOn(void)
{
	OLED_WriteCommand(0x8D);		//电荷泵使能
	OLED_WriteCommand(0x14);		//开启电荷泵
	OLED_WriteCommand(0xAF);		//点亮屏幕
}


/*******************************************************************************
  * @brief  OLED熄灭屏幕函数（屏幕睡眠）
  * @param  无
  * @retval 无
*******************************************************************************/
void OLED_DisplayOff(void)
{
	OLED_WriteCommand(0x8D);		//电荷泵使能
	OLED_WriteCommand(0x10);		//关闭电荷泵
	OLED_WriteCommand(0xAE);		//关闭屏幕
}


/*******************************************************************************
  * @brief  OLED全屏点亮
  * @说明   命令A5h通过忽略GDDRAM中的数据以点亮全屏（无视GDDRAM中的内容）
  * @param  无
  * @retval 无
*******************************************************************************/
void OLED_FullDisplayOn(void)
{
	OLED_WriteCommand(0xA5);	//全屏点亮屏幕
}


/*******************************************************************************
  * @brief  OLED恢复正常显示（显示GDDRAM中的数据）
  * @说明   如果命令A5h已被调用, 通过A4h指令, 可以将屏幕显示从全屏点亮状态中恢复
  * @param  无
  * @retval 无
*******************************************************************************/
void OLED_DisplayRecover(void)
{
	OLED_WriteCommand(0xA4);	//正常显示GDDRAM中的数据（恢复正常显示）
}




/* 下面部分是 OLED 显示字符及数字函数 */


/*******************************************************************************
  * @brief  OLED显示字符宽度计算函数（内部函数）
  * @param  size 字体大小（8/16/24/32）
  * @retval 返回字体大小对应的字符宽度
*******************************************************************************/
uint8_t OLED_FontWidth(uint8_t size)
{
	uint8_t fontWidth;	//定义字符宽度
	
	if(size == 8)
		fontWidth = 6;
	else if(size == 16)
		fontWidth = 8;
	else if(size == 24)
		fontWidth = 12;
	else if(size == 32)
		fontWidth = 16;
	else
		fontWidth = 0;
	
	return fontWidth;
}


/*******************************************************************************
  * @brief  OLED显示ASCII字符函数
  * @param  line 行位置，范围：1~8
  * @param  column 列位置，范围：1~128
  * @param  chr 要显示的一个字符，范围：ASCII可见字符
  * @param  size 字体大小（8/16/24/32）
  * @retval 无
*******************************************************************************/
void OLED_ShowChar(uint8_t line, uint8_t column, char chr, uint8_t size)
{
	uint8_t fontWidth, fontLine;	// 定义变量存放字体宽度及字体显示的行数
	char temp;
	uint8_t i, j;
	
	fontWidth = OLED_FontWidth(size);	//计算字体宽度
	fontLine = size / 8;				//计算字体占用行数
	
	//逐行/页写入显示字符的数据
	for(j = 0; j < fontLine; j++)
	{
		OLED_SetCursor( line + j - 1, column - 1 );	//每行写入开始地址
		
		for (i = 0; i < fontWidth; i++)
		{
			if(size == 8 )
				temp = asc2_0806[chr - ' '][i + j * fontWidth];
			else if(size == 16)
				temp = asc2_1608[chr - ' '][i + j * fontWidth];
			else if(size == 24)
				temp = asc2_2412[chr - ' '][i + j * fontWidth];
			else if(size == 32)
				temp = asc2_3216[chr - ' '][i + j * fontWidth];
			else
				return;
			
			OLED_WriteData(temp);
		}
	}
}


/*******************************************************************************
  * @brief  计算次方函数（内部函数，用于OLED的数值显示）
  * @retval 返回值等于X的Y次方
*******************************************************************************/
uint32_t OLED_Pow(uint32_t x, uint32_t y)
{
	uint32_t result = 1;
	
	while(y--)
	{
		result *= x;
	}
	
	return result;
}


/*******************************************************************************
  * @brief  OLED显示数字（十进制，无符号数）
  * @param  line 行位置，范围：1~8
  * @param  column 列位置，范围：1~128
  * @param  number 要显示的数字，范围：0~4294967295
  * @param  length 要显示数字的长度，范围：1~10（不足位，前面补0）
  * @param  size 字体大小（8/16/24/32）
  * @retval 无
*******************************************************************************/
void OLED_ShowNum(uint8_t line, uint8_t column, uint32_t number, uint8_t length, uint8_t size)
{
	uint8_t i, fontWidth;	//定义变量存放字体宽度
	
	fontWidth = OLED_FontWidth(size);	//计算字体宽度	
	
	for (i = 0; i < length; i++)							
	{
		OLED_ShowChar(line, column + i * fontWidth, number / OLED_Pow(10, length - i - 1) % 10 + '0', size);
	}
}


/*******************************************************************************
  * @brief  OLED显示带符号数字（十进制，带符号数）
  * @param  line 起始行位置，范围：1~8
  * @param  column 起始列位置，范围：1~128
  * @param  number 要显示的数字，范围：-2147483648~2147483647
  * @param  length 显示的长度，其中符号已占用1位，范围：1~10（不足位，符号后补0）
  * @param  size 字体大小（8/16/24/32）
  * @retval 无
*******************************************************************************/
void OLED_ShowSignedNum(uint8_t line, uint8_t column, int32_t number, uint8_t length, uint8_t size)
{
	uint8_t i, fontWidth;	//定义变量存放字体宽度
	
	fontWidth = OLED_FontWidth(size);	//计算字体宽度
	
	// 显示符号
	if (number >= 0)
	{
		OLED_ShowChar(line, column, '+', size);
	}
	else
	{
		OLED_ShowChar(line, column, '-', size);
		number = -number;
	}
	
	// 显示数值
	for (i = 0; i < length - 1; i++)							
	{
		OLED_ShowChar(line, column + (i + 1) * fontWidth, number / OLED_Pow(10, length - i - 2) % 10 + '0', size);
	}
}


/*******************************************************************************
  * @brief  OLED显示数字十六进制值（无符号十六进制数）
  * @param  line 起始行位置，范围：1~8
  * @param  column 起始列位置，范围：1~128
  * @param  number 要显示的数字，范围：0~0xFFFFFFFF
  * @param  length 要显示数字的长度，范围：1~8
  * @param  size 字体大小（8/16/24/32）
  * @retval 无
*******************************************************************************/
void OLED_ShowHexNum(uint8_t line, uint8_t column, uint32_t number, uint8_t length, uint8_t size)
{
	uint8_t i, singleNumber, fontWidth;	//定义变量存放字体宽度
	
	fontWidth = OLED_FontWidth(size);	//计算字体宽度
	
	for (i = 0; i < length; i++)							
	{
		singleNumber = number / OLED_Pow(16, length - i - 1) % 16;	//要显示的一位
		
		if (singleNumber < 10)
		{
			OLED_ShowChar(line, column + i * fontWidth, singleNumber + '0', size);
		}
		else
		{
			OLED_ShowChar(line, column + i * fontWidth, singleNumber - 10 + 'A', size);
		}
	}
}


/*******************************************************************************
  * @brief  OLED显示数字二进制值（无符号二进制数）
  * @param  line 起始行位置，范围：1~8
  * @param  column 起始列位置，范围：1~128
  * @param  number 要显示的数字，范围：0~1111 1111 1111 1111
  * @param  length 要显示数字的长度，范围：1~16
  * @param  size 字体大小（8/16/24/32）
  * @retval 无
*******************************************************************************/
void OLED_ShowBinNum(uint8_t line, uint8_t column, uint32_t number, uint8_t length, uint8_t size)
{
	uint8_t i, fontWidth;	//定义变量存放字体宽度
	
	fontWidth = OLED_FontWidth(size);	//计算字体宽度
	
	for (i = 0; i < length; i++)							
	{
		OLED_ShowChar(line, column + i * fontWidth, number / OLED_Pow(2, length - i - 1) % 2 + '0', size);
	}
}



/* 下面部分是 OLED 显示中文字符及字符串函数（显示的汉字字库位于 OLED_Font.h）   */


/*******************************************************************************
  * @brief  OLED显示中文字符
  * @param  line 行位置，范围：1~8
  * @param  column 列位置，范围：1~128
  * @param  *chs : 要显示的中文字符（双引号）
  * @param  size 字体大小（16/24/32/64）
  * @retval 无
*******************************************************************************/
void OLED_ShowChsChar(uint8_t line, uint8_t column, char *chs, uint8_t size)
{      	
	// 定义变量存放字体宽度及字体显示的行数
	uint8_t fontLine;		//存储汉字占用的行数	
	uint8_t i, j;			//循环控制变量
	uint16_t fontNo = 0;	//存储找到的汉字编号
	uint16_t fontCount;		//存储字库中汉字的总数量
	uint8_t chsChar;		//存储字库数据的一个字节

	
	// 计算字库中汉字的总数量
	if(size == 16)
		fontCount = sizeof(hzk_16) / sizeof(HZK_GB16);
	else if(size == 24)
		fontCount = sizeof(hzk_24) / sizeof(HZK_GB24);
	else if(size == 32)
		fontCount = sizeof(hzk_32) / sizeof(HZK_GB32);
	else if(size == 64)
		fontCount = sizeof(hzk_64) / sizeof(HZK_GB64);
	else
		return;	
	
	// 在中文字库中查找要显示的汉字，若找到，fontNo为其编号，否则为0（指向字库中的全角空格）
	for(i = 0; i < fontCount; i++)
	{
		// 根据size在指定的字库中查找
		if( size==16 && hzk_16[i].Index[0]==*(chs) && hzk_16[i].Index[1]==*(chs+1))
			fontNo = i;		
		else if( size==24 && hzk_24[i].Index[0]==*(chs) && hzk_24[i].Index[1]==*(chs+1))
			fontNo = i;
		else if( size==32 && hzk_32[i].Index[0]==*(chs) && hzk_32[i].Index[1]==*(chs+1))
			fontNo = i;
		else if( size==64 && hzk_64[i].Index[0]==*(chs) && hzk_64[i].Index[1]==*(chs+1))
			fontNo = i;
		
		// 找到则退出查找		
		if(fontNo != 0)		
			break;
	}
	
	// 计算字体占用行数
	fontLine = size / 8;
	
	//逐行写入显示字符的数据
	for(j = 0; j < fontLine; j++)
	{
		OLED_SetCursor( line + j - 1, column - 1 );		//每行/页写入开始地址
		
		for (i = 0; i < size; i++)
		{
			if(size == 16)
				chsChar = hzk_16[fontNo].Msk[i + j * size];
			else if(size == 24)
				chsChar = hzk_24[fontNo].Msk[i + j * size];
			else if(size == 32)
				chsChar = hzk_32[fontNo].Msk[i + j * size];
			else if(size == 64)
				chsChar = hzk_64[fontNo].Msk[i + j * size];
			else
				return;
			
			OLED_WriteData(chsChar);
		}
	}
}


/*******************************************************************************
  * @brief  OLED显示中英文字符串函数
  * @说明   不支持的英文符号不显示，字体大小设为8，所有汉字不显示；字体大小设
            为64，非汉字不显示
  * @param  line 行位置，范围：1~8
  * @param  column 列位置，范围：1~128
  * @param  string 要显示的中英文字符串
  * @param  size 字体大小（8/16/24/32/64）
  * @retval 无
*******************************************************************************/
void OLED_ShowString(uint8_t line, uint8_t column, char *str, uint8_t size)
{
	// 定义所需变量
	uint8_t	fontWidth;			//定义变量存放字体宽度
	uint8_t colpos = column;	//横坐标控制变量
	
	fontWidth = OLED_FontWidth(size);	//计算字体宽度
	
	while( *str != '\0' )		//判断字符串是否结束
	{
		if( (uint8_t)*str > 0x80 )		//字符为中文字符
		{
			// 汉字字体大小不是8则显示	
			if( size != 8 )
			{
				//显示该中文字符
				OLED_ShowChsChar(line, colpos, str, size);				
				//准备下一个字符
				colpos += size;		//横坐标移动一个中文字符宽度
			}
			
			str += 2;			//地址自增（utf-8中文占用3个字节）
		}
		else			//字符为ASCII字符
		{
			if( *str > '~' || *str < ' ')	//非法字符不显示
			{
				str++;		//地址自增
				continue;	//跳过显示
			}
			
			// 英文字符字体大小不是64则显示	
			if( size != 64 )
			{
				// 显示该ASCII字符
				OLED_ShowChar(line, colpos, *str, size);				
				// 准备下一个字符
				colpos += fontWidth;	//横坐标移动一个英文字符宽度
			}
			
			str++;	//地址自增
		}		
	}
}


/* 下面部分是 OLED 显示 BMP 图像（图像点阵位于 OLED_Bmp.h） */

/*******************************************************************************
  * @brief  OLED显示点阵图片函数
  * @param  line：图片显示起始行(1-8行）
  * @param  col： 图片显示起始列（1-128列）
  * @param  width：显示点阵图片的宽度（多少列，1-128)
  * @param  height：显示点阵图片的高度（多少行,1-8）
  * @param  BMP[]：要写入的图片数组，在 OLED_Bmp.h文件中定义
  * @retval 无
*******************************************************************************/
void OLED_ShowBmp(uint8_t line, uint8_t column, uint8_t width, uint8_t height, uint8_t *BMP)
{
	uint8_t i, j;
	
	for(i = 0; i < height; i++)
	{
		OLED_SetCursor( line + i - 1, column - 1 );	//每行/页写入开始地址
		
		for( j = 0; j < width; j++)
		{
			OLED_WriteData( BMP[ i * width + j ] );
		}
	}
}

/*******************************************************************************
  * @brief  OLED初始化
  * @param  无
  * @retval 无
*******************************************************************************/
void OLED_Init(void)
{
	uint32_t i, j;
	
	for (i = 0; i < 1000; i++)			//上电延时
	{
		for (j = 0; j < 1000; j++);
	}
	
	OLED_I2C_GPIO_Init();			//端口初始化
	
	OLED_WriteCommand(0xAE);	//关闭显示
	
	OLED_WriteCommand(0xD5);	//设置显示时钟分频比/振荡器频率
	OLED_WriteCommand(0x80);
	
	OLED_WriteCommand(0xA8);	//设置多路复用率
	OLED_WriteCommand(0x3F);
	
	OLED_WriteCommand(0xD3);	//设置显示偏移
	OLED_WriteCommand(0x00);
	
	OLED_WriteCommand(0x40);	//设置显示开始行
	
	OLED_WriteCommand(0xA1);	//设置左右方向，0xA1正常 0xA0左右反置
	
	OLED_WriteCommand(0xC8);	//设置上下方向，0xC8正常 0xC0上下反置

	OLED_WriteCommand(0xDA);	//设置COM引脚硬件配置
	OLED_WriteCommand(0x12);
	
	OLED_WriteCommand(0x81);	//设置对比度控制
	OLED_WriteCommand(0xCF);

	OLED_WriteCommand(0xD9);	//设置预充电周期
	OLED_WriteCommand(0xF1);

	OLED_WriteCommand(0xDB);	//设置VCOMH取消选择级别
	OLED_WriteCommand(0x30);

	OLED_WriteCommand(0xA4);	//设置整个显示打开/关闭

	OLED_WriteCommand(0xA6);	//设置正常/倒转显示

	OLED_WriteCommand(0x8D);	//设置充电泵
	OLED_WriteCommand(0x14);

	OLED_WriteCommand(0xAF);	//开启显示
		
	OLED_Clear();				//OLED清屏
}
