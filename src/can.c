#include "can.h"
#include <stdint.h>
#include "stm32f4xx.h"

static volatile uint16_t rx_message_counter = 0; // сколько кадров принято с запуска (для проверки частоты)
static volatile uint32_t id_rx_message      = 0; // стандартный ID последнего кадра
static volatile uint16_t len_rx_message     = 0; // длина данных последнего кадра (DLC)
static volatile uint32_t low_rx_data        = 0; // байты данных 0-3 (RDLR)
static volatile uint32_t high_rx_data       = 0; // байты данных 4-7 (RDHR)
static volatile uint32_t last_recent_time   = 0; // время приёма последнего кадра (тайм-аут связи)

// Фильтр приёма CAN1: банк 0, пропускать всё, в FIFO 0
void Filtr_can_settings(void)
{
    SET_BIT(RCC->APB1ENR, RCC_APB1ENR_CAN1EN); // Тактирование CAN1

    // FINIT = 1: вход в режим настройки фильтров 
    SET_BIT(CAN1->FMR, CAN_FMR_FINIT);

    // FACT0 = 0: банк 0 выключен на время настройки 
    CLEAR_BIT(CAN1->FA1R, CAN_FA1R_FACT0);

    // FBM0 = 0: режим маски 
    CLEAR_BIT(CAN1->FM1R, CAN_FM1R_FBM0);

    // FSC0 = 1: 32-битный масштаб (0 — два 16-битных фильтра)
    SET_BIT(CAN1->FS1R, CAN_FS1R_FSC0);

    // FFA0 = 0: прошедшие кадры кладутся в FIFO 0 (1 в FIFO 1)
    CLEAR_BIT(CAN1->FFA1R, CAN_FFA1R_FFA0);

    // FR1 — образец, FR2 — маска. Маска 0 -> пропускать всё
    CAN1->sFilterRegister[0].FR1 = 0x00000000;
    CAN1->sFilterRegister[0].FR2 = 0x00000000;

    // FACT0 = 1: банк 0 включён
    SET_BIT(CAN1->FA1R, CAN_FA1R_FACT0);

    // FINIT = 0: выход из режима настройки. Если забыть — приёма не будет, без ошибок
    CLEAR_BIT(CAN1->FMR, CAN_FMR_FINIT);
}


  // возвращает: 0 — успех; 1 — не вошёл в режим инициализации; 2 — не вышел из него.
uint8_t CAN_Init(void)
{
    SET_BIT(RCC->AHB1ENR, RCC_AHB1ENR_GPIODEN); 
    SET_BIT(RCC->APB1ENR, RCC_APB1ENR_CAN1EN);  
    MODIFY_REG(GPIOD->PUPDR, GPIO_PUPDR_PUPD0_Msk, GPIO_PUPDR_PUPD0_0); // подтяжка RX к епитанию для выхода из режима иннициализации
    MODIFY_REG(GPIOD->MODER, GPIO_MODER_MODE0_Msk, GPIO_MODER_MODE0_1); // MODER = 10: PD0 — альтернативная функция
    MODIFY_REG(GPIOD->MODER, GPIO_MODER_MODE1_Msk, GPIO_MODER_MODE1_1); // MODER = 10: PD1 — альтернативная функция
    GPIOD->AFR[0] &= ~((0xFUL << 0) | (0xFUL << 4)); // обнулить поля PD0 и PD1
    GPIOD->AFR[0] |= ((9UL << 0)| (9UL << 4));       // AF9 = CAN1 для PD0 и PD1
    // Вставай Ержан (CAN1) 
    CLEAR_BIT(CAN1->MCR, CAN_MCR_SLEEP);
    // INRQ = 1: запрос входа в режим инициализации. Только в нём можно записывать BTR
    //Контроллер подтверждает вход битом INAK = 1 в MSR
    SET_BIT(CAN1->MCR, CAN_MCR_INRQ);
    uint32_t counter1 = 0;
    while((READ_BIT(CAN1->MSR, CAN_MSR_INAK) == RESET) && counter1 <= 100000)
    {
        counter1++;
    }
         if(READ_BIT(CAN1->MSR, CAN_MSR_INAK) == RESET)
        {
            return 1;
        }

    // LBKM = 1: loopback, передаваемые кадры заворачиваются на свой приёмник,
    // LBKM = 0: нормальная работа на шине. Выбор — макросом
    #ifdef CAN_LOOPBACK
    SET_BIT(CAN1->BTR,CAN_BTR_LBKM);
    #else
    CLEAR_BIT(CAN1->BTR,CAN_BTR_LBKM);
    #endif
    // Сбрасываем, иначе пауза отладки на одной плате ломает шину
    CLEAR_BIT(CAN1->MCR, CAN_MCR_DBF);
    // ABOM = 1: после bus-off (TEC > 255) контроллер сам вернётся на шину.
    SET_BIT(CAN1->MCR, CAN_MCR_ABOM);
    //SILM = 0: silent-режим выключен. 
    CLEAR_BIT(CAN1->BTR,CAN_BTR_SILM);

    // Тайминги на 500 кбит/с 
    // SJW: в регистр 0 -> SJW = 1 квант (на сколько можно подстроиться при рассинхроне) 
    CLEAR_BIT(CAN1->BTR, CAN_BTR_SJW);
    // TS1: в регистр 4 (0b100) -> BS1 = 5 квантов 
    MODIFY_REG(CAN1->BTR, CAN_BTR_TS1_Msk, CAN_BTR_TS1_2);
    // TS2: в регистр 1 -> BS2 = 2 кванта 
    MODIFY_REG(CAN1->BTR, CAN_BTR_TS2_Msk, CAN_BTR_TS2_0);
    // BRP: в регистр 3 (2 | 1) -> делитель 4: 16 МГц / 4 = 4 МГц, квант 250 нс 
    MODIFY_REG(CAN1->BTR, CAN_BTR_BRP_Msk, 2 << CAN_BTR_BRP_Pos |  1 << CAN_BTR_BRP_Pos);
    // FMPIE0 = 1: прерывание, пока в FIFO 0 есть хотя бы один кадр (FMP0 != 0).
    SET_BIT(CAN1->IER, CAN_IER_FMPIE0);
    /* Приоритет 2, как у TIM7: эти два прерывания не прерывают друг друга */
    NVIC_SetPriority(CAN1_RX0_IRQn, 2);
    NVIC_EnableIRQ(CAN1_RX0_IRQn); // разрешаем прерывание приёма в NVIC

    // INRQ = 0: запрос выхода из инициализации. Контроллер выйдет, когда увидит свободную шину, и подтвердит это сбросом INAK. 
    CLEAR_BIT(CAN1->MCR, CAN_MCR_INRQ);
    uint32_t counter2 = 0;
    /* Ждём СБРОСА INAK, с таймаутом */
    while((READ_BIT(CAN1->MSR, CAN_MSR_INAK) != RESET) && counter2 <= 100000)
    {
        counter2++;
    }
        if(READ_BIT(CAN1->MSR, CAN_MSR_INAK) != RESET)
        {
            return 2;
        }

    return 0;

}


uint8_t Can_Send_Data(uint32_t id, uint16_t len, uint32_t low, uint32_t high)
{
    // Проверка аргументов
    if ( id > 0x7FF || len > 8) { return 1; }
    // 0xFF - свободного ящика нет: такого номера ящика не бывает (только 0, 1, 2) 
    uint8_t free_mail_box = 0xFF;
    // ищем пустой ящик
    if(READ_BIT(CAN1->TSR, CAN_TSR_TME0) != RESET) { free_mail_box = 0;}
    if(READ_BIT(CAN1->TSR, CAN_TSR_TME1) != RESET) { free_mail_box = 1;}
    if(READ_BIT(CAN1->TSR, CAN_TSR_TME2) != RESET) { free_mail_box = 2;}
    if(free_mail_box == 0xFF){return 2;} 

    // ID в биты 31:21 (поле STID)
    CAN1->sTxMailBox[free_mail_box].TIR  =  id << CAN_TI0R_STID_Pos;
    // TDTR: поле DLC (биты 3:0) — длина данных в байтах 
    CAN1->sTxMailBox[free_mail_box].TDTR  = len;
    // Данные: TDLR — байты 0-3, TDHR — байты 4-7 (байт 0 в младших 8 битах TDLR) 
    CAN1->sTxMailBox[free_mail_box].TDLR = low;
    CAN1->sTxMailBox[free_mail_box].TDHR = high;
    // TXRQ = 1: запрос передачи. 
    SET_BIT(CAN1->sTxMailBox[free_mail_box].TIR, CAN_TI0R_TXRQ);
    
    return 0;

}

void can_rx_fifo0_handler(uint32_t now_ms)
{
    // FMP0 (биты 1:0 RF0R) — сколько кадров сейчас в FIFO 0 (0...3)
    while (READ_BIT(CAN1->RF0R, CAN_RF0R_FMP0) != 0)
    {
        // RIR: стандартный ID в битах 31:21 -> вырезать маской и сдвинуть
        id_rx_message = (CAN1->sFIFOMailBox[0].RIR & CAN_RI0R_STID) >> CAN_RI0R_STID_Pos;
        // RDTR: длина данных DLC в битах 3:0
        len_rx_message = (CAN1->sFIFOMailBox[0].RDTR & CAN_RDT0R_DLC);
        low_rx_data = CAN1->sFIFOMailBox[0].RDLR;  // байты 0-3
        high_rx_data = CAN1->sFIFOMailBox[0].RDHR; // байты 4-7
        // RFOM0 = 1: освободить ячейку, на её место встанет следующий кадр (присваивание: рядом флаги rc_w1)
        CAN1->RF0R = CAN_RF0R_RFOM0;
        rx_message_counter++;          // растёт на 20 в секунду
        last_recent_time = now_ms;     // время приёма
    }
}

void can_get_last_data(uint32_t *low, uint32_t *high)
{
    /* Критическая секция: кадр лежит в двух словах, и прерывание приёма между
     * двумя чтениями смешало бы половины двух разных кадров. Запрещаем только
     * прерывание приёма CAN; пришедший в этот момент кадр ждёт в FIFO. */
    NVIC_DisableIRQ(CAN1_RX0_IRQn);
    *low = low_rx_data;
    *high = high_rx_data;
    NVIC_EnableIRQ(CAN1_RX0_IRQn);
}

uint32_t can_last_rx_time(void)
{
    return last_recent_time; 
}