#include "MQ2.h"
#include "Delay.h"

/**
  * @brief  MQ-2 ��������ʼ�� (ADC + GPIO)
  * @param  ��
  * @retval ��
  */
void MQ2_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    ADC_InitTypeDef ADC_InitStructure;

    // 1. ʹ�����ʱ��
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_GPIOB | RCC_APB2Periph_ADC1, ENABLE);
    RCC_ADCCLKConfig(RCC_PCLK2_Div6);   // ADC ʱ�� = 72MHz/6 = 12MHz

    // 2. ���� DO ���� (PB0) Ϊ��������
    GPIO_InitStructure.GPIO_Pin = MQ2_DO_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(MQ2_DO_PORT, &GPIO_InitStructure);

    // 3. ���� AO ���� (PA3) Ϊģ������
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_3;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AIN;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    // 4. ���� ADC1
    ADC_DeInit(ADC1);
    ADC_InitStructure.ADC_Mode = ADC_Mode_Independent;
    ADC_InitStructure.ADC_ScanConvMode = DISABLE;
    ADC_InitStructure.ADC_ContinuousConvMode = DISABLE;  // ����ת��ģʽ
    ADC_InitStructure.ADC_ExternalTrigConv = ADC_ExternalTrigConv_None; // ��������
    ADC_InitStructure.ADC_DataAlign = ADC_DataAlign_Right;
    ADC_InitStructure.ADC_NbrOfChannel = 1;
    ADC_Init(ADC1, &ADC_InitStructure);

    // 5. ʹ�ܲ�У׼ ADC
    ADC_Cmd(ADC1, ENABLE);
    ADC_ResetCalibration(ADC1);
    while(ADC_GetResetCalibrationStatus(ADC1));
    ADC_StartCalibration(ADC1);
    while(ADC_GetCalibrationStatus(ADC1));
}

/**
  * @brief  ��ȡ MQ-2 AO ���ŵ�ԭʼ ADC ֵ (12λ)
  * @param  ��
  * @retval ADC ת����� (0 ~ 4095)
  */
uint16_t MQ2_Get_ADC_Value(void)
{
    // ���ù�����ͨ�� (ADC ͨ��1, ����ʱ�� 55.5 ����)
    ADC_RegularChannelConfig(ADC1, MQ2_ADC_CHANNEL, 1, ADC_SampleTime_55Cycles5);
    // ��������ת��
    ADC_SoftwareStartConvCmd(ADC1, ENABLE);
    // �ȴ�ת�����
    while(!ADC_GetFlagStatus(ADC1, ADC_FLAG_EOC));
    // ����ת��ֵ
    return ADC_GetConversionValue(ADC1);
}

/**
  * @brief  ���� ADC ֵ���� AO ���ŵ�ѹ (��λ: V)
  * @note   ���� ADC �ο���ѹΪ 3.3V
  * @retval ��ѹֵ (0 ~ 3.3V)
  */
float MQ2_Get_Voltage(void)
{
    uint16_t adc_val = MQ2_Get_ADC_Value();
    return (adc_val / 4095.0f) * 3.3f;
}

/**
  * @brief  ��ȡ����Ũ�Ȱٷֱ� (��������ӳ��)
  * @note   MQ-2 �ĵ�ѹ-Ũ�ȹ�ϵ�Ƿ����Եģ����������ʾ��
  *        ʵ��Ӧ����Ҫ���ݴ������ֲ�궨���ߡ�
  * @retval �ٷֱ� (0 ~ 100%)
  */
float MQ2_Get_Gas_Percentage(void)
{
    float voltage = MQ2_Get_Voltage();
    // ����ྻ�����е�ѹԼ 0.5V����Ũ������ʱ��ѹԼ 2.5V ����
    float percent = (voltage - 0.5f) / 2.0f * 100.0f;
    if(percent < 0) percent = 0;
    if(percent > 100) percent = 100;
    return percent;
}

/**
  * @brief  ��ȡ DO ����״̬ (�������)
  * @retval 0: ����Ũ�ȳ�����ֵ; 1: ������ֵ
  */
uint8_t MQ2_Get_DO_State(void)
{
    return GPIO_ReadInputDataBit(MQ2_DO_PORT, MQ2_DO_PIN);
}