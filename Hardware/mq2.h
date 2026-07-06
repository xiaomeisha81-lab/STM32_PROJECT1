#ifndef __MQ2_H
#define __MQ2_H

#include "stm32f10x.h"

// ���� DO ���� (�������)
#define MQ2_DO_PORT        GPIOB
#define MQ2_DO_PIN         GPIO_Pin_0

/* AO��PA3 -> ADC_Channel_3���� DHT11 �� PA1 ���룩 */
#define MQ2_ADC_CHANNEL    ADC_Channel_3

// ��������
void MQ2_Init(void);                    // ��ʼ�� ADC �� GPIO
uint16_t MQ2_Get_ADC_Value(void);       // ��ȡԭʼ ADC ֵ (0~4095)
float MQ2_Get_Voltage(void);            // �����ѹֵ (��λ V)
float MQ2_Get_Gas_Percentage(void);     // ��ȡ����Ũ�Ȱٷֱ� (0~100%������ӳ��)
uint8_t MQ2_Get_DO_State(void);         // ��ȡ DO ���ŵ�ƽ (0: ������ֵ, 1: δ����)

#endif /* __MQ2_H */