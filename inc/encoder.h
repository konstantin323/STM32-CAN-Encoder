
#ifndef ENCODER_H
#define ENCODER_H

#include "stm32f4xx.h"

#define ENC_PPR         600             // импульсов на оборот 
#define ENC_CPR         (ENC_PPR * 4)   // отсчётов на оборот в режиме x4
#define SPEED_WINDOW_MS 50              // окно расчёта скорости, мс

/* Пишутся в прерываниях, читаются в telemetry.c */
extern volatile int32_t enc_pos; // накопленная позиция, отсчёты
extern volatile int16_t speed;   // отсчётов за окно 50 мс
extern volatile int8_t  flag;    // 1 = прошло 50 мс, пора обработать данные

/* Инициализация */
void GPIO_Init(void);              // PD12/PD13: AF2 (TIM4_CH1/CH2), подтяжка к питанию
void Tim4_Init(void);              // TIM4 в режиме энкодера 
void Init_timer_for_button(void);  // PC13 -> EXTI13, по нарастающему фронту

/* Вызывается из TIM7_IRQHandler каждую 1 мс: накопление позиции и скорость. */
void encoder_update_1ms(uint32_t now_ms);

/* Вызывается из обработчика кнопки: новая точка отсчёта. */
void encoder_reset(void);

/* Позиция в отсчётах -> угол внутри оборота 0...360 градусов. */
float angle_calc(int32_t pos);

#endif