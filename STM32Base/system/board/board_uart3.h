#ifndef BOARD_UART3_H
#define BOARD_UART3_H

#include <stdint.h>

// return value of UART3_GetChar if no char was received
#define UART_NO_RX_DATA (-1)

void UART3_Initialize(void);

void UART3_PutChar(uint8_t dataToSend);

void UART3_PutStr(const char* str);

int32_t UART3_GetChar(void);

#endif //BOARD_UART3_H
