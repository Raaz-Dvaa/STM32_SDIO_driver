#include "stm32f4xx.h"
#include "SDIO.h"
#include "UART.h"

uint16_t SD_RCA;
uint8_t  SD_IsSDHC;
volatile int dma_tx_done = 0;  // флаг завершения передачи DMA

void DMA2_Stream6_IRQHandler(void)
{
    if (DMA2->HISR & DMA_HISR_TCIF6) {
        dma_tx_done = 1;                  // флаг окончания DMA
        DMA2->HIFCR = DMA_HIFCR_CTCIF6;   // очистка флага TC
        DMA2_Stream6->CR &= ~DMA_SxCR_EN; // отключаем поток
    }
}

void DMA2_Stream6_Init_TX(uint8_t *buf)
{
    RCC->AHB1ENR |= RCC_AHB1ENR_DMA2EN;

    DMA2_Stream6->CR &= ~DMA_SxCR_EN;
    while (DMA2_Stream6->CR & DMA_SxCR_EN);

    DMA2->HIFCR = 0xFFFFFFFF;

    DMA2_Stream6->PAR  = (uint32_t)&SDIO->FIFO;  // адрес FIFO
    DMA2_Stream6->M0AR = (uint32_t)buf;         // адрес буфера
    DMA2_Stream6->NDTR = 512 / 4;               // 512 байт = 128 слов

    DMA2_Stream6->CR =
          (4 << 25)        // Channel 4
        | DMA_SxCR_MINC    // увеличиваем адрес памяти
        | DMA_SxCR_DIR_0   // memory -> peripheral
        | DMA_SxCR_PFCTRL  // SDIO управляет потоком
        | DMA_SxCR_PSIZE_1 // 32-bit
        | DMA_SxCR_MSIZE_1
        | DMA_SxCR_TCIE;   // прерывание при окончании

    NVIC_EnableIRQ(DMA2_Stream6_IRQn);
}

void SDIO_init(){
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOCEN | RCC_AHB1ENR_GPIODEN;
    //pc8
    GPIOC->MODER &= ~GPIO_MODER_MODER8;
    GPIOC->MODER |= GPIO_MODER_MODER8_1; // alt func mode
    GPIOC->OSPEEDR |= GPIO_OSPEEDER_OSPEEDR8; // very high speed
    GPIOC->PUPDR &= ~GPIO_PUPDR_PUPDR8;
    GPIOC->PUPDR |= GPIO_PUPDR_PUPDR8_0; // pull-up mode
    //pc9
    GPIOC->MODER &= ~GPIO_MODER_MODER9;
    GPIOC->MODER |=  GPIO_MODER_MODER9_1;
    GPIOC->OSPEEDR |= GPIO_OSPEEDER_OSPEEDR9;
    GPIOC->PUPDR &= ~GPIO_PUPDR_PUPDR9;
    GPIOC->PUPDR |=  GPIO_PUPDR_PUPDR9_0;
    //pc10
    GPIOC->MODER &= ~GPIO_MODER_MODER10;
    GPIOC->MODER |=  GPIO_MODER_MODER10_1;
    GPIOC->OSPEEDR |= GPIO_OSPEEDER_OSPEEDR10;
    GPIOC->PUPDR &= ~GPIO_PUPDR_PUPDR10;
    GPIOC->PUPDR |=  GPIO_PUPDR_PUPDR10_0;
    //pc11
    GPIOC->MODER &= ~GPIO_MODER_MODER11;
    GPIOC->MODER |=  GPIO_MODER_MODER11_1;
    GPIOC->OSPEEDR |= GPIO_OSPEEDER_OSPEEDR11;
    GPIOC->PUPDR &= ~GPIO_PUPDR_PUPDR11;
    GPIOC->PUPDR |=  GPIO_PUPDR_PUPDR11_0;
    //pc12
    GPIOC->MODER &= ~GPIO_MODER_MODER12;
    GPIOC->MODER |=  GPIO_MODER_MODER12_1;
    GPIOC->OSPEEDR |= GPIO_OSPEEDER_OSPEEDR12;
    GPIOC->PUPDR &= ~GPIO_PUPDR_PUPDR12;
    //pd2
    GPIOD->MODER &= ~GPIO_MODER_MODER2;
    GPIOD->MODER |=  GPIO_MODER_MODER2_1;
    GPIOD->OSPEEDR |= GPIO_OSPEEDER_OSPEEDR2;
    GPIOD->PUPDR &= ~GPIO_PUPDR_PUPDR2;
    GPIOD->PUPDR |=  GPIO_PUPDR_PUPDR2_0;

    GPIOC->AFR[1] &= ~(0xFFFFF);
    GPIOC->AFR[1] |=  (12 << 0)  | (12 << 4) | (12 << 8)  | (12 << 12) | (12 << 16);

    GPIOD->AFR[0] &= ~(0xF << (2 * 4));
    GPIOD->AFR[0] |=  (12 << (2 * 4));

    RCC->APB2ENR |= RCC_APB2ENR_SDIOEN;
    SDIO->POWER = SDIO_POWER_PWRCTRL_1 | SDIO_POWER_PWRCTRL_0;
    SDIO->ICR = 0xFFFFFFFF;
    SDIO->CLKCR = (148 << 0) | SDIO_CLKCR_CLKEN | SDIO_CLKCR_PWRSAV | 0;
}

void SDIO_PrintSTA(void)
{
    uint32_t sta = SDIO->STA;
    UART_SendByte((sta >> 24) & 0xFF);
    UART_SendByte((sta >> 16) & 0xFF);
    UART_SendByte((sta >> 8) & 0xFF);
    UART_SendByte(sta & 0xFF);
}

void SDIO_PrintResponse(void)
{
    uint32_t r = SDIO->RESP1;
    UART_SendByte((r >> 24) & 0xFF);
    UART_SendByte((r >> 16) & 0xFF);
    UART_SendByte((r >> 8) & 0xFF);
    UART_SendByte(r & 0xFF);
}

void UART_SendHex32(uint32_t r)
{
    UART_SendByte((r >> 24) & 0xFF);
    UART_SendByte((r >> 16) & 0xFF);
    UART_SendByte((r >> 8)  & 0xFF);
    UART_SendByte(r & 0xFF);
}

int SDIO_WaitCmd(void)
{
    uint32_t sta;

    do {
        sta = SDIO->STA;
    } while (!(sta & (
        SDIO_STA_CMDSENT |
        SDIO_STA_CMDREND |
        SDIO_STA_CTIMEOUT |
        SDIO_STA_CCRCFAIL
    )));

    if (sta & SDIO_STA_CTIMEOUT)
        return -1;
    if (sta & SDIO_STA_CCRCFAIL)
        return -2;

    return 0;
}

void SDIO_SendCMD0(void){
    SDIO->ICR = 0xFFFFFFFF;
    SDIO->ARG = 0;
    SDIO->CMD = SDIO_CMD_CPSMEN | 0;
    while (!(SDIO->STA & (SDIO_STA_CMDSENT | SDIO_STA_CTIMEOUT)));

    uint32_t sta = SDIO->STA;
    UART_SendByte((sta >> 24) & 0xFF);
    UART_SendByte((sta >> 16) & 0xFF);
    UART_SendByte((sta >> 8) & 0xFF);
    UART_SendByte(sta & 0xFF);

    SDIO->ICR = 0xFFFFFFFF;
}

void SDIO_SendCMD8(void)
{
    SDIO->ICR = 0xFFFFFFFF;
    SDIO->ARG = 0x1AA;
    SDIO->CMD = 8 | SDIO_CMD_CPSMEN | SDIO_CMD_WAITRESP_0;  // индекс 8, CPSM включен, WAITRESP=01

    while (!(SDIO->STA & (SDIO_STA_CMDREND | SDIO_STA_CTIMEOUT | SDIO_STA_CCRCFAIL)));

    uint32_t r = SDIO->RESP1;
    UART_SendByte((r >> 24) & 0xFF);
    UART_SendByte((r >> 16) & 0xFF);
    UART_SendByte((r >> 8) & 0xFF);
    UART_SendByte(r & 0xFF);

    SDIO->ICR = 0xFFFFFFFF;
}

uint32_t SDIO_SendCMD(uint8_t cmd, uint32_t arg, uint8_t waitresp)
{
    SDIO->ICR = 0xFFFFFFFF;
    SDIO->ARG = arg;
    SDIO->CMD = SDIO_CMD_CPSMEN | (cmd & 0x3F) | (waitresp << 6);

    if (waitresp == 0)
    {
        while (!(SDIO->STA & (SDIO_STA_CMDSENT | SDIO_STA_CTIMEOUT)));
    }
    else
    {
        while (!(SDIO->STA & (SDIO_STA_CMDREND | SDIO_STA_CTIMEOUT | SDIO_STA_CCRCFAIL)));
    }

    return SDIO->STA;
}

int SDIO_InitCard(void)
{
    uint32_t resp;

    SDIO->ICR = 0xFFFFFFFF;
    SD_IsSDHC = 0;

    /* CMD0 — GO_IDLE_STATE */
    SDIO_SendCMD(0, 0, 0);
    SDIO_WaitCmd();

    /* CMD8 — SEND_IF_COND */
    SDIO_SendCMD(8, 0x1AA, 1);
    SDIO_WaitCmd();

    resp = SDIO->RESP1;
    if ((resp & 0xFFF) != 0x1AA)
        return -1;  // карта не SD v2+

    /* ACMD41 — SD_SEND_OP_COND */
    do {
        /* CMD55 — APP_CMD */
        SDIO_SendCMD(55, 0, 1);
        SDIO_WaitCmd();

        SDIO_SendCMD(41, 0x40300000, 1);
        SDIO_WaitCmd();

        resp = SDIO->RESP1;

    } while (!(resp & (1UL << 31)));  // Busy = 0 → карта готова

    /* Проверяем CCS (Card Capacity Status) */
    if (resp & (1UL << 30)) {
        SD_IsSDHC = 1;   // SDHC / SDXC
    } else {
        SD_IsSDHC = 0;   // SDSC
    }

    //UART_SendByte(SD_IsSDHC);

    /* CMD2 — ALL_SEND_CID (R2) */
    SDIO_SendCMD(2, 0, 3);
    SDIO_WaitCmd();

    /* CMD3 — SEND_RELATIVE_ADDR */
    SDIO_SendCMD(3, 0, 1);
    SDIO_WaitCmd();
    SD_RCA = SDIO->RESP1 >> 16;

    /* CMD7 — SELECT_CARD */
    SDIO_SendCMD(7, SD_RCA << 16, 1);
    SDIO_WaitCmd();

    /* ACMD6 — SET_BUS_WIDTH (4-bit) */
    /*SDIO_SendCMD(55, SD_RCA << 16, 1);
    SDIO_WaitCmd();

    SDIO_SendCMD(6, 2, 1);   // 10b = 4-bit
    SDIO_WaitCmd();*/

    /* SDIO: 4-bit + рабочая частота */
    /*SDIO->CLKCR =
        SDIO_CLKCR_CLKEN |
        SDIO_CLKCR_WIDBUS_0 |
        (2 << 0);*/

    return 0;
}

int SDIO_ReadBlock(uint32_t block_addr, uint8_t *buf)
{
    uint32_t *p = (uint32_t *)buf;
    uint32_t words = 512 / 4;

    do {
        SDIO_SendCMD(13, SD_RCA << 16, 1);
        SDIO_WaitCmd();
    } while (!(SDIO->RESP1 & (1 << 8))); // READY_FOR_DATA

    SDIO->DTIMER = 0xFFFFFFFF;
    SDIO->DLEN   = 512;

    SDIO->DCTRL =
        SDIO_DCTRL_DTEN |
        SDIO_DCTRL_DTDIR |
        (9 << 4);

    //SDIO_PrintSTA();

    SDIO_SendCMD(17, block_addr, 1);
    SDIO_WaitCmd();

    //SDIO_PrintSTA();
    //SDIO_PrintResponse();

    while (words) {
        if (SDIO->STA & SDIO_STA_RXDAVL) {
            *p++ = SDIO->FIFO;
            words--;
        }

        if (SDIO->STA & SDIO_STA_DTIMEOUT)
            return -1;

        if (SDIO->STA & SDIO_STA_DCRCFAIL)
            return -2;
    }

    while (!(SDIO->STA & SDIO_STA_DATAEND));

    SDIO->ICR = 0xFFFFFFFF;

    return 0;
}

int SDIO_WriteBlock(uint32_t block_addr, uint8_t *buf)
{
    uint32_t *p = (uint32_t *)buf;
    uint32_t words = 512 / 4;

    do {
        SDIO_SendCMD(13, SD_RCA << 16, 1);
        SDIO_WaitCmd();
    } while (!(SDIO->RESP1 & (1 << 8)));

    SDIO->DTIMER = 0xFFFFFFFF;
    SDIO->DLEN   = 512;
    SDIO->DCTRL  = SDIO_DCTRL_DTEN | (0 << 1) | (9 << 4);

    //SDIO_PrintSTA();

    SDIO_SendCMD(24, block_addr, 1);
    SDIO_WaitCmd();
    //SDIO_PrintSTA();
    //SDIO_PrintResponse();

    while (words) {
        if (SDIO->STA & SDIO_STA_TXFIFOHE) {
            SDIO->FIFO = *p++;
            words--;
        }

        if (SDIO->STA & SDIO_STA_DTIMEOUT)
            return -1;

        if (SDIO->STA & SDIO_STA_DCRCFAIL)
            return -2;
    }

    while (!(SDIO->STA & SDIO_STA_DATAEND));

    SDIO->ICR = 0xFFFFFFFF;

    return 0;
}

int SDIO_WriteBlock_DMA_IT(uint32_t block_addr, uint8_t *tx_buf)
{
    int timeout;

    dma_tx_done = 0;  // сбрасываем флаг

    // 1. Очистка старых флагов SDIO
    SDIO->ICR   = 0xFFFFFFFF;
    DMA2->HIFCR = 0xFFFFFFFF;

    // 2. Проверка готовности карты
    timeout = 1000000;
    do {
        SDIO_SendCMD(13, SD_RCA << 16, 1);
        SDIO_WaitCmd();
        if (--timeout == 0) return 1; // карта не готова
    } while (!(SDIO->RESP1 & (1 << 8)));

    // 3. Настройка DMA
    DMA2_Stream6_Init_TX(tx_buf);

    // 4. Отправка CMD24
    SDIO_SendCMD(24, block_addr, 1);
    SDIO_WaitCmd();

    // 5. Настройка SDIO для передачи
    SDIO->DTIMER = 0xFFFFFFFF;
    SDIO->DLEN   = 512;
    SDIO->DCTRL  = SDIO_DCTRL_DTEN | SDIO_DCTRL_DMAEN | (9 << 4);

    // 6. Включаем DMA
    DMA2_Stream6->CR |= DMA_SxCR_EN;

    // 7. Ожидание окончания передачи через прерывание
    timeout = 1000000;
    while (!dma_tx_done) {
        if (--timeout == 0) return 6; // DMA не завершился
        if (SDIO->STA & SDIO_STA_DTIMEOUT) return 3;
        if (SDIO->STA & SDIO_STA_DCRCFAIL) return 4;
        if (SDIO->STA & SDIO_STA_TXUNDERR) return 5;
    }

    // 8. Проверка DATAEND
    timeout = 1000000;
    while (!(SDIO->STA & SDIO_STA_DATAEND)) {
        if (--timeout == 0) return 2; // DATAEND не пришёл
    }

    // 9. Очистка флагов
    SDIO->ICR   = 0xFFFFFFFF;
    DMA2->HIFCR = 0xFFFFFFFF;

    return 0; // OK
}

uint32_t SDIO_GetSectorCount(void) {
    uint32_t CSD[4];

    SDIO->ICR = 0xFFFFFFFF;

    SDIO_SendCMD(9, SD_RCA << 16, 3);
    SDIO_WaitCmd();

    CSD[0] = SDIO->RESP4; // MSB
    CSD[1] = SDIO->RESP3;
    CSD[2] = SDIO->RESP2;
    CSD[3] = SDIO->RESP1; // LSB

    //UART_SendHex32(CSD[0]);
    //UART_SendHex32(CSD[1]);
    //UART_SendHex32(CSD[2]);
    //UART_SendHex32(CSD[3]);

    uint8_t csd_structure = (CSD[0] >> 30) & 0x3;

    if (csd_structure == 0) {
        return 0;
    }

    // Если CSD_STRUCTURE == 1, то у нас SDHC или SDXC
    if (csd_structure == 1) {
        // Извлекаем C_SIZE
        uint32_t c_size = ((CSD[1] & 0x3FF) << 16) | ((CSD[2] >> 16) & 0xFFFF);
        // Рассчитываем количество секторов (C_SIZE + 1) * 1024
        return (c_size + 1) * 1024;
    }

    // Если CSD_STRUCTURE == 3, то SDXC формат (должен быть аналогичен)
    if (csd_structure == 3) {
        uint32_t c_size = ((CSD[1] & 0x3FF) << 16) | ((CSD[2] >> 16) & 0xFFFF);
        return (c_size + 1) * 1024;
    }

    return 0;
}
