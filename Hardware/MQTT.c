#include "stm32f10x.h"
#include "OLED.h"
#include "Delay.h"
#include "Usart3.h"
#include "Serial.h"
#include "ESP8266.h"
#include "MQTT.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

/* WiFi配置 */
#define WIFI_SSID       "ESP"
#define WIFI_PWD        "111111111"

/* OneNET认证信息 - 产品ID: 97j3R2VE6X, 设备名: dev */
#define MQTT_USER_CFG   "AT+MQTTUSERCFG=0,1,\"dev\",\"97j3R2VE6X\",\"version=2018-10-31&res=products%2F97j3R2VE6X%2Fdevices%2Fdev&et=1893456000&method=md5&sign=p7Sy3Cfn%2Fw%2FtodG9SLvi0Q%3D%3D\",0,0,\"\"\r\n"
#define MQTT_CONN_CFG   "AT+MQTTCONN=0,\"mqtts.heclouds.com\",1883,1\r\n"

/* 发布Topic */
#define MQTT_PUB_TOPIC  "$sys/97j3R2VE6X/dev/thing/property/post"

/* 订阅Topic - 接收云端下发的指令 */
#define MQTT_SUB_TOPIC  "$sys/97j3R2VE6X/dev/thing/property/set"

/* 发送指令到ESP8266并打印调试信息 */
void Usart3_SendString_Show(const char *str)
{
    Usart_SendString2(USART3, (char*)str);
    printf("[ESP_TX] %s", str);
}

/* 等待ESP8266返回指定字符串（基于USART3空闲中断） */
uint8_t WaitFor(const char *ack, uint32_t timeout_ms)
{
    uint32_t e = 0;
    while(e < timeout_ms)
    {
        if (Flag_Usart3_Idle == 1)
        {
            Flag_Usart3_Idle = 0;
            if (strstr(Usart3_buff, ack) != NULL)
            {
                printf("[ESP_RX] %s\r\n", Usart3_buff);
                return 1;
            }
            memset(Usart3_buff, 0, sizeof(Usart3_buff));
            len3 = 0;
        }
        Delay_ms(5);
        e += 5;
    }
    return 0;
}

/* ===== 拆分发布函数 - 每次发布少量参数，避免AT命令超过256字节 ===== */

/* 发布温度和湿度 */
void MQTT_PublishTempHumi(int temp, int humi)
{
    char json[256];
    char cmd[350];

    sprintf(json,
        "{\\\"id\\\": \\\"123\\\"\\,\\\"version\\\": \\\"1.0\\\"\\,\\\"params\\\": {"
        "\\\"temp\\\": {\\\"value\\\": %d}\\, "
        "\\\"humi\\\": {\\\"value\\\": %d}}}",
        temp, humi);

    sprintf(cmd, "AT+MQTTPUB=0,\"%s\",\"%s\",0,0\r\n", MQTT_PUB_TOPIC, json);
    Usart3_SendString_Show(cmd);
    Delay_ms(800);
}

/* 发布烟雾浓度 */
void MQTT_PublishMQ2(int mq2_adc)
{
    char json[256];
    char cmd[350];

    sprintf(json,
        "{\\\"id\\\": \\\"123\\\"\\,\\\"version\\\": \\\"1.0\\\"\\,\\\"params\\\": {"
        "\\\"mq2\\\": {\\\"value\\\": %d}}}",
        mq2_adc);

    sprintf(cmd, "AT+MQTTPUB=0,\"%s\",\"%s\",0,0\r\n", MQTT_PUB_TOPIC, json);
    Usart3_SendString_Show(cmd);
    Delay_ms(800);
}

/* 发布重量 */
void MQTT_PublishWeight(int weight)
{
    char json[256];
    char cmd[350];

    sprintf(json,
        "{\\\"id\\\": \\\"123\\\"\\,\\\"version\\\": \\\"1.0\\\"\\,\\\"params\\\": {"
        "\\\"weight\\\": {\\\"value\\\": %d}}}",
        weight);

    sprintf(cmd, "AT+MQTTPUB=0,\"%s\",\"%s\",0,0\r\n", MQTT_PUB_TOPIC, json);
    Usart3_SendString_Show(cmd);
    Delay_ms(800);
}

/* 发布水位和水泵状态 */
void MQTT_PublishWaterPump(uint8_t water_status, uint8_t pump_on)
{
    char json[256];
    char cmd[350];

    sprintf(json,
        "{\\\"id\\\": \\\"123\\\"\\,\\\"version\\\": \\\"1.0\\\"\\,\\\"params\\\": {"
        "\\\"water_status\\\": {\\\"value\\\": %d}\\, "
        "\\\"pump_on\\\": {\\\"value\\\": %d}}}",
        water_status, pump_on);

    sprintf(cmd, "AT+MQTTPUB=0,\"%s\",\"%s\",0,0\r\n", MQTT_PUB_TOPIC, json);
    Usart3_SendString_Show(cmd);
    Delay_ms(800);
}

/* 发布蜂鸣器状态 */
void MQTT_PublishBuzzer(uint8_t buzzer_state)
{
    char json[256];
    char cmd[350];

    sprintf(json,
        "{\\\"id\\\": \\\"123\\\"\\,\\\"version\\\": \\\"1.0\\\"\\,\\\"params\\\": {"
        "\\\"buzzer\\\": {\\\"value\\\": %d}}}",
        buzzer_state);

    sprintf(cmd, "AT+MQTTPUB=0,\"%s\",\"%s\",0,0\r\n", MQTT_PUB_TOPIC, json);
    Usart3_SendString_Show(cmd);
    Delay_ms(800);
}

/* 发布舵机状态 */
void MQTT_PublishServo(uint8_t servo_state)
{
    char json[256];
    char cmd[350];

    sprintf(json,
        "{\\\"id\\\": \\\"123\\\"\\,\\\"version\\\": \\\"1.0\\\"\\,\\\"params\\\": {"
        "\\\"servo\\\": {\\\"value\\\": %d}}}",
        servo_state);

    sprintf(cmd, "AT+MQTTPUB=0,\"%s\",\"%s\",0,0\r\n", MQTT_PUB_TOPIC, json);
    Usart3_SendString_Show(cmd);
    Delay_ms(800);
}

/* 一键发布所有传感器数据 */
void MQTT_PublishAllData(int temp, int humi, int mq2_adc, int weight,
                          uint8_t water_status, uint8_t pump_on, 
                          uint8_t buzzer_state, uint8_t servo_state)
{
    printf("[MQTT] Publishing all data (split)...\r\n");

    MQTT_PublishTempHumi(temp, humi);
    MQTT_PublishMQ2(mq2_adc);
    MQTT_PublishWeight(weight);
    MQTT_PublishWaterPump(water_status, pump_on);
    MQTT_PublishBuzzer(buzzer_state);
    MQTT_PublishServo(servo_state);

    printf("[MQTT] All data published.\r\n");
}

/* ===== 云端指令接收与解析 ===== */

/* 订阅云端指令Topic */
void MQTT_Subscribe(void)
{
    char cmd[256];
    
    printf("[MQTT] Subscribing to command topic...\r\n");
    
    sprintf(cmd, "AT+MQTTSUB=0,\"%s\",0\r\n", MQTT_SUB_TOPIC);
    Usart3_SendString_Show(cmd);
    Delay_ms(2000);
    
    if (WaitFor("OK", 5000))
    {
        printf("[OK] MQTT Subscribed to %s\r\n", MQTT_SUB_TOPIC);
    }
    else
    {
        printf("[ERR] MQTT Subscribe failed!\r\n");
    }
}

/* 解析云端下发的JSON指令 */
uint8_t MQTT_ParseCommand(char *json, uint8_t *buzzer_cmd, uint8_t *pump_cmd, uint8_t *servo_cmd)
{
    char *p;
    
    *buzzer_cmd = 255;
    *pump_cmd = 255;
    *servo_cmd = 255;
    
    /* 查找 buzzer 字段 */
    p = strstr(json, "\"buzzer\"");
    if (p != NULL)
    {
        p = strstr(p, "\"value\"");
        if (p != NULL)
        {
            p = strchr(p, ':');
            if (p != NULL)
            {
                *buzzer_cmd = atoi(p + 1);
                printf("[CMD] Buzzer command: %d\r\n", *buzzer_cmd);
            }
        }
    }
    
    /* 查找 pump 字段 */
    p = strstr(json, "\"pump\"");
    if (p != NULL)
    {
        p = strstr(p, "\"value\"");
        if (p != NULL)
        {
            p = strchr(p, ':');
            if (p != NULL)
            {
                *pump_cmd = atoi(p + 1);
                printf("[CMD] Pump command: %d\r\n", *pump_cmd);
            }
        }
    }
    
    /* 查找 servo 字段 */
    p = strstr(json, "\"servo\"");
    if (p != NULL)
    {
        p = strstr(p, "\"value\"");
        if (p != NULL)
        {
            p = strchr(p, ':');
            if (p != NULL)
            {
                *servo_cmd = atoi(p + 1);
                printf("[CMD] Servo command: %d\r\n", *servo_cmd);
            }
        }
    }
    
    if (*buzzer_cmd != 255 || *pump_cmd != 255 || *servo_cmd != 255)
    {
        return 1;
    }
    
    return 0;
}

/* MQTT系统初始化 - 连接WiFi和OneNET */
void MQTT_System_init(void)
{
    printf("[MQTT] === System Init Start ===\r\n");

    printf("[MQTT] Init USART3...\r\n");
    Usart3_Init(115200);
    Delay_ms(1000);

    printf("[MQTT] ESP8266 RESTORE...\r\n");
    Usart3_SendString_Show("AT+RESTORE\r\n");
    if (WaitFor("ready", 10000))
    {
        printf("[OK] ESP8266 Restored\r\n");
    }
    else
    {
        printf("[WARN] ESP8266 Restore timeout, continuing...\r\n");
    }
    Delay_ms(2000);

    printf("[MQTT] AT Test...\r\n");
    if (!ESP8266_SendCmdOK("AT\r\n", 3000))
    {
        printf("[ERR] ESP8266 No Response! Check wiring.\r\n");
        OLED_ShowString(2, 1, "ESP No Resp!");
        OLED_Update();
        Delay_ms(2000);
    }
    else
    {
        printf("[OK] ESP8266 AT OK\r\n");
    }

    ESP8266_DisableEcho(2000);
    Delay_ms(500);

    if (ESP8266_SendCmdOK("AT+CWMODE=1\r\n", 2000))
    {
        printf("[OK] CWMODE=1\r\n");
    }
    Delay_ms(500);

    printf("[MQTT] Connecting WiFi: %s...\r\n", WIFI_SSID);
    OLED_Clear();
    OLED_ShowString(1, 1, "Connecting");
    OLED_ShowString(2, 1, "WiFi...");
    OLED_Update();

    if (!ESP8266_ConnectWiFi(WIFI_SSID, WIFI_PWD))
    {
        printf("[ERR] WiFi Connect Failed!\r\n");
        OLED_ShowString(2, 1, "WiFi FAIL!   ");
        OLED_Update();
        Delay_ms(3000);
    }
    else
    {
        printf("[OK] WiFi Connected!\r\n");
        OLED_ShowString(2, 1, "WiFi OK!     ");
        OLED_Update();
    }
    Delay_ms(2000);

    printf("[MQTT] MQTT USERCFG...\r\n");
    OLED_Clear();
    OLED_ShowString(1, 1, "MQTT Config");
    OLED_ShowString(2, 1, "...");
    OLED_Update();

    Usart3_SendString_Show(MQTT_USER_CFG);
    Delay_ms(2000);
    if (WaitFor("OK", 5000))
    {
        printf("[OK] MQTT USERCFG OK\r\n");
    }
    else
    {
        printf("[ERR] MQTT USERCFG Failed!\r\n");
    }

    printf("[MQTT] MQTT CONN...\r\n");
    Usart3_SendString_Show(MQTT_CONN_CFG);
    Delay_ms(5000);
    if (WaitFor("OK", 5000))
    {
        printf("[OK] MQTT Connected to OneNET!\r\n");
        OLED_ShowString(2, 1, "MQTT OK!     ");
    }
    else
    {
        printf("[ERR] MQTT CONN Failed!\r\n");
        OLED_ShowString(2, 1, "MQTT FAIL!   ");
    }
    OLED_Update();
    Delay_ms(1000);

    MQTT_Subscribe();

    OLED_Clear();
    OLED_Update();

    printf("[MQTT] === System Init Done ===\r\n");
}

void ProcessMQTTMessage(char *line)
{
}
