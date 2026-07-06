#ifndef __HX711_H
#define __HX711_H

#include "stm32f10x.h"

/* HX711 引脚定义 - PB12(DT), PB13(SCK) */
#define HX711_SCK_PORT      GPIOB
#define HX711_SCK_PIN       GPIO_Pin_13
#define HX711_SCK_RCC       RCC_APB2Periph_GPIOB

#define HX711_DT_PORT       GPIOB
#define HX711_DT_PIN        GPIO_Pin_12
#define HX711_DT_RCC        RCC_APB2Periph_GPIOB

/* 引脚操作宏 */
#define HX711_SCK_HIGH()    GPIO_SetBits(HX711_SCK_PORT, HX711_SCK_PIN)
#define HX711_SCK_LOW()     GPIO_ResetBits(HX711_SCK_PORT, HX711_SCK_PIN)
#define HX711_DT_READ()     GPIO_ReadInputDataBit(HX711_DT_PORT, HX711_DT_PIN)

/* 校准参数 - 需要根据实际传感器校准 */
#define HX711_SCALE_FACTOR  430.0f  // 比例因子（需要根据砝码校准）

/* 零点偏移 - 通过HX711_Tare()自动获取，或手动设置 */
extern int32_t HX711_ZeroOffset;
void HX711_SetZeroOffset(int32_t offset);

/* 函数声明 */
void HX711_Init(void);                      // 初始化HX711
int32_t HX711_Read(void);                   // 读取原始24位数据
int32_t HX711_Read_Average(uint8_t times);  // 多次平均读取
float HX711_Get_Weight(void);               // 获取重量（克）
int32_t HX711_Tare(void);                   // 校准零点（去皮）
int32_t HX711_Get_RawValue(void);           // 获取原始ADC值

#endif /* __HX711_H */
