#include "stm32f4xx.h"
#include "SDIO.h"
#include "UART.h"
#include "ff.h"
#include "diskio.h"
#include <string.h>
#include <stdio.h>

#define BLOCKS_TO_TEST 100

void DWT_Init(void)
{
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CYCCNT = 0;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
}

uint32_t DWT_GetTicks(void)
{
    return DWT->CYCCNT;
}

int main(void)
{
    UART_Init();
    SDIO_init();
    if(SDIO_InitCard() != 0)
    {
        UART_SendByte(0xAD);
        while(1);
    }
    uint8_t buffer[512];
    for(int i=0;i<512;i++) buffer[i] = 0xCC;

    DWT_Init();
    uint32_t start_ticks = DWT_GetTicks();

    for(int i=0; i<BLOCKS_TO_TEST; i++)
    {
        if(SDIO_WriteBlock(i, buffer) != 0)
        {
            UART_SendByte(0xEF);
            while(1);
        }
    }

    uint32_t end_ticks = DWT_GetTicks();

    float time_s = (float)(end_ticks - start_ticks) / 53760000.0f;
    UART_SendString("time ");
    UART_SendUInt(BLOCKS_TO_TEST);
    UART_SendString("count ");
    UART_SendUInt((uint32_t)(time_s * 1000));

    float speed_kb_s = ((float)BLOCKS_TO_TEST * 512.0f / 1024.0f) / time_s;
    UART_SendString("speed: ");
    UART_SendUInt((uint32_t)speed_kb_s);
    UART_SendString(" KB/s\n");

    while(1);
}
