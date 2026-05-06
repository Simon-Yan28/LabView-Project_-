/*
 * sw420.h
 *
 *  Created on: Apr 21, 2026
 *      Author: 44743
 */

#ifndef INC_SW420_H_
#define INC_SW420_H_

#include "main.h"

#define VIBE_PORT   GPIOA
#define VIBE_PIN    GPIO_PIN_12

void SW420_Init(void);
uint8_t SW420_IsVibrating(void);  // 返回1表示有震动

#endif /* INC_SW420_H_ */
