
#ifndef CAN_H
#define CAN_H

#include "stm32f4xx.h"

// #define CAN_LOOPBACK

/* Возвращает: 0 — успех; 1 — не вошёл в режим инициализации; 2 — не вышел из режима инициализации */
uint8_t CAN_Init(void);

/* Фильтр банк 0: пропускать все кадры в FIFO 0. */
void Filtr_can_settings(void);

/* Положить кадр в свободный передающий ящик CAN1 и запустить передачу.
 * Возвращает: 0 — кадр поставлен в очередь; 1 — неверные аргументы; 2 — все три ящика заняты */
uint8_t Can_Send_Data(uint32_t id, uint16_t len, uint32_t low, uint32_t high);

/* забрать все кадры из FIFO 0. */
void can_rx_fifo0_handler(uint32_t now_ms);

/* Скопировать данные последнего принятого кадра (под защитой от прерывания приёма). */
void can_get_last_data(uint32_t *low, uint32_t *high);

/* Время (в мс системного таймера) приёма последнего кадра. */
uint32_t can_last_rx_time(void);

#endif