
#ifndef UART_H_
#define UART_H_

void UART_Init(void);
void UART_SendByte(uint8_t b);
void UART_SendChar(char c);
void UART_SendString(const char *s);
void UART_SendUInt(uint32_t n);
void delay_MS(volatile int count);

#endif /* UART_H_ */
