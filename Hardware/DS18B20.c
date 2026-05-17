/**
  ******************************************************************************
  * @file    DS18B20.c
  * @author  AI大模型-Kimi
  * @date    2025-10-19
  * @version 1.0.0
  * @brief   DS18B20 单总线温度传感器驱动实现
  * @details
  *          (1) 严格遵循 1-Wire 时序，72 MHz 下 ±1 μs
  *          (2) 温度转换精度 12 bit（默认）
  * @note    禁止在时序内开启中断
  * @modify  2025-10-19 首次发布
  ******************************************************************************
**/

/*===================== 依赖头文件 =====================*/
#include "DS18B20.h"

/*===================== 本地宏定义 =====================*/
#define SKIP_ROM     0xCC      // 跳过 ROM 命令
#define CONVERT_T    0x44      // 启动温度转换
#define READ_SCRATCH 0xBE      // 读暂存器

/*===================== 本地函数原型 =====================*/
static uint8_t DS18B20_Reset(void);        // 复位并检测存在脉冲
static void    DS18B20_WriteByte(uint8_t dat); // 写 1 字节
static uint8_t DS18B20_ReadByte(void);         // 读 1 字节


/**
  ******************************************************************************
  * 函数片段：引脚方向切换
  * 说明：PB5 开漏输出模式下，通过 CRL 寄存器快速切换输入/输出
  ******************************************************************************
**/
static void DQ_OUT_MODE(void)
{
    GPIOB->CRL &= ~(0xF << 20);           // 清掉 PB5 原有配置位
    GPIOB->CRL |=  (0x3 << 20);           // 推挽输出 50 MHz（开漏已在初始化完成）
}

static void DQ_IN_MODE(void)
{
    GPIOB->CRL &= ~(0xF << 20);           // 清掉
    GPIOB->CRL |=  (0x8 << 20);           // 浮空输入
}


/**
  ******************************************************************************
  * @brief  模块初始化函数
  * @param  无
  * @retval 0 成功；1 无器件应答
  * @note   配置 PB5 为开漏输出，上拉，并执行一次空复位
  *******************************************************************************/
uint8_t DS18B20_Init(void)
{
    GPIO_InitTypeDef gpio_init;

    /* 使能 GPIOB 时钟 */
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);

    /* 配置 PB5 为开漏输出模式，最大速度 50 MHz */
    gpio_init.GPIO_Pin   = GPIO_Pin_5;
    gpio_init.GPIO_Mode  = GPIO_Mode_Out_OD;   // 开漏输出
    gpio_init.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOB, &gpio_init);

    /* 总线空闲高电平 */
    DS18B20_DQ_OUT = 1;
    Delay_us(5);

    /* 执行一次复位，检测器件是否存在 */
    if (DS18B20_Reset() != 0)
        return 1;   // 无应答

    return 0;       // 成功
}


/**
  ******************************************************************************
  * @brief  复位 1-Wire 总线并检测存在脉冲
  * @param  无
  * @retval 0 检测到存在脉冲；1 无应答
  *******************************************************************************/
static uint8_t DS18B20_Reset(void)
{
    uint8_t retry = 0;

    DQ_OUT_MODE();          // 主机输出
    DS18B20_DQ_OUT = 0;     // 拉低总线
    Delay_us(480);          // 复位低电平 ≥480 μs

    DS18B20_DQ_OUT = 1;     // 释放总线
    Delay_us(70);           // 等待 15~60 μs 的存在脉冲

    DQ_IN_MODE();           // 切换输入
    while (DS18B20_DQ_IN && retry < 200)  // 等待从机拉低
    {
        retry++;
        Delay_us(1);
    }
    if (retry >= 200)
        return 1;           // 超时无应答

    retry = 0;
    while (!DS18B20_DQ_IN && retry < 240) // 等待释放
    {
        retry++;
        Delay_us(1);
    }
    if (retry >= 240)
        return 1;

    return 0;               // 检测到存在脉冲
}


/**
  ******************************************************************************
  * @brief  写 1 字节到 DS18B20
  * @param  dat：待写字节
  * @retval 无
  *******************************************************************************/
static void DS18B20_WriteByte(uint8_t dat)
{
    uint8_t i;
    DQ_OUT_MODE();
    for (i = 0; i < 8; i++)
    {
        DS18B20_DQ_OUT = 0;      // 产生写时隙低电平
        Delay_us(2);             // 1 μs 拉低保持
        if (dat & 0x01)
            DS18B20_DQ_OUT = 1;  // 写 1
        else
            DS18B20_DQ_OUT = 0;  // 写 0
        Delay_us(60);            // 整个时隙 60~120 μs
        DS18B20_DQ_OUT = 1;      // 释放
        Delay_us(2);
        dat >>= 1;
    }
}


/**
  ******************************************************************************
  * @brief  从 DS18B20 读 1 字节
  * @param  无
  * @retval 读到的字节
  *******************************************************************************/
static uint8_t DS18B20_ReadByte(void)
{
    uint8_t i, data = 0;
    for (i = 0; i < 8; i++)
    {
        DQ_OUT_MODE();
        DS18B20_DQ_OUT = 0;      // 产生读时隙低电平
        Delay_us(2);
        DS18B20_DQ_OUT = 1;      // 释放
        Delay_us(2);

        DQ_IN_MODE();
        Delay_us(12);            // 等待从机输出稳定
        if (DS18B20_DQ_IN)
            data |= (0x01 << i);
        Delay_us(50);            // 完成时隙
    }
    return data;
}


/**
  ******************************************************************************
  * @brief  读取温度值
  * @param  无
  * @retval 成功：浮点摄氏度；失败：-999.0
  * @detail
  *         - 复位 → 跳过 ROM → 启动转换 → 等待 → 复位 → 读暂存器 → 计算温度
  *******************************************************************************/
float DS18B20_ReadTemp(void)
{
    uint8_t  TL, TH;
    int16_t  temp;
    float    result;

    /* 启动温度转换 */
    if (DS18B20_Reset() != 0)
        return -999.0f;
    DS18B20_WriteByte(SKIP_ROM);
    DS18B20_WriteByte(CONVERT_T);

    /* 等待转换完成（最大 750 ms@12bit） */
    Delay_ms(750);

    /* 读取暂存器 */
    if (DS18B20_Reset() != 0)
        return -999.0f;
    DS18B20_WriteByte(SKIP_ROM);
    DS18B20_WriteByte(READ_SCRATCH);

    TL = DS18B20_ReadByte();  // LSB
    TH = DS18B20_ReadByte();  // MSB

    temp = (TH << 8) | TL;    // 16 位有符号
    result = temp * 0.0625f;  // 每 LSB = 0.0625 °C

    return result;
}
