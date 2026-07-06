#include "servo.h"
#include "Delay.h"

/*
 * SG90舵机驱动
 * 引脚: PA0 (TIM2_CH1)
 * 原理: 50Hz PWM, 脉宽500us~2500us对应0~180度
 *       TIM2时钟72MHz, 预分频72, 计数到20000 = 50Hz
 *       比较值500~2500对应脉宽
 */

static void Servo_PWM_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure;
    TIM_OCInitTypeDef TIM_OCInitStructure;

    /* 开启时钟 */
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);
    RCC_APB1PeriphClockCmd(SERVO_RCC_TIM, ENABLE);

    /* GPIO PA0 复用推挽输出 */
    GPIO_InitStructure.GPIO_Pin = SERVO_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(SERVO_PORT, &GPIO_InitStructure);

    /* TIM2 时基配置: 72MHz / 72 = 1MHz, 计数到20000 = 50Hz (20ms周期) */
    TIM_TimeBaseStructure.TIM_Period = 19999;
    TIM_TimeBaseStructure.TIM_Prescaler = 71;
    TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1;
    TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up;
    TIM_TimeBaseInit(SERVO_TIM, &TIM_TimeBaseStructure);

    /* PWM模式1 通道1 */
    TIM_OCInitStructure.TIM_OCMode = TIM_OCMode_PWM1;
    TIM_OCInitStructure.TIM_OutputState = TIM_OutputState_Enable;
    TIM_OCInitStructure.TIM_Pulse = SERVO_ANGLE_0;  /* 初始0度 */
    TIM_OCInitStructure.TIM_OCPolarity = TIM_OCPolarity_High;
    TIM_OCInitStructure.TIM_OCIdleState = TIM_OCIdleState_Reset;
    TIM_OC1Init(SERVO_TIM, &TIM_OCInitStructure);

    TIM_OC1PreloadConfig(SERVO_TIM, TIM_OCPreload_Enable);
    TIM_Cmd(SERVO_TIM, ENABLE);
}

void Servo_Init(void)
{
    Servo_PWM_Init();
    Servo_SetAngle(0);
}

/*
 * 设置舵机角度 (0~180)
 * 脉宽 = 500 + angle * 2000 / 180
 */
void Servo_SetAngle(uint16_t angle)
{
    uint16_t pulse;

    if (angle > 180) angle = 180;

    pulse = SERVO_ANGLE_0 + (uint32_t)angle * (SERVO_ANGLE_180 - SERVO_ANGLE_0) / 180;

    TIM_SetCompare1(SERVO_TIM, pulse);
}

/*
 * 投喂动作：转到90度 -> 等待1秒 -> 回到0度
 */
void Servo_Feed(void)
{
    Servo_SetAngle(90);
    Delay_ms(1000);
    Servo_SetAngle(0);
    Delay_ms(500);
}
