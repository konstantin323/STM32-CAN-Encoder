#include "telemetry.h"
#include "protocol.h"
#include "board.h"
#include "can.h"
#include "encoder.h"

volatile float   enc_angle;       // угол 0...360
volatile uint8_t send_result = 0; // результат последней отправки: 0 ок, 1 аргументы, 2 ящики заняты

tx_packet_t tx_data; // TX: кадр для отправки
tx_packet_t rx_data; // RX: принятый кадр

void telemetry_tx_task(void)
{
    /* Раз в 50 мс (flag ставит encoder_update_1ms) -> 20 кадров в секунду */
    if (flag == 1)
    {
        flag = 0;
        enc_angle = angle_calc(enc_pos);
        /* Кладём данные в union через поля структуры... */
        tx_data.data.pos = enc_pos;
        tx_data.data.speed = speed;
        /* ...и отправляем те же байты как два 32-битных слова (TDLR, TDHR). */
        send_result = Can_Send_Data(CAN_ID_ENCODER, LEN_FRAME, tx_data.raw_words[0], tx_data.raw_words[1]);
    }
}

void telemetry_rx_task(void)
{
    /* Копия последнего кадра (внутри — критическая секция) */
    can_get_last_data(&rx_data.raw_words[0], &rx_data.raw_words[1]);

    enc_angle = angle_calc(rx_data.data.pos);

    /* Кадров нет дольше TIME_OUT мс -> синий LD2 горит, иначе гаснет */
    board_led_blue((tim7_ticks - can_last_rx_time()) > TIME_OUT);
}