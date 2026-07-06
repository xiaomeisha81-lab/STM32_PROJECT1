#ifndef __BUZZER_H
#define __BUZZER_H

#include "stm32f10x.h"

#define BUZZER_PORT   GPIOB
#define BUZZER_PIN    GPIO_Pin_14

void Buzzer_Init(void);
void Buzzer_On(void);
void Buzzer_Off(void);
void Buzzer_Set(uint8_t on);

#endif