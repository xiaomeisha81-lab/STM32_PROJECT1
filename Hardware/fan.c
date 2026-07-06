#include "fan.h"

static uint8_t fan_current_state = 0;

// 风扇初始化
void Fan_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    
    // 开启时钟
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);
    
    // 配置 PA7 为推挽输出
    GPIO_InitStructure.GPIO_Pin = FAN_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(FAN_PORT, &GPIO_InitStructure);
    
    // 初始状态：关闭
    Fan_Off();
}

// 打开风扇
void Fan_On(void)
{
    GPIO_SetBits(FAN_PORT, FAN_PIN);
    fan_current_state = FAN_ON;
}

// 关闭风扇
void Fan_Off(void)
{
    GPIO_ResetBits(FAN_PORT, FAN_PIN);
    fan_current_state = FAN_OFF;
}

// 设置风扇状态
void Fan_Set(uint8_t state)
{
    if(state == FAN_ON)
        Fan_On();
    else
        Fan_Off();
}

// 获取风扇当前状态
uint8_t Fan_GetState(void)
{
    return fan_current_state;
}