#include "stm32f4xx.h"
#include "SDIO.h"
#include "UART.h"
#include "ff.h"
#include "diskio.h"
#include <string.h>

FATFS fs;
FIL file;
FRESULT fr;
UINT bw, br;

int main(void)
{
    UART_Init();
    SDIO_init();

    // Инициализация SD карты
    if (SDIO_InitCard() != 0) {
        UART_SendString("SD Init Error\n");
        while(1);
    }

    // Вывод количества секторов
    DWORD sectors = SDIO_GetSectorCount();
    UART_SendString("SD sectors: ");
    UART_SendHex32(sectors);
    UART_SendString("\n");

    // Монтирование файловой системы
    fr = f_mount(&fs, "", 1);
    if (fr != FR_OK) {
        UART_SendString("Mount Error\n");
        while(1);
    }

    // Тест: создание 3 файлов
    for (int i = 0; i < 3; i++) {
        char filename[16];
        snprintf(filename, sizeof(filename), "test%d.txt", i+1);

        fr = f_open(&file, filename, FA_WRITE | FA_CREATE_ALWAYS);
        if (fr != FR_OK) {
            UART_SendString("File Open Error\n");
            while(1);
        }

        char text[32];
        snprintf(text, sizeof(text), "File #%d test content\r\n", i+1);

        fr = f_write(&file, text, strlen(text), &bw);
        f_close(&file);

        if (fr != FR_OK || bw != strlen(text)) {
            UART_SendString("Write Error\n");
            while(1);
        }

        UART_SendString("Wrote file: ");
        UART_SendString(filename);
        UART_SendString("\n");
    }

    // Чтение файлов обратно
    for (int i = 0; i < 3; i++) {
        char filename[16];
        snprintf(filename, sizeof(filename), "test%d.txt", i+1);

        fr = f_open(&file, filename, FA_READ);
        if (fr != FR_OK) {
            UART_SendString("File Open Read Error\n");
            while(1);
        }

        char buf[64] = {0};
        fr = f_read(&file, buf, sizeof(buf)-1, &br);
        f_close(&file);

        if (fr != FR_OK) {
            UART_SendString("Read Error\n");
            while(1);
        }

        UART_SendString("Read file: ");
        UART_SendString(filename);
        UART_SendString(" -> ");
        UART_SendString(buf);
    }

    UART_SendString("SD FatFs test completed.\n");

    while(1);
}
