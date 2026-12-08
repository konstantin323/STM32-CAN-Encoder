
#ifndef BOARD_H
#define BOARD_H

#include "stm32f4xx.h"

/* Миллисекунды с момента запуска TIM7. Увеличивается в TIM7_IRQHandler. */
extern volatile uint32_t tim7_ticks;

/* LD3 красный (PB14) и LD2 синий (PB7) как выходы push-pull. */
void Init_RED_Blue_LED(void);

/* TIM7: прерывание каждую 1 мс. */
void Tim7_Init(void);

/* Фатальная ошибка: зажечь красный LD3 и остановиться навсегда. */
void board_fatal_error(void);

/* Синий LD2: 1 — зажечь, 0 — погасить. */
void board_led_blue(uint8_t on);

#endif