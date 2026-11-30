#ifndef BOARD_UART3_H
#define BOARD_UART3_H

#include <stdint.h>

void UART3_Intialize(void);

void UART3_PutChar(uint8_t dataToSend);

void UART3_PutStr(char* str);

#endif //BOARD_UART3_H