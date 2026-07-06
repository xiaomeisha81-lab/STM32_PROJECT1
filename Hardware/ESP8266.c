#include "ESP8266.h"
#include "Usart3.h"
#include "Delay.h"
#include "Serial.h"
#include <string.h>
#include <stdio.h>

#define ESP8266_RETRY_TIMES        3
#define ESP8266_DEFAULT_TIMEOUT_MS 5000

void ESP8266_Send(const char *cmd)
{
    Usart_SendString2(USART3, (char *)cmd);
}

uint8_t ESP8266_SendWait(const char *cmd, const char *ack, uint32_t timeout_ms)
{
    uint32_t elapsed = 0;

    memset(Usart3_buff, 0, sizeof(Usart3_buff));
    len3 = 0;
    Flag_Usart3_Idle = 0;

    Usart_SendString2(USART3, (char *)cmd);

    while (elapsed < timeout_ms)
    {
        if (Flag_Usart3_Idle == 1)
        {
            Flag_Usart3_Idle = 0;
            if (strstr(Usart3_buff, ack) != NULL)
            {
                return 1;
            }
            memset(Usart3_buff, 0, sizeof(Usart3_buff));
            len3 = 0;
        }
        Delay_ms(10);
        elapsed += 10;
    }
    return 0;
}

uint8_t ESP8266_WaitFor(const char *ack, uint32_t timeout_ms)
{
    uint32_t elapsed = 0;

    while (elapsed < timeout_ms)
    {
        if (Flag_Usart3_Idle == 1)
        {
            Flag_Usart3_Idle = 0;
            if (strstr(Usart3_buff, ack) != NULL)
            {
                return 1;
            }
            memset(Usart3_buff, 0, sizeof(Usart3_buff));
            len3 = 0;
        }
        Delay_ms(10);
        elapsed += 10;
    }
    return 0;
}

uint8_t ESP8266_DisableEcho(uint32_t timeout_ms)
{
    return ESP8266_SendWait("ATE0\r\n", "OK", timeout_ms);
}

uint8_t ESP8266_SendCmdOK(const char *cmd, uint32_t timeout_ms)
{
    return ESP8266_SendWait(cmd, "OK", timeout_ms);
}

/* ESP8266基础初始化 - 仅测试AT通信 */
uint8_t ESP8266_Init(void)
{
    uint8_t i;

    /* 注意: USART3由MQTT_System_init统一初始化，这里不再重复 */
    Delay_ms(500);

    ESP8266_DisableEcho(2000);
    Delay_ms(200);

    for (i = 0; i < ESP8266_RETRY_TIMES; i++)
    {
        if (ESP8266_SendCmdOK("AT\r\n", ESP8266_DEFAULT_TIMEOUT_MS))
        {
            printf("[ESP] Init OK\r\n");
            return 1;
        }
        Delay_ms(1000);
    }
    printf("[ESP] Init Failed!\r\n");
    return 0;
}

uint8_t ESP8266_ConnectWiFi(char *ssid, char *pwd)
{
    char cmd[128];

    if (!ESP8266_SendCmdOK("AT+CWMODE=1\r\n", 2000)) return 0;
    Delay_ms(200);

    sprintf(cmd, "AT+CWJAP=\"%s\",\"%s\"\r\n", ssid, pwd);
    if (!ESP8266_SendWait(cmd, "WIFI GOT IP", 20000)) return 0;

    printf("[ESP] WiFi Connected: %s\r\n", ssid);
    return 1;
}
