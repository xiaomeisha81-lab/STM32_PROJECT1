#ifndef __SERVO_H
#define __SERVO_H

#include "stm32f10x.h"

/* 舵机控制引脚 - PA0 (TIM2_CH1) */
#define SERVO_PORT      GPIOA
#define SERVO_PIN       GPIO_Pin_0
#define SERVO_TIM       TIM2
#define SERVO_RCC_TIM   RCC_APB1Periph_TIM2

/* 舵机角度定义 */
#define SERVO_ANGLE_0   500    /* 0度   - PWM脉宽500us  */
#define SERVO_ANGLE_90  1500   /* 90度  - PWM脉宽1500us */
#define SERVO_ANGLE_180 2500   /* 180度 - PWM脉宽2500us */

void Servo_Init(void);
void Servo_SetAngle(uint16_t angle);
void Servo_Feed(void);   /* 投喂动作：转到90度再回0度 */

#endif
