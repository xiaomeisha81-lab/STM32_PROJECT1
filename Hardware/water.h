#ifndef __WATER_LEVEL_H
#define __WATER_LEVEL_H

#include "stm32f10x.h"

/* 水位+水泵集成模块 (数字式)
 * 接线: IO->PA6, GND->GND, VIN+->5V, VIN-->GND
 * 原理: IO输出高电平=水位低, 输出低电平=水位高
 *       同时IO作为控制信号,高电平启动水泵
 */

#define WATER_PUMP_IO_PORT      GPIOA
#define WATER_PUMP_IO_PIN       GPIO_Pin_6

// 水位状态枚举
typedef enum
{
    WATER_STATUS_LOW = 0,      // 水位低 (需要加水)
    WATER_STATUS_HIGH          // 水位高 (停止加水)
} WaterLevelStatus;

// 函数声明
void WaterLevel_Init(void);                    // 初始化IO
uint8_t WaterLevel_Get_Status(void);           // 获取水位状态 (0=低, 1=高)
void WaterPump_Set(uint8_t on);                // 控制水泵 (1=开, 0=关)
uint8_t WaterPump_Get_State(void);             // 获取水泵状态

#endif /* __WATER_LEVEL_H */
