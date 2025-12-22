#ifndef SDIO_H_
#define SDIO_H_

uint16_t SD_RCA;
extern uint32_t SD_CARD_SECTORS;

void SDIO_init();
void SDIO_PrintResponse(void);
void SDIO_PrintSTA(void);
void UART_SendHex32(uint32_t r);
int SDIO_WaitCmd(void);
void SDIO_PrintSTA(void);
uint32_t SDIO_SendCMD(uint8_t cmd, uint32_t arg, uint8_t waitresp);
int SDIO_InitCard(void);
int SDIO_ReadBlock(uint32_t block_addr, uint8_t *buf);
int SDIO_WriteBlock(uint32_t block_addr, uint8_t *buf);
uint32_t SDIO_GetSectorCount(void);

#endif /* SDIO_H_ */
