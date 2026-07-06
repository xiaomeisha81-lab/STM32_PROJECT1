#include "stm32f10x.h"
#include "Serial.h"
#include "Delay.h"
#include "dht11.h"
#include "OLED.h"
#include "mq2.h"
#include "water.h"
#include "hx711.h"
#include "ESP8266.h"
#include "MQTT.h"
#include "buzzer.h"
#include "servo.h"
#include <stdio.h>
#include <string.h>

/* 阈值定义 */
#define MQ2_THRESHOLD    100   /* 烟雾报警阈值 */
#define WEIGHT_THRESHOLD 50    /* 重量过低阈值(克)，低于此值触发投喂 */

/* 调试LED - PC13 */
static void Debug_LED_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOC, ENABLE);
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_13;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOC, &GPIO_InitStructure);
    GPIO_SetBits(GPIOC, GPIO_Pin_13);
}

static void Debug_LED_Blink(uint8_t times)
{
    uint8_t i;
    for (i = 0; i < times; i++)
    {
        GPIO_ResetBits(GPIOC, GPIO_Pin_13);
        Delay_ms(100);
        GPIO_SetBits(GPIOC, GPIO_Pin_13);
        Delay_ms(100);
    }
}

/* 传感器数据结构 */
typedef struct
{
    uint8_t temp;
    uint8_t humi;
    uint8_t dht_ok;
    uint16_t mq2_adc;
    float mq2_voltage;
    uint8_t water_status;
    uint8_t pump_on;
    float weight;
    uint8_t buzzer_state;
    uint8_t servo_state;     /* 舵机状态: 0=关闭, 1=投喂中 */
    uint8_t feed_flag;       /* 1=本次循环触发了投喂 */
} Sensor_Data_t;

/* 执行器控制状态（0=自动模式由传感器控制，1=手动模式由云端控制） */
static uint8_t buzzer_manual_mode = 0;
static uint8_t pump_manual_mode = 0;

/* 手动模式超时计数器 */
static uint16_t buzzer_manual_timeout = 0;
static uint16_t pump_manual_timeout = 0;
#define MANUAL_MODE_TIMEOUT_CYCLES  12  /* 12个周期 = 60秒后恢复自动模式 */

/* 读取所有传感器 */
static void Read_All_Sensors(Sensor_Data_t *data)
{
    data->dht_ok = (DHT11_Read_Data(&data->temp, &data->humi) == 0) ? 1 : 0;
    data->mq2_adc = MQ2_Get_ADC_Value();
    data->mq2_voltage = MQ2_Get_Voltage();
    data->water_status = WaterLevel_Get_Status();
    data->weight = HX711_Get_Weight();
}

/* 水位-水泵联动控制（仅在自动模式下生效） */
static void Water_Pump_Control(Sensor_Data_t *data)
{
    if (pump_manual_mode) return;

    if (data->water_status == WATER_STATUS_LOW)
    {
        WaterPump_Set(1);
        data->pump_on = 1;
    }
    else
    {
        WaterPump_Set(0);
        data->pump_on = 0;
    }
}

/* 自动投喂控制 - 重量低于阈值时舵机转动投喂 */
static void Auto_Feed_Control(Sensor_Data_t *data)
{
    static uint8_t feed_done_count = 0;  /* 投喂完成后保持状态计数 */
    
    /* 如果之前有投喂，保持状态一段时间后再清除 */
    if (feed_done_count > 0)
    {
        feed_done_count--;
        if (feed_done_count == 0)
        {
            data->servo_state = 0;  /* 保持时间结束，清除状态 */
            data->feed_flag = 0;
        }
        return;  /* 正在保持状态，不检查新的投喂条件 */
    }
    
    data->feed_flag = 0;
    data->servo_state = 0;  /* 默认关闭状态 */

    if ((int)data->weight < WEIGHT_THRESHOLD)
    {
        printf("[FEED] Weight %.0fg < %dg, feeding...\r\n", data->weight, WEIGHT_THRESHOLD);
        data->servo_state = 1;  /* 投喂中 */
        data->feed_flag = 1;
        Servo_Feed();
        feed_done_count = 6;  /* 保持6个周期(30秒)，确保云平台能收到状态 */
        printf("[FEED] Feed done. servo_state will keep 1 for 30s\r\n");
    }
}

/* 处理云端下发的指令 */
static void Process_Cloud_Command(Sensor_Data_t *data)
{
    uint8_t buzzer_cmd = 255;
    uint8_t pump_cmd = 255;
    uint8_t servo_cmd = 255;

    if (Flag_Usart3_Idle == 1)
    {
        Flag_Usart3_Idle = 0;

        if (strstr(Usart3_buff, "+MQTTSUBRECV") != NULL)
        {
            printf("[CLOUD] Received command: %s\r\n", Usart3_buff);

            if (MQTT_ParseCommand(Usart3_buff, &buzzer_cmd, &pump_cmd, &servo_cmd))
            {
                /* 处理蜂鸣器指令 */
                if (buzzer_cmd != 255)
                {
                    buzzer_manual_mode = 1;
                    buzzer_manual_timeout = 0;  /* 重置超时计数器 */
                    if (buzzer_cmd)
                        Buzzer_On();
                    else
                        Buzzer_Off();
                    data->buzzer_state = buzzer_cmd;
                    printf("[CLOUD] Buzzer set to %s (manual mode)\r\n", buzzer_cmd ? "ON" : "OFF");
                }

                /* 处理水泵指令 */
                if (pump_cmd != 255)
                {
                    pump_manual_mode = 1;
                    pump_manual_timeout = 0;  /* 重置超时计数器 */
                    WaterPump_Set(pump_cmd);
                    data->pump_on = pump_cmd;
                    printf("[CLOUD] Pump set to %s (manual mode)\r\n", pump_cmd ? "ON" : "OFF");
                }

                /* 处理舵机指令（投喂一次） */
                if (servo_cmd != 255 && servo_cmd == 1)
                {
                    printf("[CLOUD] Servo feed triggered!\r\n");
                    data->servo_state = 1;
                    Servo_Feed();
                    data->feed_flag = 1;
                    data->servo_state = 0;
                }
            }
        }

        memset(Usart3_buff, 0, sizeof(Usart3_buff));
        len3 = 0;
    }
}

/* OLED显示 */
static void OLED_Display_Data(Sensor_Data_t *data)
{
    static char buf[20];

    if (data->dht_ok)
        sprintf(buf, "T:%2dC H:%2d%%", data->temp, data->humi);
    else
        sprintf(buf, "T:-- H:--");
    OLED_ShowString(1, 1, buf);

    sprintf(buf, "MQ2:%-4d B:%s", data->mq2_adc, data->buzzer_state ? "ON" : "OFF");
    OLED_ShowString(2, 1, buf);

    sprintf(buf, "W:%s P:%s",
            data->water_status == WATER_STATUS_LOW ? "LOW" : "HGH",
            data->pump_on ? "ON" : "OFF");
    OLED_ShowString(3, 1, buf);

    sprintf(buf, "G:%.0fg S:%s", data->weight, data->servo_state ? "ON" : "OFF");
    OLED_ShowString(4, 1, buf);
}

/* 串口打印 */
static void Serial_Print_Data(Sensor_Data_t *data)
{
    printf("\r\n========== Sensor Data ==========\r\n");
    if (data->dht_ok)
        printf("[DHT11] Temp: %dC, Humi: %d%%\r\n", data->temp, data->humi);
    else
        printf("[DHT11] Error!\r\n");
    printf("[MQ2]   ADC: %d, Voltage: %.2fV\r\n", data->mq2_adc, data->mq2_voltage);
    printf("[Water] Status: %s, Pump: %s (%s)\r\n",
           data->water_status == WATER_STATUS_LOW ? "LOW" : "HIGH",
           data->pump_on ? "ON" : "OFF",
           pump_manual_mode ? "Manual" : "Auto");
    printf("[HX711] Weight: %.1f g (threshold: %dg)\r\n", data->weight, WEIGHT_THRESHOLD);
    printf("[Buzzer] State: %s (%s)\r\n",
           data->buzzer_state ? "ON" : "OFF",
           buzzer_manual_mode ? "Manual" : "Auto");
    printf("[Servo]  State: %s\r\n", data->servo_state ? "ON" : "OFF");
    printf("==================================\r\n");
}

int main(void)
{
    Sensor_Data_t sensor_data = {0};
    uint16_t loop_count = 0;

    /* 系统初始化 */
    SystemInit();
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);

    Debug_LED_Init();
    Debug_LED_Blink(3);

    /* 串口1初始化 (调试串口) */
    Serial_Init(115200);
    printf("\r\n*** Smart Monitor System v2.5 ***\r\n");

    /* OLED GPIO测试 - 可以用示波器检测PB8和PB9是否有波形 */
    printf("[OLED] GPIO test - toggle PB8/PB9...\r\n");
    OLED_GPIO_Test();
    
    /* OLED初始化 */
    printf("[OLED] Starting init...\r\n");
    OLED_Init();
    printf("[OLED] Init completed\r\n");
    
    /* 延时等待OLED稳定 */
    Delay_ms(500);
    
    /* OLED测试 - 填充全屏 */
    printf("[OLED] Full screen ON test...\r\n");
    uint8_t y, x;
    for(y = 0; y < 8; y++)
    {
        OLED_SetCursor(y, 0);
        for(x = 0; x < 128; x++)
        {
            OLED_WriteData(0xFF);  // 全亮测试
        }
    }
    printf("[OLED] All pixels should be ON now\r\n");
    Delay_ms(3000);  // 显示3秒
    
    OLED_Clear();
    OLED_ShowString(1, 1, "Smart Monitor");
    OLED_ShowString(2, 1, "System Init...");
    printf("[OLED] Text display test done\r\n");
    Delay_ms(1000);

    /* 传感器初始化 */
    DHT11_Init();
    printf("[OK] DHT11 Init\r\n");

    MQ2_Init();
    printf("[OK] MQ2 Init\r\n");

    WaterLevel_Init();
    printf("[OK] WaterLevel Init\r\n");

    HX711_Init();
    printf("[OK] HX711 Init\r\n");

    Buzzer_Init();
    Buzzer_Off();  /* 确保蜂鸣器初始关闭 */
    printf("[OK] Buzzer Init\r\n");

    Servo_Init();
    printf("[OK] Servo Init\r\n");

    Debug_LED_Blink(2);

    /* ESP8266和MQTT初始化 */
    OLED_ShowString(3, 1, "WiFi+MQTT Init");
    OLED_Update();

    MQTT_System_init();
    Debug_LED_Blink(3);

    OLED_Clear();
    OLED_ShowString(1, 1, "System Ready");
    OLED_ShowString(2, 1, "Uploading...");
    OLED_Update();
    Delay_ms(2000);
    OLED_Clear();

    printf("\r\n=== Main Loop Start ===\r\n");

    /* 重置手动模式，确保启动时为自动模式 */
    buzzer_manual_mode = 0;
    pump_manual_mode = 0;
    Buzzer_Off();  /* 确保蜂鸣器关闭 */

    /* 主循环 */
    while (1)
    {
        loop_count++;
        printf("\r\n--- Loop #%d ---\r\n", loop_count);

        /* 处理云端下发的指令 */
        Process_Cloud_Command(&sensor_data);

        /* 读取传感器 */
        Read_All_Sensors(&sensor_data);

        /* 水位-水泵联动控制（仅在自动模式下） */
        Water_Pump_Control(&sensor_data);

        /* 自动投喂 - 重量低于阈值时舵机转动 */
        Auto_Feed_Control(&sensor_data);

        /* 烟雾报警 - MQ2超过阈值时蜂鸣器响（仅在自动模式下） */
        if (!buzzer_manual_mode)
        {
            if (sensor_data.mq2_adc > MQ2_THRESHOLD)
            {
                Buzzer_On();
                sensor_data.buzzer_state = 1;
                printf("[ALARM] Smoke detected! MQ2=%d > %d\r\n", sensor_data.mq2_adc, MQ2_THRESHOLD);
            }
            else
            {
                Buzzer_Off();
                sensor_data.buzzer_state = 0;
            }
        }
        else
        {
            /* 手动模式超时检查 */
            buzzer_manual_timeout++;
            if (buzzer_manual_timeout >= MANUAL_MODE_TIMEOUT_CYCLES)
            {
                buzzer_manual_mode = 0;
                buzzer_manual_timeout = 0;
                Buzzer_Off();
                printf("[AUTO] Buzzer manual mode timeout, back to auto mode\r\n");
            }
        }

        /* 水泵手动模式超时检查 */
        if (pump_manual_mode)
        {
            pump_manual_timeout++;
            if (pump_manual_timeout >= MANUAL_MODE_TIMEOUT_CYCLES)
            {
                pump_manual_mode = 0;
                pump_manual_timeout = 0;
                printf("[AUTO] Pump manual mode timeout, back to auto mode\r\n");
            }
        }

        /* OLED显示 */
        OLED_Display_Data(&sensor_data);
        OLED_Update();

        /* 串口打印 */
        Serial_Print_Data(&sensor_data);

        /* 上传数据到OneNET云平台 */
        printf("[Upload] Sending to OneNET...\r\n");
        MQTT_PublishAllData(sensor_data.temp, sensor_data.humi,
                            sensor_data.mq2_adc, sensor_data.weight,
                            sensor_data.water_status, sensor_data.pump_on,
                            sensor_data.buzzer_state, sensor_data.servo_state);
        printf("[Upload] Done\r\n");

        /* LED心跳 */
        Debug_LED_Blink(1);

        /* 延时5秒 */
        Delay_ms(5000);
    }
}
