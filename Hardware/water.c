#include "water.h"

static uint8_t g_pump_state = 0;

/**
 * @brief 初始化水位+水泵模块
 * @note  PA6配置为开漏输出，既能输出控制信号，又能读取模块状态
 */
void WaterLevel_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);

    /* PA6配置为推挽输出，用于控制水泵 */
    GPIO_InitStructure.GPIO_Pin = WATER_PUMP_IO_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(WATER_PUMP_IO_PORT, &GPIO_InitStructure);

    /* 初始状态：关闭水泵 */
    GPIO_ResetBits(WATER_PUMP_IO_PORT, WATER_PUMP_IO_PIN);
    g_pump_state = 0;
}

/**
 * @brief 获取水位状态
 * @return 0=水位低(需要加水), 1=水位高(停止加水)
 * @note  该函数需要切换IO模式来读取模块输出状态
 */
uint8_t WaterLevel_Get_Status(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    uint8_t status;

    /* 切换到输入模式读取水位 */
    GPIO_InitStructure.GPIO_Pin = WATER_PUMP_IO_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPD;  /* 下拉输入 */
    GPIO_Init(WATER_PUMP_IO_PORT, &GPIO_InitStructure);

    /* 延时等待稳定 */
    volatile uint32_t i;
    for (i = 0; i < 1000; i++);

    /* 读取水位状态 */
    status = GPIO_ReadInputDataBit(WATER_PUMP_IO_PORT, WATER_PUMP_IO_PIN);

    /* 恢复输出模式 */
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_Init(WATER_PUMP_IO_PORT, &GPIO_InitStructure);

    /* 恢复之前的水泵状态 */
    if (g_pump_state)
        GPIO_SetBits(WATER_PUMP_IO_PORT, WATER_PUMP_IO_PIN);
    else
        GPIO_ResetBits(WATER_PUMP_IO_PORT, WATER_PUMP_IO_PIN);

    return status;
}

/**
 * @brief 控制水泵
 * @param on 1=开启水泵, 0=关闭水泵
 */
void WaterPump_Set(uint8_t on)
{
    g_pump_state = on ? 1 : 0;

    if (g_pump_state)
        GPIO_SetBits(WATER_PUMP_IO_PORT, WATER_PUMP_IO_PIN);
    else
        GPIO_ResetBits(WATER_PUMP_IO_PORT, WATER_PUMP_IO_PIN);
}

/**
 * @brief 获取水泵当前状态
 * @return 1=开启, 0=关闭
 */
uint8_t WaterPump_Get_State(void)
{
    return g_pump_state;
}
