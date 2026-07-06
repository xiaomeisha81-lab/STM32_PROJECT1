#ifndef __MQTT_H
#define __MQTT_H

#include "Usart3.h"
#include <string.h>
#include <stdio.h>
#include <stdint.h>

uint8_t WaitFor(const char *ack, uint32_t timeout_ms);

/* 拆分发布函数 - 每次发布少量参数，避免AT命令超过256字节 */
void MQTT_PublishTempHumi(int temp, int humi);
void MQTT_PublishMQ2(int mq2_adc);
void MQTT_PublishWeight(int weight);
void MQTT_PublishWaterPump(uint8_t water_status, uint8_t pump_on);
void MQTT_PublishBuzzer(uint8_t buzzer_state);
void MQTT_PublishServo(uint8_t servo_state);

/* 一键发布所有传感器数据（内部调用上面6个函数） */
void MQTT_PublishAllData(int temp, int humi, int mq2_adc, int weight,
                          uint8_t water_status, uint8_t pump_on, 
                          uint8_t buzzer_state, uint8_t servo_state);

/* 初始化函数 */
void MQTT_System_init(void);
void ProcessMQTTMessage(char *line);

/* 云端指令处理 */
void MQTT_Subscribe(void);
uint8_t MQTT_ParseCommand(char *json, uint8_t *buzzer_cmd, uint8_t *pump_cmd, uint8_t *servo_cmd);

#endif
