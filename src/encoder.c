#include "encoder.h"
#include "stm32f4xx.h"
volatile int32_t enc_pos = 0; // накопленная позиция
volatile int16_t speed   = 0; // отсчётов за 50 мс
volatile int8_t  flag    = 0; // 1 = прошло 50 мс

static volatile int32_t  pos_at_window_start = 0; // enc_pos в начале текущего окна 50 мс
static volatile uint16_t last_value          = 0; // TIM4->CNT при прошлом вызове
static volatile uint32_t last_time_value     = 0; // время начала текущего окна 50 мс

void Tim4_Init(void)
{
    SET_BIT(RCC->APB1ENR, RCC_APB1ENR_TIM4EN); // тактирование TIM4
    // канал 1 — вход, пин PD12
    MODIFY_REG(TIM4->CCMR1, TIM_CCMR1_CC1S_Msk, TIM_CCMR1_CC1S_0);
    // канал 2 — вход, пин PD13
    MODIFY_REG(TIM4->CCMR1, TIM_CCMR1_CC2S_Msk, TIM_CCMR1_CC2S_0);
    // цифровой фильтр входа 1
    MODIFY_REG(TIM4->CCMR1, TIM_CCMR1_IC1F_Msk, TIM_CCMR1_IC1F_0 | TIM_CCMR1_IC1F_1 | TIM_CCMR1_IC1F_2);
    // такой же фильтр для входа 2
    MODIFY_REG(TIM4->CCMR1, TIM_CCMR1_IC2F_Msk, TIM_CCMR1_IC2F_0 | TIM_CCMR1_IC2F_1 | TIM_CCMR1_IC2F_2);
    // полярность без инверсии (после сброса и так 0)
    CLEAR_BIT(TIM4->CCER, TIM_CCER_CC1NP);
    CLEAR_BIT(TIM4->CCER, TIM_CCER_CC2NP);
    // SMS = 011: Encoder mode 3 — счёт по обоим фронтам и TI1, и TI2
    MODIFY_REG(TIM4->SMCR, TIM_SMCR_SMS_Msk, TIM_SMCR_SMS_0 | TIM_SMCR_SMS_1);
    TIM4->PSC = 0x00;   // без делителя: каждый фронт энкодера — один отсчёт
    TIM4->ARR = 0xFFFF; // полный 16-битный диапазон
    WRITE_REG(TIM4->CNT, 0x00); // начальное значение счётчика
    SET_BIT(TIM4->CR1, TIM_CR1_CEN); // запуск
}

void GPIO_Init(void)
{
    SET_BIT(RCC->AHB1ENR, RCC_AHB1ENR_GPIODEN | RCC_AHB1ENR_GPIOCEN);
    MODIFY_REG(GPIOD->MODER, GPIO_MODER_MODE12_Msk, GPIO_MODER_MODE12_1); // PD12 — альтернативная функция
    MODIFY_REG(GPIOD->MODER, GPIO_MODER_MODE13_Msk, GPIO_MODER_MODE13_1); // PD13 — альтернативная функция

    MODIFY_REG(GPIOD->PUPDR, GPIO_PUPDR_PUPD12_Msk, GPIO_PUPDR_PUPD12_0); // подтяжка к питанию (выходы энкодера — открытый коллектор)
    MODIFY_REG(GPIOD->PUPDR, GPIO_PUPDR_PUPD13_Msk, GPIO_PUPDR_PUPD13_0); // подтяжка к питанию
// AF2 = TIM3/TIM4/TIM5 -> PD12 = TIM4_CH1, PD13 = TIM4_CH2
    GPIOD->AFR[1] &= ~((0xFUL << 16) | (0xFUL << 20));
    
    GPIOD->AFR[1] |= (0x2UL << 16 | (0x2UL << 20));
}

void Init_timer_for_button(void)
{
    SET_BIT(RCC->APB2ENR, RCC_APB2ENR_SYSCFGEN); // SYSCFG нужен, чтобы выбрать порт для линии EXTI
    SET_BIT(RCC->AHB1ENR, RCC_AHB1ENR_GPIOCEN);  // тактирование порта C
    // выбираем порт C для линии 13
    MODIFY_REG(SYSCFG->EXTICR[3], SYSCFG_EXTICR4_EXTI13_Msk, SYSCFG_EXTICR4_EXTI13_PC);
    SET_BIT(EXTI->RTSR, EXTI_RTSR_TR13); // срабатывание по нарастающему фронту (нажатие)
    SET_BIT(EXTI->IMR, EXTI_IMR_MR13);   // разрешаем линию 13
    // Приоритет 3 ниже, чем у TIM7: таймер энкодера может прервать обработчик кнопки, но не наоборот.
    NVIC_SetPriority(EXTI15_10_IRQn, 3);
    EXTI->PR = EXTI_PR_PR13; // сброс возможного старого флага до разрешения
    NVIC_EnableIRQ(EXTI15_10_IRQn); // линии 10-15 делят один вектор прерывания
}

void encoder_update_1ms(uint32_t now_ms)
{
    uint16_t real_value = TIM4->CNT; // текущее значение счётчика энкодера

    // Изменение за 1 мс со знаком. 
    int16_t delta = (int16_t)(real_value - last_value);
    enc_pos += delta;
    last_value = real_value;

    // Окно 50 мс: скорость и сигнал
    if (now_ms - last_time_value >= SPEED_WINDOW_MS)
    {
        flag = 1; //  считать угол и отправлять кадр
        last_time_value = now_ms;
        speed = enc_pos - pos_at_window_start;
        pos_at_window_start = enc_pos;
    }
}

void encoder_reset(void)
{
    /* Аппаратный счётчик не трогаем: продолжаем считать изменения от текущего CNT */
    enc_pos = 0;
    pos_at_window_start = 0;
    last_value = TIM4->CNT;
}

// расчёт угла внутри оборота, в том числе и для pos < 0
float angle_calc(int32_t pos)
{
    float angle;

    int32_t ostatok = pos % ENC_CPR; // в Си остаток отрицательного числа отрицательный

    if (ostatok < 0)
    {
        ostatok += ENC_CPR;
    }

    angle = ostatok * 360.f / ENC_CPR;
    return angle;
}