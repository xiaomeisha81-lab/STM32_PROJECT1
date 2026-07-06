#include "stm32f10x.h"                  // Device header
#include "Delay.h"
#include "OLED.h"
#include "LED.h"
#include "Key.h"
#include "string.h"
#include "Serial.h"
#include "Usart3.h"
#include "dht11.h"
#include <stdio.h>
#include <stdlib.h>

// WiFi配置
#define WIFI_SSID "ESP8266"              // 热点名称（改为更明显的名称）
#define WIFI_PASSWORD "12345678"         // 密码至少8位
#define SERVER_PORT "8080"                // TCP服务器端口号

// 全局变量
u8 temp = 0;
u8 humi = 0;
u8 Tmax = 30;
char str_buf[200];
char send_buf[100];
uint8_t client_connected = 0;
uint8_t connect_step = 0;

// 函数声明
void ESP8266_Reset(void);
void ESP8266_SetAPMode(void);
void ESP8266_SetAPConfig(void);
void ESP8266_SetMultipleConnect(void);
void ESP8266_CreateServer(void);
void ESP8266_SendData(char* data, uint8_t client_id);
void ESP8266_CheckResponse(void);

// ESP8266复位
void ESP8266_Reset(void)
{
    sprintf(str_buf, "AT+RST\r\n");
    Usart_SendString2(USART3, str_buf);
    Delay_ms(3000);
    printf("ESP8266 Resetting...\r\n");
}

// 设置AP模式（热点模式）
void ESP8266_SetAPMode(void)
{
    sprintf(str_buf, "AT+CWMODE=2\r\n");  // 2=AP模式
    Usart_SendString2(USART3, str_buf);
    Delay_ms(1500);
    printf("Set AP Mode\r\n");
}

// 配置AP热点参数
void ESP8266_SetAPConfig(void)
{
    // 设置AP热点名称和密码
    sprintf(str_buf, "AT+CWSAP=\"%s\",\"%s\",1,4\r\n", WIFI_SSID, WIFI_PASSWORD);
    Usart_SendString2(USART3, str_buf);
    Delay_ms(2000);
    printf("AP Config: SSID=%s, PWD=%s\r\n", WIFI_SSID, WIFI_PASSWORD);
}

// 设置多连接模式
void ESP8266_SetMultipleConnect(void)
{
    sprintf(str_buf, "AT+CIPMUX=1\r\n");
    Usart_SendString2(USART3, str_buf);
    Delay_ms(500);
    printf("Set Multiple Connection Mode\r\n");
}

// 创建TCP服务器
void ESP8266_CreateServer(void)
{
    // 先关闭可能存在的服务器
    sprintf(str_buf, "AT+CIPSERVER=0\r\n");
    Usart_SendString2(USART3, str_buf);
    Delay_ms(500);
    
    // 创建新服务器
    sprintf(str_buf, "AT+CIPSERVER=1,%s\r\n", SERVER_PORT);
    Usart_SendString2(USART3, str_buf);
    Delay_ms(2000);
    printf("TCP Server Created on Port: %s\r\n", SERVER_PORT);
}

// 发送数据到指定客户端
void ESP8266_SendData(char* data, uint8_t client_id)
{
    uint16_t len = strlen(data);
    
    sprintf(str_buf, "AT+CIPSEND=%d,%d\r\n", client_id, len);
    Usart_SendString2(USART3, str_buf);
    Delay_ms(200);  // 增加等待时间
    
    Usart_SendString2(USART3, data);
    Delay_ms(100);
    
    printf("Send: %s", data);
}

// 检查ESP8266响应
void ESP8266_CheckResponse(void)
{
    if(Flag_Usart3_Idle == 1)
    {
        Flag_Usart3_Idle = 0;
        
        if(strlen(Usart3_buff) > 0)
        {
            printf("ESP8266 Response: %s\r\n", Usart3_buff);
            
            // 检查客户端连接
            if(strstr(Usart3_buff, "CONNECT") != NULL)
            {
                client_connected = 1;
                OLED_ShowString(4, 8, "Client OK ");
                printf("=== Client Connected! ===\r\n");
            }
            
            // 检查客户端断开
            if(strstr(Usart3_buff, "CLOSED") != NULL)
            {
                client_connected = 0;
                OLED_ShowString(4, 8, "Wait     ");
                printf("=== Client Disconnected ===\r\n");
            }
            
            // 显示收到的数据（用于调试）
            if(strstr(Usart3_buff, "+IPD") != NULL)
            {
                printf("Received Data: %s\r\n", Usart3_buff);
            }
        }
        
        memset(Usart3_buff, 0, sizeof(Usart3_buff));
    }
}

int main(void)
{
    /* 模块初始化 */
    LED_Init();
    OLED_Init();
    Serial_Init(115200);     // 调试串口
    Usart3_Init(115200);     // ESP8266通信串口
    
    printf("\r\n=== System Start ===\r\n");
    
    // OLED显示
    OLED_Clear();
    OLED_ShowString(1, 1, "ESP8266 Server");
    
    // 初始化DHT11
    OLED_ShowString(2, 1, "DHT11:Init...");
    while(DHT11_Init())
    {
        Delay_ms(500);
        printf("DHT11 Failed, Retry...\r\n");
    }
    printf("DHT11 OK!\r\n");
    OLED_ShowString(2, 1, "DHT11:OK    ");
    Delay_ms(1000);
    
    // ========== ESP8266配置流程 ==========
    OLED_Clear();
    OLED_ShowString(1, 1, "Config ESP8266");
    
    // 1. 复位ESP8266
    OLED_ShowString(2, 1, "1.Reset...");
    ESP8266_Reset();
    Delay_ms(2000);
    
    // 2. 设置AP模式
    OLED_ShowString(2, 1, "2.Set AP...");
    ESP8266_SetAPMode();
    Delay_ms(1000);
    
    // 3. 配置AP热点
    OLED_ShowString(2, 1, "3.Set AP cfg");
    ESP8266_SetAPConfig();
    Delay_ms(1000);
    
    // 4. 查询IP地址
    OLED_ShowString(2, 1, "4.Get IP...");
    Usart_SendString2(USART3, "AT+CIFSR\r\n");
    Delay_ms(1000);
    
    // 5. 设置多连接
    OLED_ShowString(2, 1, "5.Set MUX...");
    ESP8266_SetMultipleConnect();
    Delay_ms(500);
    
    // 6. 创建服务器
    OLED_ShowString(2, 1, "6.Create Svr");
    ESP8266_CreateServer();
    Delay_ms(1000);
    
    // 显示完成信息
    OLED_Clear();
    OLED_ShowString(1, 1, "ESP8266 Ready!");
    OLED_ShowString(2, 1, "SSID:ESP8266");
    OLED_ShowString(3, 1, "PWD:12345678");
    OLED_ShowString(4, 1, "Port:8080   ");
    
    printf("\r\n=== ESP8266 AP Mode ===\r\n");
    printf("SSID: %s\r\n", WIFI_SSID);
    printf("Password: %s\r\n", WIFI_PASSWORD);
    printf("Port: %s\r\n", SERVER_PORT);
    printf("Waiting for client...\r\n");
    
    // 温湿度显示界面
    OLED_Clear();
    OLED_ShowString(1, 1, "Temp:   C");
    OLED_ShowString(2, 1, "Humi:   %");
    OLED_ShowString(3, 1, "Client:None");
    OLED_ShowString(4, 1, "Port:8080");
    
    while (1)
    {
        // 检查ESP8266响应
        ESP8266_CheckResponse();
        
        // 读取温湿度
        if(DHT11_Read_Data(&temp, &humi) == 0)
        {
            // 更新OLED
            OLED_ShowNum(1, 6, temp, 3);
            OLED_ShowNum(2, 6, humi, 3);
            
            // 显示客户端状态
            if(client_connected)
            {
                OLED_ShowString(3, 8, "Connected");
            }
            else
            {
                OLED_ShowString(3, 8, "None    ");
            }
            
            // 如果有客户端连接，发送温湿度数据
            if(client_connected)
            {
                sprintf(send_buf, "Temp:%dC,Humi:%d%%\r\n", temp, humi);
                ESP8266_SendData(send_buf, 0);
                printf("Send TH Data: %dC, %d%%\r\n", temp, humi);
            }
        }
        else
        {
            printf("DHT11 Read Error!\r\n");
        }
        
        // 温度报警
        if(temp > Tmax)
        {
            LED1_ON();
            if(client_connected)
                ESP8266_SendData("Warning: High Temp!\r\n", 0);
        }
        else
        {
            LED1_OFF();
        }
        
        Delay_ms(3000);  // 3秒发送一次
    }
}