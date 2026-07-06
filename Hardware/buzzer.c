#include "buzzer.h"

void Buzzer_Init(void)
{
    GPIO_InitTypeDef g;
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);
    g.GPIO_Pin = BUZZER_PIN;
    g.GPIO_Mode = GPIO_Mode_Out_PP;
    g.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(BUZZER_PORT, &g);
    GPIO_ResetBits(BUZZER_PORT, BUZZER_PIN);  // 初始低电平（不响）
}

void Buzzer_On(void)
{
    GPIO_SetBits(BUZZER_PORT, BUZZER_PIN);   // 高电平 → 响
}

void Buzzer_Off(void)
{
    GPIO_ResetBits(BUZZER_PORT, BUZZER_PIN); // 低电平 → 不响
}

void Buzzer_Set(uint8_t on)
{
    if (on)
        Buzzer_On();
    else
        Buzzer_Off();
}