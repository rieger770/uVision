#include "board_uart3.h"
#include "stm32f0xx_usart.h"
#include "stm32f0xx_gpio.h"


void UART3_Intialize(void)
{
	// GPIO setup, AF, clk..
	// BRR, CR
}

void UART3_PutChar(uint8_t dataToSend)
{
	// check TXE - wait till TXE == 1
	// worst case: 95us delay (=115k Baud x 11 bit)
	// about 5000 uC cycles
	while(TXE == 0)
	{

	}

	USART3->TDR = dataToSend;
}

void UART3_PutStr(char* str)
{
    while(...)
    {
        UART3_PutChar(str[...]);
    }
}

int32_t UART3_PutStr(char* str)
{
    //check RXNE
    if(RXNE == 1)
    {
        // we receive a char
        return USART3->RDR;
    }

    return UART_NO_RX_DATA; // e.g. -1
}