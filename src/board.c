#include "board.h"
#include "stm32f4xx.h"
volatile uint32_t tim7_ticks = 0; // миллисекунды с запуска TIM7 

// TIM7 — системное время, прерывание каждую 1 мс. Расчёт: f = 16 МГц / ((PSC+1) * (ARR+1)) = 16 МГц / (16 * 1000) = 1 кГц
void Tim7_Init(void)
{
    SET_BIT(RCC->APB1ENR, RCC_APB1ENR_TIM7EN); // тактирование TIM7
    TIM7->PSC = 0x0F;   // PSC+1 = 16: 16 МГц / 16 = 1 МГц, один шаг счёта = 1 мкс
    TIM7->ARR = 0x03E7; // ARR+1 = 1000: переполнение каждые 1000 мкс = 1 мс

    /* UG = 1 вызывает событие обновления: PSC вступает в силу сразу. */
    TIM7->EGR = TIM_EGR_UG;
    // UG заодно ставит флаг UIF. Сбрасываем его, иначе сразу после разрешения придёт ложное прерывание.
    TIM7->SR = ~TIM_SR_UIF;
    /* UIE = 1: таймер выдаёт запрос прерывания при каждом переполнении */
    SET_BIT(TIM7->DIER, TIM_DIER_UIE);
    NVIC_SetPriority(TIM7_IRQn, 2); // приоритет 2
    NVIC_EnableIRQ(TIM7_IRQn);      // разрешаем это прерывание в NVIC
    SET_BIT(TIM7->CR1, TIM_CR1_CEN); // запуск счёта
}

void Init_RED_Blue_LED(void)
{
    SET_BIT(RCC->AHB1ENR, RCC_AHB1ENR_GPIOBEN); // тактирование порта B
    MODIFY_REG(GPIOB->MODER, GPIO_MODER_MODER14_Msk, GPIO_MODER_MODE14_0); // MODER = 01: PB14 — выход
    CLEAR_BIT(GPIOB->OTYPER, GPIO_OTYPER_OT14);                            // push-pull

    MODIFY_REG(GPIOB->MODER, GPIO_MODER_MODER7_Msk, GPIO_MODER_MODE7_0);   // MODER = 01: PB7 — выход
    CLEAR_BIT(GPIOB->OTYPER, GPIO_OTYPER_OT7);                             // push-pull
}

void board_fatal_error(void)
{
    GPIOB->BSRR = GPIO_BSRR_BS14; // красный LD3
    while (1)
    {
    }
}

void board_led_blue(uint8_t on)
{
    
    if (on)
    {
        GPIOB->BSRR = GPIO_BSRR_BS7;
    }
    else
    {
        GPIOB->BSRR = GPIO_BSRR_BR7;
    }
}