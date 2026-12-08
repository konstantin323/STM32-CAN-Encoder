#include "board.h"
#include "can.h"
#include "encoder.h"
#include "telemetry.h"
#include "stm32f4xx.h"
int main(void)
{
    Init_RED_Blue_LED(); // светодиоды первыми: ими сообщаем об ошибках следующих шагов

    uint8_t can_sost = CAN_Init();
    /* Ненулевой код: CAN не поднялся (1 — не вошёл в инициализацию, 2 — не вышел из неё) */
    if (can_sost != 0)
    {
        board_fatal_error(); // красный LD3 и остановка
    }
    Filtr_can_settings();
    Tim7_Init(); // системное время нужно обеим ролям

#ifdef BOARD_ROLE_TX
#warning "Transmit role"
    /* Только передатчику: пины энкодера, TIM4 в режиме энкодера, кнопка обнуления */
    GPIO_Init();
    Tim4_Init();
    Init_timer_for_button();
#endif

    while (1)
    {
#ifdef BOARD_ROLE_TX
        telemetry_tx_task();
#endif
#ifdef BOARD_ROLE_RX
#warning "Recieve role"
        telemetry_rx_task();
#endif
    }
}