#include "hx711.h"
#include "Delay.h"

/* 零点偏移（全局变量，初始化时自动校准） */
int32_t HX711_ZeroOffset = 0;

void HX711_SetZeroOffset(int32_t offset)
{
    HX711_ZeroOffset = offset;
}

/* 微秒延时 - 使用内联汇编实现更精确的时序 */
static void delay_us_inline(uint32_t us)
{
    volatile uint32_t count;
    while (us--)
    {
        count = 8;  // 72MHz下约1us
        while (count--);
    }
}

/**
  * @brief  HX711 初始化
  * @param  无
  * @retval 无
  */
void HX711_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    // 使能时钟
    RCC_APB2PeriphClockCmd(HX711_SCK_RCC | HX711_DT_RCC, ENABLE);

    // SCK 输出模式
    GPIO_InitStructure.GPIO_Pin = HX711_SCK_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(HX711_SCK_PORT, &GPIO_InitStructure);

    // DT 输入模式
    GPIO_InitStructure.GPIO_Pin = HX711_DT_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(HX711_DT_PORT, &GPIO_InitStructure);

    // 初始状态
    HX711_SCK_LOW();

    // 自动去皮（空载校准零点）- 减少次数避免阻塞
    HX711_ZeroOffset = HX711_Read_Average(3);
}

/**
  * @brief  读取HX711原始数据
  * @param  无
  * @retval 24位ADC值
  */
int32_t HX711_Read(void)
{
    int32_t count = 0;
    uint8_t i;
    uint32_t timeout;

    // 等待DT变低（数据准备好），添加超时保护防止死循环
    timeout = 100000;  // 约100ms超时
    while (HX711_DT_READ() == 1)
    {
        if (--timeout == 0) return 0;  // 超时返回0
    }

    // 读取24位数据
    for (i = 0; i < 24; i++)
    {
        HX711_SCK_HIGH();
        delay_us_inline(1);
        count = count << 1;
        HX711_SCK_LOW();
        delay_us_inline(1);
        if (HX711_DT_READ())
        {
            count++;
        }
    }

    // 第25个时钟脉冲，设置增益为128
    HX711_SCK_HIGH();
    delay_us_inline(1);
    HX711_SCK_LOW();
    delay_us_inline(1);

    // 转换为有符号数
    if (count & 0x800000)
    {
        count |= 0xFF000000;  // 符号扩展
    }

    return count;
}

/**
  * @brief  获取平均ADC值（滤波）
  * @param  times: 平均次数
  * @retval 平均ADC值
  */
int32_t HX711_Read_Average(uint8_t times)
{
    int32_t sum = 0;
    uint8_t i;

    for (i = 0; i < times; i++)
    {
        sum += HX711_Read();
    }

    return sum / times;
}

/**
  * @brief  获取重量值（克）
  * @param  无
  * @retval 重量值（克），需要校准
  */
float HX711_Get_Weight(void)
{
    int32_t adc_value;
    float weight;

    // 读取ADC值
    adc_value = HX711_Read_Average(5);

    // 计算重量：weight = (adc_value - zero_offset) / scale_factor
    weight = (float)(adc_value - HX711_ZeroOffset) / HX711_SCALE_FACTOR;

    // 确保重量不为负
    if (weight < 0)
    {
        weight = 0;
    }

    return weight;
}

/**
  * @brief  校准零点（去皮）
  * @param  无
  * @retval 零点ADC值
  */
int32_t HX711_Tare(void)
{
    int32_t zero_value;

    // 多次采样取平均
    zero_value = HX711_Read_Average(10);

    return zero_value;
}

/**
  * @brief  获取原始ADC值
  * @param  无
  * @retval 原始ADC值
  */
int32_t HX711_Get_RawValue(void)
{
    return HX711_Read_Average(3);
}
