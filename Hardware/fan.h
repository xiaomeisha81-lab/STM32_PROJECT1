#ifndef __FAN_H
#define __FAN_H

#include "stm32f10x.h"

// 风扇控制引脚 (PA7)
#define FAN_PORT        GPIOA
#define FAN_PIN         GPIO_Pin_7

// 风扇状态
typedef enum
{
    FAN_OFF = 0,
    FAN_ON = 1
} FanState;

// 函数声明
void Fan_Init(void);            // 初始化风扇
void Fan_On(void);              // 打开风扇
void Fan_Off(void);             // 关闭风扇
void Fan_Set(uint8_t state);    // 设置风扇状态 (0/1)
uint8_t Fan_GetState(void);     // 获取风扇当前状态

#endif /* __FAN_H */