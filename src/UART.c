#include "stm32f4xx.h"
#include "UART.h"

void UART_Init(void) {
    RCC->APB1ENR |= RCC_APB1ENR_USART2EN;
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;

    // PA2 TX, PA3 RX
    GPIOA->MODER |= GPIO_MODER_MODER2_1 | GPIO_MODER_MODER3_1;
    GPIOA->AFR[0] |= (7 << (2*4)) | (7 << (3*4));

    USART2->BRR = 13440000 / 115200;
    USART2->CR1 |= USART_CR1_TE | USART_CR1_RE | USART_CR1_UE;
}

void UART_SendByte(uint8_t b) {
    while(!(USART2->SR & USART_SR_TXE));
    USART2->DR = b;
}

void UART_SendChar(char c)
{
    while (!(USART2->SR & USART_SR_TXE));
    USART2->DR = c;
}

void UART_SendString(const char *s)
{
    while (*s) {
        UART_SendChar(*s++);
    }
}

void UART_SendUInt(uint32_t n)
{
    char buf[12];
    int i = 0;

    if (n == 0) {
        UART_SendChar('0');
        return;
    }

    while (n > 0) {
        buf[i++] = '0' + (n % 10);
        n /= 10;
    }

    while (i--) UART_SendChar(buf[i]);
}

void delay_MS(volatile int count){
	for (int i = 0; i < count * 3; i++);
}
