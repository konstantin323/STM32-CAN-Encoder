/*
 * telemetry.h — логика приложения: передатчик отправляет данные энкодера,
 * приёмник принимает их, считает угол и следит за связью.
 * Роль платы задаёт Makefile: make ROLE=TX или make ROLE=RX.
 */
#ifndef TELEMETRY_H
#define TELEMETRY_H

#if !defined(BOARD_ROLE_TX) && !defined(BOARD_ROLE_RX)
#error "Board role not set: define BOARD_ROLE_TX or BOARD_ROLE_RX (make ROLE=TX / ROLE=RX)"
#endif
#if defined(BOARD_ROLE_TX) && defined(BOARD_ROLE_RX)
#error "Both board roles defined: choose only one"
#endif

#define TIME_OUT 200 // мс без кадров, после которых приёмник считает связь потерянной (синий LD2)

/* Передатчик: раз в 50 мс отправить позицию и скорость. Вызывать в главном цикле. */
void telemetry_tx_task(void);

/* Приёмник: забрать последний кадр, посчитать угол, обновить индикацию связи. Вызывать в главном цикле. */
void telemetry_rx_task(void);

#endif