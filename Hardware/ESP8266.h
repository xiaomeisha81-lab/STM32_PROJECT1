#ifndef __ESP8266_H
#define __ESP8266_H

#include <stdint.h>

/* 基础函数 */
void ESP8266_Send(const char *cmd);
uint8_t ESP8266_SendWait(const char *cmd, const char *ack, uint32_t timeout_ms);
uint8_t ESP8266_WaitFor(const char *ack, uint32_t timeout_ms);

/* 便捷函数 */
uint8_t ESP8266_DisableEcho(uint32_t timeout_ms);
uint8_t ESP8266_SendCmdOK(const char *cmd, uint32_t timeout_ms);
uint8_t ESP8266_Init(void);

/* WiFi功能 */
uint8_t ESP8266_ConnectWiFi(char *ssid, char *pwd);

#endif