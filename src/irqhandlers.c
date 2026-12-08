#include "board.h"
#include "encoder.h"
#include "can.h"
#include "stm32f4xx.h"
void TIM7_IRQHandler(void)
{
    // Сброс флага UIF - иначе после выхода обработчик вызовется снова.
    TIM7->SR = ~TIM_SR_UIF;

    encoder_update_1ms(tim7_ticks); // накопление позиции энкодера и скорость
    tim7_ticks++;
}

void EXTI15_10_IRQHandler(void)
{
    // Сброс флага PR (rc_w1 сбрасывается записью 1)
    EXTI->PR = EXTI_PR_PR13;

    /* Кнопка действительно нажата (1 на PC13)? Отсекает часть ложных срабатываний. */
    if (READ_BIT(GPIOC->IDR, GPIO_IDR_ID13) != 0)
    {
        encoder_reset();
    }
}

void CAN1_RX0_IRQHandler(void)
{
    can_rx_fifo0_handler(tim7_ticks);
}