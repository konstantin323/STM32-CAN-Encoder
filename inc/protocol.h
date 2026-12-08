
#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <stdint.h>

#define CAN_ID_ENCODER 0x123 // стандартный 11-битный ID 
#define LEN_FRAME      6     // длина данных в кадре (DLC): 4 байта позиции + 2 байта скорости

/* Полезные данные кадра. packed запрещает компилятору вставлять пустые байты:
 * без него структура заняла бы 8 байт (6 полезных + 2 выравнивания). */
typedef struct __attribute__((packed))
{
    int32_t pos;     // байты 0-3: накопленная позиция, отсчёты (2400 на оборот)
    int16_t speed;   // байты 4-5: отсчётов за окно 50 мс (1 отсчёт = 0,5 об/мин)
} data_t;

typedef union CAN_Packet
{
    data_t   data;
    uint32_t raw_words[2];
    uint8_t  raw_bytes[8];
} tx_packet_t;
 
#endif